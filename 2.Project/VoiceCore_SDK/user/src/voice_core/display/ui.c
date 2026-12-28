#include "ui.h"
#include "display.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "user_config.h"
#include "user_event.h"
#include "user_timer.h"
#include "config.h"
#include "icons.h"
#include "emot.h"

TaskHandle_t ui_task_handle = NULL;
static QueueHandle_t s_cmd_word_queue = NULL;
static SemaphoreHandle_t s_ui_wake_sem = NULL;

static u8g2_t u8g2;
static ui_status_enum s_connect_state = UI_STATUS_DISCONNECT;
static ui_status_enum s_wake_state = UI_STATUS_SLEEPING;
static ui_status_enum s_working_state = UI_STATUS_VOICE;
static ui_emote_enum s_new_emote = UI_EMOTE_SLEEP;
static ui_emote_enum s_last_emote = UI_EMOTE_NONE;
static ui_display_mode_enum s_main_area_mode = UI_DISPLAY_MODE_EMOTE;
ui_display_mode_enum s_display_mode = UI_DISPLAY_MODE_EMOTE;
static uint8_t s_saved_display_mode = 0;  /* 0 = emote, 1 = clock */
static bool s_update_ui_active = false;
static bool s_update_ui_started = false;
static bool s_update_ui_done = false;
static uint8_t s_update_remaining = 0;
static TickType_t s_update_next_tick = 0;

// 一次动画播放停顿时长
static uint16_t s_emote_interval = 0;

#define MAIN_AREA_EMOTE_FRAME_TICKS   (2)   /* 2 waits + draw = ~120ms/frame */
#define MAIN_AREA_EMOTE_PAUSE_TICKS   (100)  /* ~400ms between animation loops */
static uint8_t s_frame_idx = 0;
// clock 有效标志
static bool s_clock_valid_flag = false;

const uint8_t gamma_lut[70] = {
      0,   0,   0,   0,   0,   0,   1,   1,   1,   1,
      2,   2,   3,   3,   4,   5,   6,   7,   8,   9,
     11,  12,  14,  16,  18,  20,  23,  25,  28,  31,
     34,  37,  41,  44,  48,  52,  57,  61,  66,  71,
     76,  81,  87,  93,  99, 105, 112, 118, 125, 132,
    140, 147, 155, 163, 171, 180, 188, 197, 206, 215,
    225, 234, 244, 254, 255, 255, 255, 255, 255, 255
};

static const uint8_t *const icon_num[10] = {
    icon_num_0, icon_num_1, icon_num_2, icon_num_3, icon_num_4,
    icon_num_5, icon_num_6, icon_num_7, icon_num_8, icon_num_9,
};

static const uint8_t *const emote_sleep_buf[7] = {
    emote_sleep_1, emote_sleep_2, emote_sleep_2, emote_sleep_1, emote_sleep_3, emote_sleep_3, emote_sleep_1 
};

static const uint8_t *const emote_wake_buf[7] = {
    emot_normal_1, emot_normal_2, emot_normal_3, emot_normal_4, emot_normal_3, emot_normal_2, emot_normal_1
};

static const  emote_anim_struct emotes[] = {
    {emote_sleep_buf, 7},
    {emote_wake_buf, 7},
};

static volatile clock_time_t g_clock = {
    .year   = 2026,
    .month  = 1,
    .day    = 1,
    .hour   = 0,
    .minute = 0,
    .second = 0,
};

static void s_ui_task(void);
static void s_clear_main_area();
static bool s_is_leap_year(uint16_t y);
static uint8_t s_days_in_month(uint16_t y, uint8_t m);
static void s_clock_inc_one_second(clock_time_t *t);
static void s_clock_draw(const clock_time_t *t);
static void s__firmware_update();
static void s_create_status_bar(u8g2_t *u8g2);
static void s_create_text_bar(u8g2_t *u8g2);
static void s_create_main_area(u8g2_t *u8g2);
static void s_update_status_bar(u8g2_t *u8g2, ui_status_enum status);
static bool s_update_emote();

