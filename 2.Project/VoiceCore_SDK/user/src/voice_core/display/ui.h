#ifndef _UI_H
#define _UI_H

#include "FreeRTOS.h"
#include "queue.h"
#include "u8g2.h"
#include "config.h"


#define STATUS_BAR_ICON_SIZE    (16)
#define STATUS_BAR_ICON_NUM     (3)
#define STATUS_BAR_ICON_GAP ((DISPLAY_WIDTH - STATUS_BAR_ICON_SIZE * STATUS_BAR_ICON_NUM) /( STATUS_BAR_ICON_NUM + 1))
#define MAIN_AREA_ICON_POS_X    (0)
#define MAIN_AREA_ICON_POS_Y    (30)
#define MAIN_AREA_EMOTE_INTERVAL    (100)

typedef enum {
    UI_STATUS_CONNECT,
    UI_STATUS_DISCONNECT,
    UI_STATUS_TRANS_ERR,
    UI_STATUS_AWAKENED,
    UI_STATUS_SLEEPING,
    UI_STATUS_AUTO,
    UI_STATUS_VOICE,
} ui_status_enum;

typedef enum {
    UI_DISPLAY_MODE_ICON,
    UI_DISPLAY_MODE_AUTO,
    UI_DISPLAY_MODE_EMOTE,
    UI_DISPLAY_MODE_CLOCK,
    UI_DISPLAY_MODE_IAP,
    UI_DISPLAY_MODE_NONE,
}ui_display_mode_enum;

typedef enum {
    UI_EMOTE_SLEEP,
    UI_EMOTE_WAKE,
    UI_EMOTE_NONE
}ui_emote_enum;

typedef struct {
    uint16_t year;    /* 完整年份, 如 2026 */
    uint8_t  month;   /* 1 ~ 12 */
    uint8_t  day;     /* 1 ~ 31 */
    uint8_t  hour;    /* 0 ~ 23 */
    uint8_t  minute;  /* 0 ~ 59 */
    uint8_t  second;  /* 0 ~ 59 */
} clock_time_t;

typedef struct {
    ui_status_enum connect_state;
    ui_status_enum wake_state;
    ui_status_enum working_state;
} ui_notify_struct;

typedef struct {
    const uint8_t *const *frames;  // 指向帧指针数组
    uint8_t frameCount;            // 该表情的帧数
} emote_anim_struct;

u8g2_t *ui_get_u8g2_handle();

void init_ui();
void ui_suspend_task();
void ui_resume_task();
QueueHandle_t *ui_get_cmd_word_queue();

void ui_update_connect_state(ui_status_enum status);
void ui_notify(void);
void ui_update_wake_state(ui_status_enum status);
void ui_update_working_state(ui_status_enum status);
void ui_update_emote(ui_emote_enum emote);
void ui_update_main_area_mode(uint8_t mode);
uint8_t ui_get_main_area_mode();
void ui_set_saved_display_mode(uint8_t mode);
void ui_apply_saved_display_mode(void);
void ui_enter_update_mode(uint8_t countdown_seconds);
void ui_update_clock_data(uint16_t year, uint8_t month, uint8_t day, uint8_t hour, uint8_t minute, uint8_t second);

#endif