static void clock_timer_cb(eTIMER_IDX idx)
{
    if (idx == eTIMER2)
    {
        s_clock_inc_one_second((clock_time_t *)&g_clock);
    }
}

void ui_update_connect_state(ui_status_enum status)
{
    if (s_connect_state == status) {
        return;
    }
    s_connect_state = status;
    ui_notify();
}

void ui_update_wake_state(ui_status_enum status)
{
    if (s_wake_state == status) {
        return;
    }
    s_wake_state = status;
    ui_notify();
}

void ui_update_working_state(ui_status_enum status)
{
    if (s_working_state == status) {
        return;
    }
    s_working_state = status;
    ui_notify();
}

void ui_notify(void)
{
    if (s_ui_wake_sem != NULL) {
        xSemaphoreGive(s_ui_wake_sem);
    }
}

void ui_update_emote(ui_emote_enum emote) {
    if (s_new_emote == emote) {
        return;
    }
    s_frame_idx = 0;
    s_emote_interval = 0;
    s_new_emote = emote;
    ui_notify();
}

void ui_update_main_area_mode(uint8_t mode) {
    s_saved_display_mode = (mode == 0) ? 0 : 1;
    if (s_saved_display_mode == 0) {
        s_main_area_mode = UI_DISPLAY_MODE_EMOTE;
    } else if (s_clock_valid_flag) {
        s_main_area_mode = UI_DISPLAY_MODE_CLOCK;
    }
    ui_notify();
}

uint8_t ui_get_main_area_mode() {
    /* Report the configured mode, even while boot still shows the sleep emote
     * until the host sends the current time. */
    return s_saved_display_mode;
}

void ui_set_saved_display_mode(uint8_t mode) {
    s_saved_display_mode = (mode == 0) ? 0 : 1;
}

void ui_apply_saved_display_mode(void) {
    if (s_saved_display_mode == 1 && s_clock_valid_flag) {
        s_main_area_mode = UI_DISPLAY_MODE_CLOCK;
    } else {
        s_main_area_mode = UI_DISPLAY_MODE_EMOTE;
    }
}

void ui_enter_update_mode(uint8_t countdown_seconds) {
    if (countdown_seconds == 0 || countdown_seconds > 60) {
        countdown_seconds = 10;
    }
    s_update_remaining = countdown_seconds;
    s_update_ui_active = true;
    s_update_ui_started = false;
    s_update_ui_done = false;
    s_update_next_tick = 0;
    s_display_mode = UI_DISPLAY_MODE_IAP;
    ui_notify();
}

void ui_update_clock_data(uint16_t year, uint8_t month, uint8_t day, uint8_t hour, uint8_t minute, uint8_t second){
    user_timer_pause(eTIMER2);
    s_clock_valid_flag = true;
    g_clock.year = year;
    g_clock.month = month;
    g_clock.day = day;
    g_clock.hour = hour;
    g_clock.minute = minute;
    g_clock.second = second;
    user_timer_resume(eTIMER2);
    ui_notify();
}

QueueHandle_t *ui_get_cmd_word_queue()
{
    return &s_cmd_word_queue;
}

void ui_suspend_task() {
    vTaskSuspend(ui_task_handle);
}

void ui_resume_task() {
    vTaskResume(ui_task_handle);
}

void init_ui() 
{
    user_timer_init(eTIMER2, 1000000, 0, clock_timer_cb);

    I2C_Init(0x26, I2C_PORT_B2_B3, 0x00);
    u8g2Init(&u8g2);
    /* Keep the UI task below the voice/audio tasks so display refresh can
     * never delay recognition or command execution. */
    xTaskCreate(s_ui_task, "ui_task", 256, NULL, 5, &ui_task_handle);
}


static void s_create_status_bar(u8g2_t *u8g2) {
    u8g2_DrawXBM(u8g2, STATUS_BAR_ICON_GAP, 2, 16, 16, icon_software_disconnect);
    u8g2_DrawXBM(u8g2, STATUS_BAR_ICON_GAP * 2 + STATUS_BAR_ICON_SIZE, 2, 16, 16, icon_sleep);
    u8g2_DrawXBM(u8g2, STATUS_BAR_ICON_GAP * 3 + STATUS_BAR_ICON_SIZE * 2, 2, 16, 16, icon_manual);
    u8g2_DrawHLine(u8g2, 0, 20, 64);
    u8g2_SendBuffer(u8g2);
}

static void s_create_text_bar(u8g2_t *u8g2) {
    u8g2_DrawHLine(u8g2, 0, 110, 64);
    u8g2_DrawUTF8Lines(u8g2, 2, 126, 64, 20, "");
    u8g2_SendBuffer(u8g2);
}

static void s_create_main_area(u8g2_t *u8g2) {
    u8g2_DrawXBM(u8g2, 0, 20, 58, 15, loading_page_voice);
    u8g2_DrawXBM(u8g2, 16, 40, 46, 14, loading_page_core);
    u8g2_DrawXBM(u8g2, 16, 65, 32, 54, loading_page_microphone);
    u8g2_SendBuffer(u8g2);
}

static void s_update_status_bar(u8g2_t *u8g2, ui_status_enum status) {
    u8g2_SetClipWindow(u8g2, 0, 0, 64, 20);
    
    switch (status) 
    {
        case UI_STATUS_CONNECT:
        {
            u8g2_SetDrawColor(u8g2, 0);
            u8g2_DrawBox(u8g2, STATUS_BAR_ICON_GAP, 2, 16, 16);
            u8g2_SetDrawColor(u8g2, 1);
            u8g2_DrawXBM(u8g2, STATUS_BAR_ICON_GAP, 2, 16, 16, icon_software_connect);
            break;
        }
        case UI_STATUS_DISCONNECT:
        {
            u8g2_SetDrawColor(u8g2, 0);
            u8g2_DrawBox(u8g2, STATUS_BAR_ICON_GAP, 2, 16, 16);
            u8g2_SetDrawColor(u8g2, 1);
            u8g2_DrawXBM(u8g2, STATUS_BAR_ICON_GAP, 2,  16, 16, icon_software_disconnect);
            break;
        }
        case UI_STATUS_TRANS_ERR:
        {
            u8g2_SetDrawColor(u8g2, 0);
            u8g2_DrawBox(u8g2, STATUS_BAR_ICON_GAP, 2, 16, 16);
            u8g2_SetDrawColor(u8g2, 1);
            u8g2_DrawXBM(u8g2, STATUS_BAR_ICON_GAP, 2,  16, 16, icon_hardware_disconnect);
            break;
        }
        case UI_STATUS_AWAKENED:
        {
            u8g2_SetDrawColor(u8g2, 0);
            u8g2_DrawBox(u8g2, STATUS_BAR_ICON_GAP * 2 + STATUS_BAR_ICON_SIZE, 2, 16, 16);
            u8g2_SetDrawColor(u8g2, 1);
            u8g2_DrawXBM(u8g2, STATUS_BAR_ICON_GAP * 2 + STATUS_BAR_ICON_SIZE, 2,  16, 16, icon_microphone);
            break;
        }
        case UI_STATUS_SLEEPING:
        {
            u8g2_SetDrawColor(u8g2, 0);
            u8g2_DrawBox(u8g2, STATUS_BAR_ICON_GAP * 2 + STATUS_BAR_ICON_SIZE, 2, 16, 16);
            u8g2_SetDrawColor(u8g2, 1);
            u8g2_DrawXBM(u8g2, STATUS_BAR_ICON_GAP * 2 + STATUS_BAR_ICON_SIZE, 2,  16, 16, icon_sleep);
            break;
        }
        case UI_STATUS_AUTO:
        {
            u8g2_SetDrawColor(u8g2, 0);
            u8g2_DrawBox(u8g2, STATUS_BAR_ICON_GAP * 3 + STATUS_BAR_ICON_SIZE * 2, 2, 16, 16);
            u8g2_SetDrawColor(u8g2, 1);
            u8g2_DrawXBM(u8g2, STATUS_BAR_ICON_GAP * 3 + STATUS_BAR_ICON_SIZE * 2, 2, 16, 16, icon_auto);
            break;
        }
        case UI_STATUS_VOICE:
        {
            u8g2_SetDrawColor(u8g2, 0);
            u8g2_DrawBox(u8g2, STATUS_BAR_ICON_GAP * 3 + STATUS_BAR_ICON_SIZE * 2, 2, 16, 16);
            u8g2_SetDrawColor(u8g2, 1);
            u8g2_DrawXBM(u8g2, STATUS_BAR_ICON_GAP * 3 + STATUS_BAR_ICON_SIZE * 2, 2, 16, 16, icon_manual);
            break;
        }
    }
    u8g2_SetMaxClipWindow(u8g2);
    // u8g2_SendBuffer(u8g2);
}

void s_update_main_area(char* word)
{
    s_clear_main_area();

    if (strcmp(word, "") == 0) {return;}
    if (strcmp(word, CMD_WORD_EXE_ERROR) == 0) {u8g2_DrawXBM(&u8g2, 0, MAIN_AREA_ICON_POS_Y, 64, 64, icon_exe_error); return;}
    if (strcmp(word, CMD_WORD_ENTER_KEEP_AWAKE) == 0) {u8g2_DrawXBM(&u8g2, 0, MAIN_AREA_ICON_POS_Y, 64, 64, icon_keep_awake); return;}
    if (strcmp(word, CMD_WORD_UNLOCK_DEVICE) == 0) {u8g2_DrawXBM(&u8g2, 0, MAIN_AREA_ICON_POS_Y, 64, 64, icon_unlock); return;}

    u8g2_DrawXBM(&u8g2, 0, MAIN_AREA_ICON_POS_Y, 64, 64, icon_ok);
}

void ui_update_text_bar(u8g2_t* u8g2, const char* text, uint8_t* need_scroll_flag) 
{
    /* Text bar is always static and horizontally centered.  Long strings are
     * clipped instead of scrolling. */
    if (need_scroll_flag) {
        *need_scroll_flag = 0;
    }

    u8g2_SetClipWindow(u8g2, 0, 111, 64, 128);
    u8g2_SetDrawColor(u8g2, 0);
    u8g2_DrawBox(u8g2, 0, 112, 64, 18);
    u8g2_SetDrawColor(u8g2, 1);
    /* DrawUTF8Line centers the string inside the 64 px width when it fits. */
    u8g2_DrawUTF8Line(u8g2, 0, 126, 64, text, 0, 0);
    u8g2_SetMaxClipWindow(u8g2);
}

void ui_scroll_text_bar(u8g2_t *u8g2, const char* text) {
    /* Kept for API compatibility; scrolling is no longer used. */
    uint8_t unused = 0;
    ui_update_text_bar(u8g2, text, &unused);
}

u8g2_t *ui_get_u8g2_handle()
{
    return &u8g2;
}

static void s_ui_task(void)
{
    static char time[4];
    uint16_t counter = 0;
    ui_status_enum connect_state = UI_STATUS_DISCONNECT;
    ui_status_enum wake_state = UI_STATUS_SLEEPING;
    ui_status_enum working_state = UI_STATUS_VOICE;
    clock_time_t clock = g_clock;
    bool ui_change_flag = false;
    bool icon_hide_flag = false;
    bool clock_drawn = false;
    char cmd_word[64];

    s_cmd_word_queue = xQueueCreate(1, 64);
    s_ui_wake_sem = xSemaphoreCreateBinary();

    TickType_t start_tick, current_tick, diff_tick;
    start_tick = 0;

    s_create_main_area(&u8g2);
    uint16_t i;
    for (i = 0; i < 70; i++) {
        u8g2_SetContrast(&u8g2, gamma_lut[i]);
        vTaskDelay(40);
    }
    u8g2_ClearBuffer(&u8g2);

    /* Start with the sleeping expression.  The SDK may deliver a wake event
     * before the UI task starts; force the boot state here so the display
     * always shows the sleep emote after power-on. */
    ui_update_wake_state(UI_STATUS_SLEEPING);
    ui_update_emote(UI_EMOTE_SLEEP);
    s_display_mode = UI_DISPLAY_MODE_EMOTE;
    s_main_area_mode = UI_DISPLAY_MODE_EMOTE;
    s_last_emote = UI_EMOTE_NONE;

    s_create_status_bar(&u8g2);
    s_create_text_bar(&u8g2);

    user_timer_start(eTIMER2);
    
    s_update_emote();
    /* s_update_emote() only draws into the u8g2 buffer; push the first
     * sleep frame immediately instead of waiting for a later status change. */
    u8g2_SendBuffer(&u8g2);

    /* Keep the boot sleep emote visible briefly.  If the host already sent the
     * time while the UI was booting, switch to the saved clock mode afterwards. */
    vTaskDelay(600);
    ui_apply_saved_display_mode();

    vTaskPrioritySet(NULL, 3);
    // TickType_t last_wake = xTaskGetTickCount();

    while(1) 
    {
        if (xQueueReceive(s_cmd_word_queue, cmd_word, 0) == pdTRUE) 
        {
            ui_update_text_bar(&u8g2, cmd_word, NULL);
            s_update_main_area(cmd_word);
            // u8g2_SendBuffer(&u8g2);
            ui_change_flag = true;
            start_tick = xTaskGetTickCount();
            if (strcmp(cmd_word, CMD_WORD_ENTER_KEEP_AWAKE) == 0) {
                icon_hide_flag = true;
            } else if (strcmp(cmd_word, CMD_WORD_ENTER_NORMAL_MODE) == 0) {
                icon_hide_flag = false;
            } else {
                s_display_mode = UI_DISPLAY_MODE_ICON;
            }
            
        }

        switch(s_display_mode) {
            case UI_DISPLAY_MODE_ICON:
            {
                clock_drawn = false;
                current_tick = xTaskGetTickCount();
                if (start_tick != 0 && (current_tick - start_tick > 3000)) {
                    ui_update_text_bar(&u8g2, "", NULL);
                    s_update_main_area("");
                    s_display_mode = s_main_area_mode;
                    // u8g2_SendBuffer(&u8g2);
                    ui_change_flag = true;
                    s_last_emote = UI_EMOTE_NONE;
                    start_tick = 0;
                    s_emote_interval = 0;
                }
                break;
            }
            case UI_DISPLAY_MODE_EMOTE:
            {
                clock_drawn = false;
                if (s_display_mode != s_main_area_mode) {
                    s_display_mode = s_main_area_mode;
                    break;
                }
                ui_change_flag = s_update_emote();
                break;
            }
            case UI_DISPLAY_MODE_CLOCK:
            {
                if (s_display_mode != s_main_area_mode) {
                    s_display_mode = s_main_area_mode;
                    clock_drawn = false;
                    break;
                }
                // 首次进入时钟页面时立即绘制，之后仅在时间变化时重绘
                if (!clock_drawn ||
                    clock.minute != g_clock.minute ||
                    clock.hour != g_clock.hour ||
                    clock.day != g_clock.day ||
                    clock.month != g_clock.month ||
                    clock.year != g_clock.year)
                {
                    clock = g_clock;
                    s_clock_draw(&g_clock);
                    clock_drawn = true;
                    ui_change_flag = true;
                }
                break;
            }
            case UI_DISPLAY_MODE_IAP:
            {
                s__firmware_update();

                break;
            }
        }
        
        if (connect_state != s_connect_state)
        {
            connect_state = s_connect_state;
            s_update_status_bar(&u8g2, connect_state);
            ui_change_flag = true;
        }
        if (wake_state != s_wake_state)
        {
            wake_state = s_wake_state;
            // 动态调整优先级
            // if (wake_state == UI_STATUS_SLEEPING) {
            //     vTaskPrioritySet(NULL, 5);
            // } else {
            //     vTaskPrioritySet(NULL, 1);
            // }
            s_update_status_bar(&u8g2, wake_state);
            ui_change_flag = true;
        }
        if (working_state != s_working_state)
        {
            working_state = s_working_state;
            s_update_status_bar(&u8g2, working_state);
            ui_change_flag = true;
        }

        if (ui_change_flag == true) {
            // taskENTER_CRITICAL();
            // counter++;
            // snprintf(time, 4, "%02u", counter);
            // u8g2_DrawUTF8Lines(&u8g2, 0, 80, 64, 20, time);
            u8g2_SendBuffer(&u8g2);
            // taskEXIT_CRITICAL();
            ui_change_flag = false;
        }

        if (s_ui_wake_sem != NULL) {
            TickType_t wait_ticks = 1000;
            if (s_update_ui_active) {
                TickType_t now = xTaskGetTickCount();
                if (s_update_next_tick > now) {
                    wait_ticks = s_update_next_tick - now;
                } else {
                    wait_ticks = 100;
                }
            }
            xSemaphoreTake(s_ui_wake_sem, wait_ticks);
        } else {
            vTaskDelay(1000);
        }
    }
}

static void s_clear_main_area() {
    u8g2_SetDrawColor(&u8g2, 0);
    u8g2_DrawBox(&u8g2, 0, 21, 64, 85);
    u8g2_SetDrawColor(&u8g2, 1);
}

/* 判断闰年 */
static bool s_is_leap_year(uint16_t y)
{
    return ((y % 4U == 0U) && (y % 100U != 0U)) || (y % 400U == 0U);
}

/* 返回某年某月的天数 */
static uint8_t s_days_in_month(uint16_t y, uint8_t m)
{
    static const uint8_t tab[12] = {
        31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
    };

    if (m < 1U || m > 12U) {
        return 31U;
    }
    if (m == 2U && s_is_leap_year(y)) {
        return 29U;
    }
    return tab[m - 1U];
}

/* ==================== 时间递增（进位处理） ==================== */
/* 秒 +1，并逐级进位到 分/时/日/月/年 */
static void s_clock_inc_one_second(clock_time_t *t)
{
    /* 秒 */
    if (++t->second < 60U) {
        return;
    }
    t->second = 0U;

    /* 分 */
    if (++t->minute < 60U) {
        return;
    }
    t->minute = 0U;

    /* 时 */
    if (++t->hour < 24U) {
        return;
    }
    t->hour = 0U;

    /* 日 */
    if (++t->day <= s_days_in_month(t->year, t->month)) {
        return;
    }
    t->day = 1U;

    /* 月 */
    if (++t->month <= 12U) {
        return;
    }
    t->month = 1U;

    /* 年 */
    if (++t->year > 2099U) {
        t->year = 2000U;
    }
}

static void s_clock_draw(const clock_time_t *t)
{
    char datebuf[16];

    /* 拆成 4 个数字位 */
    uint8_t h1 = (uint8_t)(t->hour   / 10U);   /* 小时十位 */
    uint8_t h2 = (uint8_t)(t->hour   % 10U);   /* 小时个位 */
    uint8_t m1 = (uint8_t)(t->minute / 10U);   /* 分钟十位 */
    uint8_t m2 = (uint8_t)(t->minute % 10U);   /* 分钟个位 */

    /* 底部日期：YY/MM/DD */
    snprintf(datebuf, sizeof(datebuf), "%02u/%02u/%02u",
             (unsigned)(t->year % 100U),
             (unsigned)t->month,
             (unsigned)t->day);

    u8g2_SetDrawColor(&u8g2, 0);
    u8g2_DrawBox(&u8g2, 0, 22, 64, 85);
    u8g2_SetDrawColor(&u8g2, 1);

    /* 上排：小时 */
    u8g2_DrawXBM(&u8g2, 15, 25, 16, 32, icon_num[h1]);
    u8g2_DrawXBM(&u8g2, 35, 25, 16, 32, icon_num[h2]);

    /* 下排：分钟 */
    u8g2_DrawXBM(&u8g2, 15, 55, 16, 32, icon_num[m1]);
    u8g2_DrawXBM(&u8g2, 35, 55, 16, 32, icon_num[m2]);

    /* 底部：年月日 */
    u8g2_DrawUTF8Lines(&u8g2, 0, 102, 64, 20, datebuf);
}

static void s_draw_update_countdown(uint8_t seconds)
{
    char time[4];
    u8g2_ClearBuffer(&u8g2);
    u8g2_DrawUTF8Lines(&u8g2, 0, 40, 64, 20, "请在");
    u8g2_DrawUTF8Lines(&u8g2, 0, 80, 64, 20, "秒前启");
    u8g2_DrawUTF8Lines(&u8g2, 0, 100, 64, 20, "动烧录");
    snprintf(time, sizeof(time), "%02d", seconds);
    u8g2_DrawUTF8Lines(&u8g2, 0, 60, 64, 20, time);
    u8g2_SendBuffer(&u8g2);
}

/* Non-blocking update screen state machine.  The UI loop calls this every
 * ~100 ms; it does nothing unless an update was explicitly requested. */
static void s__firmware_update()
{
    TickType_t now;

    if (!s_update_ui_active || s_update_ui_done) {
        return;
    }

    now = xTaskGetTickCount();
    if (!s_update_ui_started) {
        s_update_ui_started = true;
        s_draw_update_countdown(s_update_remaining);
        s_update_next_tick = now + 1000;
        return;
    }

    if ((int32_t)(now - s_update_next_tick) < 0) {
        return;
    }
    s_update_next_tick += 1000;

    if (s_update_remaining > 0) {
        s_update_remaining--;
        s_draw_update_countdown(s_update_remaining);
        return;
    }

    /* Countdown finished.  Keep the message on screen until reset. */
    u8g2_ClearBuffer(&u8g2);
    u8g2_DrawUTF8Line(&u8g2, 0, 64, 64, "更新中...", 0, 0);
    u8g2_SendBuffer(&u8g2);
    s_update_ui_done = true;
    s_update_ui_active = false;
}

static bool s_update_emote() {
    
    // if (s_emote_interval > 0) {
    //     s_emote_interval--;
    //     return false;
    // }

    // if (s_emote == UI_EMOTE_SLEEP || s_emote == UI_EMOTE_WAKE) {
    //     const uint8_t frame_count = emotes[s_emote].frameCount;
    //     if (frame_count > 0) {
    //         if (s_frame_idx >= frame_count) {
    //             s_frame_idx = 0;
    //         }

    //         s_clear_main_area();
    //         u8g2_DrawXBM(&u8g2, 0, 35, 64, 30,
    //                      emotes[s_emote].frames[s_frame_idx]);
    //         s_frame_idx++;

    //         /* Smooth 120ms frame stepping; hold the last frame briefly
    //          * before the next cycle. */
    //         s_emote_interval = (s_frame_idx >= frame_count)
    //             ? MAIN_AREA_EMOTE_PAUSE_TICKS
    //             : MAIN_AREA_EMOTE_FRAME_TICKS;
    //         return true;
    //     }
    // }
    if (s_last_emote != s_new_emote) {
        s_last_emote = s_new_emote;
        s_clear_main_area();
        u8g2_DrawXBM(&u8g2, 0, 35, 64, 30,
                    emotes[s_last_emote].frames[0]);
        return true;
    }
    

    return false;
}
