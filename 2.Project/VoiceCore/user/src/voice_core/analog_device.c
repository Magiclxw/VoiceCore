#include "analog_device.h"
#include "data_manager.h"
#include "hid_protocol.h"
#include "task.h"
#include "timers.h"
#include "uni_log.h"
#include "string.h"

#define TAG "analog_dev"

const uint8_t conv_table[128][2] = { HID_ASCII_TO_KEYCODE };

static uint8_t auto_click_counter = 0;
static uint8_t s_type;
static uint8_t s_count;
static uint8_t s_button;
static uint8_t s_interval_10ms;
static uint16_t s_coor_x;
static uint16_t s_coor_y;
static uint8_t s_scroll;
static TickType_t s_last_click_tick = 0;


static void kb_input_ascii(char c);
static void kb_input_combination_key(uint8_t modifier, uint8_t k0, uint8_t k1, uint8_t k2, uint8_t k3, uint8_t k4, uint8_t k5);
static void kb_press_key(uint8_t modifier, uint8_t keycode);
static void kb_click_media_acpi_key(uint16_t key_code);
static void kb_click_media_key(uint32_t key_code);
static void mouse_click(uint8_t button);
static void mouse_press(uint8_t button);
static void mouse_release();
static void kb_release_all_keys(void);
static void mouse_move(int16_t x_offset, int16_t y_offset);
static bool add_pressed_key(uint8_t keycode);
static bool remove_pressed_key(uint8_t keycode);
static void send_current_key_state(void);


static void kb_input_ascii(char c) {
    uint8_t keycode[6] = {0};
    uint8_t modifier = 0;
    if (conv_table[(uint8_t)c][0]) modifier = KEYBOARD_MODIFIER_LEFTSHIFT;
    keycode[0] = conv_table[(uint8_t)c][1];
    ch9329_send_kb_data(modifier, keycode);
    uni_msleep(5);
    keycode[0] = 0;
    ch9329_send_kb_data(0, keycode);
}

static void kb_input_combination_key(uint8_t modifier, uint8_t k0, uint8_t k1,
                                     uint8_t k2, uint8_t k3, uint8_t k4, uint8_t k5) {
    uint8_t keycode[6] = {k0, k1, k2, k3, k4, k5};
    ch9329_send_kb_data(modifier, keycode);
    uni_msleep(DEVICE_CLICK_INTERVAL_MS);
    memset(keycode, 0, 6);
    ch9329_send_kb_data(0, keycode);
}

static void kb_press_key(uint8_t modifier, uint8_t keycode) {
    uint8_t keycode_array[6] = {0};
    keycode_array[0] = keycode;
    ch9329_send_kb_data(modifier, keycode_array);
}

static void kb_click_media_acpi_key(uint16_t key_code) {
    ch9329_send_kb_media_acpi_data(key_code);
    uni_msleep(DEVICE_CLICK_INTERVAL_MS);
    ch9329_send_kb_media_acpi_data(MEDIA_KEY_CODE_ACPI_RELEASE);
}

static void kb_click_media_key(uint32_t key_code) {
    ch9329_send_kb_media_data(key_code);
    uni_msleep(DEVICE_CLICK_INTERVAL_MS);
    ch9329_send_kb_media_data(MEDIA_KEY_CODE_RELEASE);
}

static void mouse_click(uint8_t button) {
    ch9329_send_mouse_rel_data(button, 0, 0, 0);
    uni_msleep(DEVICE_CLICK_INTERVAL_MS);
    ch9329_send_mouse_rel_data(0, 0, 0, 0);
}

static void mouse_press(uint8_t button) {
    ch9329_send_mouse_rel_data(button, 0, 0, 0);
}

static void mouse_release() {
    ch9329_send_mouse_rel_data(0, 0, 0, 0);
}

static void kb_release_all_keys(void) {
    uint8_t keycode[6] = {0};
    ch9329_send_kb_data(0, keycode);
}

static void kb_input_string(const char *str) {
  while (*str) {
    kb_input_ascii(*str);
    str++;
  }
}

static void mouse_move(int16_t x_offset, int16_t y_offset) {
    ch9329_send_mouse_rel_data(0, x_offset, y_offset, 0);
}

void exec_keep_awake() {
    static int step = 0;          // 当前步骤: 0=右, 1=下, 2=左, 3=上
    static int sub_step = 0;      // 当前边内的子步数
    const int steps_per_side = 10; // 每条边分为多少步移动完成 (数值越大越平滑但速度慢，越小越快但跳跃感强)
    const int move_offset = 1;     // 每一步移动的像素距离
    
    int16_t x_offset = 0;
    int16_t y_offset = 0;

    switch (step) {
        case 0: // 向右移动
        x_offset = move_offset;
        break;
        case 1: // 向下移动
        y_offset = move_offset;
        break;
        case 2: // 向左移动
        x_offset = -move_offset;
        break;
        case 3: // 向上移动
        y_offset = -move_offset;
        break;
        default:
        step = 0;
        return;
    }

    // 执行移动
    mouse_move(x_offset, y_offset);

    // 更新子步数
    sub_step++;
    
    // 如果当前边移动完毕，切换到下一条边
    if (sub_step >= steps_per_side) {
        sub_step = 0;
        step = (step + 1) % 4; // 0->1->2->3->0 循环
    }
}

void ad_update_auto_click_env() {
    auto_click_counter = 0;
    s_last_click_tick = 0;
    dm_read_auto_click_data(0, &s_type, &s_count, &s_button, &s_interval_10ms, &s_coor_x, &s_coor_y, &s_scroll);
}


bool exec_auto_click() {
  TickType_t now = xTaskGetTickCount();
  uint32_t interval_ms = (uint32_t)s_interval_10ms * 10;

  if (s_last_click_tick != 0 && interval_ms > 0 &&
      (now - s_last_click_tick) < (interval_ms)) {
    return true;
  }
  s_last_click_tick = now;

  if (s_count == 0) {
    if (s_type == kAutoClickTypeMouse) {
      ch9329_send_mouse_abs_data(s_button, s_coor_x, s_coor_y, s_scroll);
      vTaskDelay(DEVICE_CLICK_INTERVAL_MS);
      ch9329_send_mouse_abs_data(0, s_coor_x, s_coor_y, 0);
    } else if (s_type == kAutoClickTypeKeyboard) {
      kb_input_combination_key(0, s_button, 0, 0, 0, 0, 0);
    }
  } else {
    if (auto_click_counter < s_count) {
      if (s_type == kAutoClickTypeMouse) {
        ch9329_send_mouse_abs_data(s_button, s_coor_x, s_coor_y, s_scroll);
        vTaskDelay(DEVICE_CLICK_INTERVAL_MS);
        ch9329_send_mouse_abs_data(0, s_coor_x, s_coor_y, 0);
      } else if (s_type == kAutoClickTypeKeyboard) {
        kb_input_combination_key(0, s_button, 0, 0, 0, 0, 0);
      }
      auto_click_counter++;
      return true;
    } else {
      auto_click_counter = 0;
      return false;
    }
  }
  return true;
}

void exec_unlock_device() {
    uint8_t length = 0;
    uint8_t password[PC_PASSWORD_LEN] = {};
    dm_read_pc_password(&length, password);
    if (length == 0) {
        return;
    }
    // 先按下ESC，防止未显示输入框
    kb_input_combination_key(0, HID_KEY_ESCAPE, 0, 0, 0, 0, 0);
    vTaskDelay(500);
    kb_input_string(password);
    // 输入回车
    kb_input_combination_key(0, HID_KEY_ENTER, 0, 0, 0, 0, 0);
}

bool exec_global_cmd(const char *cmd) {
    LOGT(TAG, "exec glaobal");
    if (strcmp(cmd, CMD_SELECT_ALL) == 0)   { LOGT(TAG, "exec glaobal select all");kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_A,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_UNLOCK_DEVICE) == 0) {exec_unlock_device();}
    else if (strcmp(cmd, CMD_COPY) == 0)     { kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_C,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_CUT) == 0)      { kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_X,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_UNDO) == 0)     { kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_Z,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_REDO) == 0)     { kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_Y,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_PASTE) == 0)    { kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_V,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_SLEEP_LOCK) == 0) { kb_input_combination_key(KEYBOARD_MODIFIER_LEFTGUI, HID_KEY_L,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_FIND) == 0)     { kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_F,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_REPLACE) == 0)  { kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_H,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_LEFT_CLICK) == 0)  { mouse_click(MOUSE_BUTTON_LEFT); }
    else if (strcmp(cmd, CMD_RIGHT_CLICK) == 0) { mouse_click(MOUSE_BUTTON_RIGHT); }
    else if (strcmp(cmd, CMD_MUTE) == 0)     { kb_click_media_key(MEDIA_KEY_CODE_MUTE); }
    else if (strcmp(cmd, CMD_PLAY_PAUSE) == 0) { kb_click_media_key(MEDIA_KEY_CODE_PLAY_PAUSE); }
    else if (strcmp(cmd, CMD_VOL_UP) == 0)   { kb_click_media_key(MEDIA_KEY_CODE_VOLUME_UP); }
    else if (strcmp(cmd, CMD_VOL_DOWN) == 0) { kb_click_media_key(MEDIA_KEY_CODE_VOLUME_DOWN); }
    else if (strcmp(cmd, CMD_OPEN_MAIL) == 0)    { kb_click_media_key(MEDIA_KEY_CODE_EMAIL); }
    else if (strcmp(cmd, CMD_OPEN_CALC) == 0)    { kb_click_media_key(MEDIA_KEY_CODE_CALCULATOR); }
    else if (strcmp(cmd, CMD_OPEN_PC) == 0)      { kb_click_media_key(MEDIA_KEY_CODE_COMPUTER); }
    else if (strcmp(cmd, CMD_OPEN_BROWSER) == 0) { kb_click_media_key(MEDIA_KEY_CODE_EXPLORER); }
    else if (strcmp(cmd, CMD_KEY_1) == 0)    { kb_input_combination_key(0, HID_KEY_1,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_KEY_2) == 0)    { kb_input_combination_key(0, HID_KEY_2,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_KEY_3) == 0)    { kb_input_combination_key(0, HID_KEY_3,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_NEXT_TRACK) == 0)   { kb_click_media_key(MEDIA_KEY_CODE_NEXT_TRACK); }
    else if (strcmp(cmd, CMD_PREV_TRACK) == 0)   { kb_click_media_key(MEDIA_KEY_CODE_PREV_TRACK); }
    else if (strcmp(cmd, CMD_SCROLL_UP) == 0)   { ch9329_send_mouse_rel_data(0, 0, 0, 1); }
    else if (strcmp(cmd, CMD_SCROLL_DOWN) == 0)   { ch9329_send_mouse_rel_data(0, 0, 0, -1); }
    else if (strcmp(cmd, CMD_ARROW_UP) == 0)  { kb_input_combination_key(0, HID_KEY_ARROW_UP,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_ARROW_DOWN) == 0)  { kb_input_combination_key(0, HID_KEY_ARROW_DOWN,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_ARROW_LEFT) == 0)  { kb_input_combination_key(0, HID_KEY_ARROW_LEFT,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_ARROW_RIGHT) == 0)  { kb_input_combination_key(0, HID_KEY_ARROW_RIGHT,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_DELETE) == 0)  { kb_input_combination_key(0, HID_KEY_DELETE,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_BACKSPACE) == 0)  { kb_input_combination_key(0, HID_KEY_BACKSPACE,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_ENTER) == 0)  { kb_input_combination_key(0, HID_KEY_ENTER,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_CAPSLOCK) == 0)  { kb_input_combination_key(0, HID_KEY_CAPS_LOCK,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_KEYPAD) == 0)  { kb_input_combination_key(0, HID_KEY_NUM_LOCK,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_ESC) == 0)  { kb_input_combination_key(0, HID_KEY_ESCAPE,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_NUM_0) == 0)  { kb_input_combination_key(0, HID_KEY_KEYPAD_0,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_NUM_1) == 0)  { kb_input_combination_key(0, HID_KEY_KEYPAD_1,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_NUM_2) == 0)  { kb_input_combination_key(0, HID_KEY_KEYPAD_2,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_NUM_3) == 0)  { kb_input_combination_key(0, HID_KEY_KEYPAD_3,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_NUM_4) == 0)  { kb_input_combination_key(0, HID_KEY_KEYPAD_4,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_NUM_5) == 0)  { kb_input_combination_key(0, HID_KEY_KEYPAD_5,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_NUM_6) == 0)  { kb_input_combination_key(0, HID_KEY_KEYPAD_6,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_NUM_7) == 0)  { kb_input_combination_key(0, HID_KEY_KEYPAD_7,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_NUM_8) == 0)  { kb_input_combination_key(0, HID_KEY_KEYPAD_8,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_NUM_9) == 0)  { kb_input_combination_key(0, HID_KEY_KEYPAD_9,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_NUM_PLUS) == 0)  { kb_input_combination_key(0, HID_KEY_KEYPAD_ADD,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_NUM_SUB) == 0)  { kb_input_combination_key(0, HID_KEY_KEYPAD_SUBTRACT,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_NUM_MULT) == 0)  { kb_input_combination_key(0, HID_KEY_KEYPAD_MULTIPLY,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_NUM_DIV) == 0)  { kb_input_combination_key(0, HID_KEY_KEYPAD_DIVIDE,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_NUM_EQUAL) == 0)  { kb_input_combination_key(0, HID_KEY_KEYPAD_EQUAL,0,0,0,0,0); }
    else { return false; }
    return true;
}

bool exec_delta_force_cmd(const char *cmd) {
    if (strcmp(cmd, CMD_DF_FLASH) == 0)         { kb_input_combination_key(0, HID_KEY_U,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_DF_IR) == 0)            { kb_input_combination_key(0, HID_KEY_Y,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_DF_TOGGLE_ZOOM) == 0)   { kb_input_combination_key(0, HID_KEY_N,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_DF_BIPOD) == 0)         { kb_input_combination_key(0, HID_KEY_J,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_DF_RANGE_FIND) == 0)    { kb_input_combination_key(0, HID_KEY_K,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_DF_CLEAR_DEBUFF) == 0)  { kb_input_combination_key(0, HID_KEY_H,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_DF_HEAL) == 0)          { kb_input_combination_key(0, HID_KEY_5,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_DF_TOGGLE_MAP) == 0)    { kb_input_combination_key(0, HID_KEY_M,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_DF_DEFENSE) == 0)       { kb_input_combination_key(0, HID_KEY_G,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_DF_FLARE) == 0)         { kb_input_combination_key(0, HID_KEY_X,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_DF_TOGGLE_FLY_MODE) == 0) { kb_input_combination_key(0, HID_KEY_Z,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_DF_TOGGLE_VIEW) == 0)   { kb_input_combination_key(0, HID_KEY_C,0,0,0,0,0); }
    // else if (strcmp(cmd, CMD_DF_PREPARE_THROW) == 0) { kb_release_all_keys(); kb_press_key(0, HID_KEY_V); }
    else { return false; }
    return true;
}



bool exec_pubg_cmd(const char *cmd) {
    if (strcmp(cmd, CMD_PUBG_PRONE) == 0)         { kb_input_combination_key(0, HID_KEY_Z,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_PUBG_CROUCH) == 0)       { kb_input_combination_key(0, HID_KEY_C,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_PUBG_FIRING_MODE) == 0)  { kb_input_combination_key(0, HID_KEY_B,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_PUBG_HOLSTER) == 0)      { kb_input_combination_key(0, HID_KEY_X,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_PUBG_SIGHT_CHANGE) == 0) { }
    else if (strcmp(cmd, CMD_PUBG_FRAG_GRENADE) == 0) { kb_input_combination_key(0, HID_KEY_KEYPAD_1,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_PUBG_STUN_GRENADE) == 0) { kb_input_combination_key(0, HID_KEY_KEYPAD_2,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_PUBG_SMOKE_GRENADE) == 0){ kb_input_combination_key(0, HID_KEY_KEYPAD_3,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_PUBG_MOLOTOV) == 0)      { kb_input_combination_key(0, HID_KEY_KEYPAD_4,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_PUBG_DECOY_GRENADE) == 0){ kb_input_combination_key(0, HID_KEY_KEYPAD_5,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_PUBG_SPIKE_TRAP) == 0)   { kb_input_combination_key(0, HID_KEY_KEYPAD_6,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_PUBG_STICKY_BOMB) == 0)  { kb_input_combination_key(0, HID_KEY_KEYPAD_7,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_PUBG_BZ_GRENADE) == 0)   { kb_input_combination_key(0, HID_KEY_KEYPAD_8,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_PUBG_INSPECT_WEAPON) == 0) { kb_input_combination_key(0, HID_KEY_J,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_PUBG_MED_KIT) == 0)      { kb_input_combination_key(0, HID_KEY_7,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_PUBG_FIRST_AID) == 0)    { kb_input_combination_key(0, HID_KEY_8,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_PUBG_BANDAGE) == 0)      { kb_input_combination_key(0, HID_KEY_9,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_PUBG_HEAL) == 0)         { kb_input_combination_key(0, HID_KEY_MINUS,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_PUBG_AD_SYRINGE) == 0)   { kb_input_combination_key(0, HID_KEY_KEYPAD_SUBTRACT,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_PUBG_PAIN_KILLER) == 0)  { kb_input_combination_key(0, HID_KEY_KEYPAD_ADD,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_PUBG_ENERGY_DRINK) == 0) { kb_input_combination_key(0, HID_KEY_KEYPAD_DECIMAL,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_PUBG_TOGGLE_MAP) == 0) { kb_input_combination_key(0, HID_KEY_M,0,0,0,0,0); }
    else if (strcmp(cmd, CMD_PUBG_EMOTE_1) == 0) { kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_KEYPAD_1, 0, 0, 0, 0, 0); }
    else if (strcmp(cmd, CMD_PUBG_EMOTE_2) == 0) { kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_KEYPAD_2, 0, 0, 0, 0, 0); }
    else if (strcmp(cmd, CMD_PUBG_EMOTE_3) == 0) { kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_KEYPAD_3, 0, 0, 0, 0, 0); }
    else if (strcmp(cmd, CMD_PUBG_EMOTE_4) == 0) { kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_KEYPAD_4, 0, 0, 0, 0, 0); }
    else if (strcmp(cmd, CMD_PUBG_EMOTE_5) == 0) { kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_KEYPAD_5, 0, 0, 0, 0, 0); }
    else if (strcmp(cmd, CMD_PUBG_EMOTE_6) == 0) { kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_KEYPAD_6, 0, 0, 0, 0, 0); }
    else if (strcmp(cmd, CMD_PUBG_EMOTE_7) == 0) { kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_KEYPAD_7, 0, 0, 0, 0, 0); }
    else if (strcmp(cmd, CMD_PUBG_EMOTE_8) == 0) { kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_KEYPAD_8, 0, 0, 0, 0, 0); }
    else { return false; }
    return true;
}

bool exec_overwatch_cmd(const char *cmd) {
    if (strcmp(cmd, CMD_OW_SWITCH_CAP) == 0)    {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_KEYPAD_1,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_OW_CAP1) == 0)     {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_KEYPAD_2,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_OW_CAP2) == 0)     {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_KEYPAD_3,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_OW_EMOTE1) == 0)     {kb_input_combination_key(0, HID_KEY_ARROW_UP,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_OW_EMOTE2) == 0)     {kb_input_combination_key(0, HID_KEY_ARROW_DOWN,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_OW_EMOTE3) == 0)     {kb_input_combination_key(0, HID_KEY_ARROW_LEFT,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_OW_EMOTE4) == 0)     {kb_input_combination_key(0, HID_KEY_ARROW_RIGHT,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_OW_SPEECH1) == 0)     {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_ARROW_UP,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_OW_SPEECH2) == 0)     {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_ARROW_DOWN,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_OW_SPEECH3) == 0)     {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_ARROW_LEFT,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_OW_SPEECH4) == 0)     {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_ARROW_RIGHT,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_OW_ULTIMATE_SKILL) == 0)       {kb_input_combination_key(0, HID_KEY_Z,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_OW_HELLO) == 0)                {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_KEYPAD_4,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_OW_NEED_HEAL) == 0)            {kb_input_combination_key(0, HID_KEY_X,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_OW_COME_TOGETHER) == 0)        {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_KEYPAD_5,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_OW_UNDERSTAND) == 0)           {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_KEYPAD_6,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_OW_THANK) == 0)                {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_KEYPAD_7,0,0,0,0,0);}
    else { return false; }
    return true;
}

bool exec_arena_breakout_cmd(const char *cmd) {
    if (strcmp(cmd, CMD_AB_CROUCH) == 0)                {kb_input_combination_key(0, HID_KEY_C,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AB_PRONE) == 0)            {kb_input_combination_key(0, HID_KEY_Z,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AB_SILENT_STEPS) == 0)     {kb_input_combination_key(0, HID_KEY_CAPS_LOCK,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AB_SUPER_POWER) == 0)      {kb_input_combination_key(0, HID_KEY_GRAVE,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AB_CHECK_MAGACINE) == 0)   {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTALT, HID_KEY_T,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AB_SWITCH_FIRE_MODE) == 0) {kb_input_combination_key(0, HID_KEY_B,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AB_CHECK_FIRE_MODE) == 0)  {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTALT, HID_KEY_B,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AB_INSPECT_WEAPON) == 0)   {kb_input_combination_key(0, HID_KEY_U,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AB_TOGGLE_ZOOM) == 0)      {
        uint8_t modifier = KEYBOARD_MODIFIER_LEFTALT;
        uint8_t keycode[6] = {0, 0, 0, 0, 0, 0};
        ch9329_send_kb_data(modifier, keycode);
        ch9329_send_mouse_rel_data(2, 0, 0, 0);
        ch9329_send_kb_data(0, keycode);
        ch9329_send_mouse_rel_data(0, 0, 0, 0);
    }
    else if (strcmp(cmd, CMD_AB_TOGGLE_EQUIPMENT) == 0) {kb_input_combination_key(0, HID_KEY_T,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AB_TOGGLE_DEVICE) == 0)    {kb_input_combination_key(0, HID_KEY_N,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AB_HEAL) == 0)             {kb_input_combination_key(0, HID_KEY_V,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AB_TOGGLE_MAP) == 0)       {kb_input_combination_key(0, HID_KEY_M,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AB_ADD_BULLET) == 0)       {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTALT, HID_KEY_V,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AB_SHORTCUT_5) == 0)       {kb_input_combination_key(0, HID_KEY_KEYPAD_5,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AB_SHORTCUT_6) == 0)       {kb_input_combination_key(0, HID_KEY_KEYPAD_6,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AB_SHORTCUT_7) == 0)       {kb_input_combination_key(0, HID_KEY_KEYPAD_7,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AB_SHORTCUT_8) == 0)       {kb_input_combination_key(0, HID_KEY_KEYPAD_8,0,0,0,0,0);}
    else { return false; }
    return true;
}

bool exec_gta5_cmd(const char *cmd) {
    if (strcmp(cmd, CMD_GTA5_EAT_SNACKS) == 0) {
        uint8_t keycode_array[6] = {HID_KEY_TAB, 0, 0, 0, 0, 0};
        ch9329_send_kb_data(0, keycode_array);
        uni_msleep(400);
        keycode_array[1] = HID_KEY_C;
        ch9329_send_kb_data(0, keycode_array);
        uni_msleep(100);
        keycode_array[1] = 0;
        ch9329_send_kb_data(0, keycode_array);
        uni_msleep(100);
        kb_release_all_keys();
    } else if (strcmp(cmd, CMD_GTA5_ARMOUR) == 0) {
        uint8_t keycode_array[6] = {HID_KEY_TAB, 0, 0, 0, 0, 0};
        ch9329_send_kb_data(0, keycode_array);
        uni_msleep(400);
        keycode_array[1] = HID_KEY_V;
        ch9329_send_kb_data(0, keycode_array);
        uni_msleep(100);
        keycode_array[1] = 0;
        ch9329_send_kb_data(0, keycode_array);
        uni_msleep(100);
        kb_release_all_keys();
    } else if (strcmp(cmd, CMD_GTA5_MENU_SNACKS) == 0) {
        kb_input_combination_key(0, HID_KEY_M, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_DOWN, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_DOWN, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_DOWN, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ENTER, 0, 0, 0, 0, 0);
    } else if (strcmp(cmd, CMD_GTA5_MENU_ARMOUR) == 0) {
        kb_input_combination_key(0, HID_KEY_M, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_DOWN, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_DOWN, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_DOWN, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ENTER, 0, 0, 0, 0, 0);
    } else if (strcmp(cmd, CMD_GTA5_PASSIVE_MODE) == 0) {
        kb_input_combination_key(0, HID_KEY_M, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_UP, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ENTER, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_M, 0, 0, 0, 0, 0);
    } else if (strcmp(cmd, CMD_GTA5_AMMUNITION) == 0) {
        kb_input_combination_key(0, HID_KEY_M, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_DOWN, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_DOWN, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_DOWN, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_DOWN, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ENTER, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ENTER, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_LEFT, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_DOWN, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_M, 0, 0, 0, 0, 0);
    } else if (strcmp(cmd, CMD_GTA5_CALL_VEHICLE) == 0) {
        kb_input_combination_key(0, HID_KEY_M, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_DOWN, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_DOWN, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ENTER, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ENTER, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_M, 0, 0, 0, 0, 0);
    } else if (strcmp(cmd, CMD_GTA5_OPEN_MSG) == 0) {
        kb_input_combination_key(0, HID_KEY_ARROW_UP, 0, 0, 0, 0, 0);
        vTaskDelay(1000);
        kb_input_combination_key(0, HID_KEY_ARROW_LEFT, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ENTER, 0, 0, 0, 0, 0);
    } else if (strcmp(cmd, CMD_GTA5_LINKMAN) == 0) {
        kb_input_combination_key(0, HID_KEY_ARROW_UP, 0, 0, 0, 0, 0);
        vTaskDelay(1000);
        kb_input_combination_key(0, HID_KEY_ARROW_RIGHT, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ENTER, 0, 0, 0, 0, 0);
    } else if (strcmp(cmd, CMD_GTA5_MANAGE_VEHICLE) == 0) {
        kb_input_combination_key(0, HID_KEY_M, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_DOWN, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_DOWN, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ENTER, 0, 0, 0, 0, 0);
    } else if (strcmp(cmd, CMD_GTA5_RETURN_VEHICLE) == 0) {
        kb_input_combination_key(0, HID_KEY_M, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_DOWN, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_DOWN, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ENTER, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_DOWN, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_DOWN, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_DOWN, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_DOWN, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_DOWN, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ENTER, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_M, 0, 0, 0, 0, 0);
    } else if (strcmp(cmd, CMD_GTA5_CLEAR_VEHICLE) == 0) {
        kb_input_combination_key(0, HID_KEY_M, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_DOWN, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_DOWN, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ENTER, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_DOWN, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_DOWN, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_DOWN, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_DOWN, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_DOWN, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_DOWN, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ENTER, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ENTER, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_M, 0, 0, 0, 0, 0);
    } else if (strcmp(cmd, CMD_GTA5_SERVICE_VEHICLE) == 0) {
        kb_input_combination_key(0, HID_KEY_M, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_DOWN, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_DOWN, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_DOWN, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ENTER, 0, 0, 0, 0, 0);
    } else if (strcmp(cmd, CMD_GTA5_APPEARANCE) == 0) {
        kb_input_combination_key(0, HID_KEY_M, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_DOWN, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_DOWN, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_DOWN, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_DOWN, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_DOWN, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ENTER, 0, 0, 0, 0, 0);
    } else if (strcmp(cmd, CMD_GTA5_HIGHLIGHT_PLAYER) == 0) {
        kb_input_combination_key(0, HID_KEY_M, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_UP, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_UP, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_UP, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ENTER, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_UP, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_UP, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ENTER, 0, 0, 0, 0, 0);
    } else if (strcmp(cmd, CMD_GTA5_JOIN_FRIENDS) == 0) {
        kb_input_combination_key(0, HID_KEY_P, 0, 0, 0, 0, 0);
        vTaskDelay(500);
        kb_input_combination_key(0, HID_KEY_ARROW_RIGHT, 0, 0, 0, 0, 0);
        vTaskDelay(500);
        kb_input_combination_key(0, HID_KEY_ENTER, 0, 0, 0, 0, 0);
        vTaskDelay(500);
        kb_input_combination_key(0, HID_KEY_ARROW_DOWN, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ENTER, 0, 0, 0, 0, 0);
    } else if (strcmp(cmd, CMD_GTA5_NEW_SITUATION) == 0) {
        kb_input_combination_key(0, HID_KEY_P, 0, 0, 0, 0, 0);
        vTaskDelay(500);
        kb_input_combination_key(0, HID_KEY_ARROW_RIGHT, 0, 0, 0, 0, 0);
        vTaskDelay(500);
        kb_input_combination_key(0, HID_KEY_ENTER, 0, 0, 0, 0, 0);
        vTaskDelay(500);
        kb_input_combination_key(0, HID_KEY_ARROW_UP, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_UP, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_UP, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ARROW_UP, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ENTER, 0, 0, 0, 0, 0);
        vTaskDelay(CLICK_INTERVAL);
        kb_input_combination_key(0, HID_KEY_ENTER, 0, 0, 0, 0, 0);
    } else if (strcmp(cmd, CMD_GTA5_UNARMED) == 0) {
        kb_input_combination_key(0, HID_KEY_1, 0, 0, 0, 0, 0);
    } else if (strcmp(cmd, CMD_GTA5_MELEE_WEAPON) == 0) {
        kb_input_combination_key(0, HID_KEY_2, 0, 0, 0, 0, 0);
    } else if (strcmp(cmd, CMD_GTA5_SHOTGUN) == 0) {
        kb_input_combination_key(0, HID_KEY_3, 0, 0, 0, 0, 0);
    } else if (strcmp(cmd, CMD_GTA5_HEAVY_WEAPON) == 0) {
        kb_input_combination_key(0, HID_KEY_4, 0, 0, 0, 0, 0);
    } else if (strcmp(cmd, CMD_GTA5_SPECIAL_WEAPON) == 0) {
        kb_input_combination_key(0, HID_KEY_5, 0, 0, 0, 0, 0);
    } else if (strcmp(cmd, CMD_GTA5_PISTOL) == 0) {
        kb_input_combination_key(0, HID_KEY_6, 0, 0, 0, 0, 0);
    } else if (strcmp(cmd, CMD_GTA5_SUBMACHINE_GUN) == 0) {
        kb_input_combination_key(0, HID_KEY_7, 0, 0, 0, 0, 0);
    } else if (strcmp(cmd, CMD_GTA5_ASSAULT_RIFLE) == 0) {
        kb_input_combination_key(0, HID_KEY_8, 0, 0, 0, 0, 0);
    } else if (strcmp(cmd, CMD_GTA5_SNIPER_RIFLE) == 0) {
        kb_input_combination_key(0, HID_KEY_9, 0, 0, 0, 0, 0);
    } else { return false; }
    return true;
}

bool exec_pr_cmd(const char *cmd) {
    if (strcmp(cmd, CMD_AE_FENGE) == 0)                {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_K,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AE_PLFG) == 0)            {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL|KEYBOARD_MODIFIER_LEFTSHIFT, HID_KEY_K,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AE_MOUSE_SEL) == 0)    {kb_input_combination_key(0, HID_KEY_V,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AE_MOUSE_CUT) == 0)    {kb_input_combination_key(0, HID_KEY_C,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AE_SEL_LEFT) == 0)    {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTSHIFT, HID_KEY_A,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AE_SEL_RIGHT) == 0)    {kb_input_combination_key(0, HID_KEY_A,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AE_ZGCI) == 0)    {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTSHIFT, HID_KEY_BACKSPACE,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AE_XFKG) == 0)    {kb_input_combination_key(0, HID_KEY_S,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AE_LDKG) == 0)    {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_L,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AE_YLZKG) == 0)    {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTSHIFT, HID_KEY_P,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AE_GDFD) == 0)    {kb_input_combination_key(0, HID_KEY_KEYPAD_ADD,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AE_GDSX) == 0)    {kb_input_combination_key(0, HID_KEY_KEYPAD_SUBTRACT,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AE_XYJC) == 0)    {kb_input_combination_key(0, HID_KEY_W,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AE_GJZMB) == 0)    {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTALT, HID_KEY_K,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AE_TJGJZ) == 0)    {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTSHIFT|KEYBOARD_MODIFIER_LEFTALT, HID_KEY_K,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AE_SJZXQ) == 0)    {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTSHIFT, HID_KEY_ARROW_LEFT,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AE_SJZXH) == 0)    {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTSHIFT, HID_KEY_ARROW_RIGHT,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AE_QJYLSF) == 0)    {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTSHIFT, HID_KEY_Z,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AE_QYPD) == 0)    {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTSHIFT, HID_KEY_E,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AE_TYPD) == 0)    {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTSHIFT, HID_KEY_E,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AE_FLYP) == 0)    {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTSHIFT|KEYBOARD_MODIFIER_LEFTALT, HID_KEY_L,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AE_HYYP) == 0)    {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTSHIFT|KEYBOARD_MODIFIER_LEFTALT, HID_KEY_L,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AE_TJBJ) == 0)    {kb_input_combination_key(0, HID_KEY_M,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AE_TJYSBJ) == 0)    {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTALT, HID_KEY_M,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AE_XYBJ) == 0)    {kb_input_combination_key(0, HID_KEY_2,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AE_SYBJ) == 0)    {kb_input_combination_key(0, HID_KEY_1,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AE_SYZ) == 0)    {kb_input_combination_key(0, HID_KEY_ARROW_LEFT,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AE_XYZ) == 0)    {kb_input_combination_key(0, HID_KEY_ARROW_RIGHT,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AE_SZ) == 0)    {kb_input_combination_key(0, HID_KEY_HOME,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AE_WZ) == 0)    {kb_input_combination_key(0, HID_KEY_END,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AE_SYFGD) == 0)    {kb_input_combination_key(0, HID_KEY_ARROW_UP,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AE_XYFGD) == 0)    {kb_input_combination_key(0, HID_KEY_ARROW_DOWN,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AE_QYRD) == 0)    {kb_input_combination_key(0, HID_KEY_I,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AE_QYCD) == 0)    {kb_input_combination_key(0, HID_KEY_O,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AE_XDQY) == 0)    {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTSHIFT, HID_KEY_X,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_AE_ZNYC) == 0)    {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTSHIFT, HID_KEY_L,0,0,0,0,0);}
    else { return false; }
    return true;
}

bool exec_km_cmd(const char *cmd) {
    if (strcmp(cmd, CMD_KM_A) == 0)      {kb_input_combination_key(0, HID_KEY_A,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_KM_B) == 0) {kb_input_combination_key(0, HID_KEY_B,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_KM_C) == 0) {kb_input_combination_key(0, HID_KEY_C,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_KM_D) == 0) {kb_input_combination_key(0, HID_KEY_D,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_KM_E) == 0) {kb_input_combination_key(0, HID_KEY_E,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_KM_F) == 0) {kb_input_combination_key(0, HID_KEY_F,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_KM_G) == 0) {kb_input_combination_key(0, HID_KEY_G,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_KM_H) == 0) {kb_input_combination_key(0, HID_KEY_H,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_KM_I) == 0) {kb_input_combination_key(0, HID_KEY_I,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_KM_J) == 0) {kb_input_combination_key(0, HID_KEY_J,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_KM_K) == 0) {kb_input_combination_key(0, HID_KEY_K,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_KM_L) == 0) {kb_input_combination_key(0, HID_KEY_L,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_KM_M) == 0) {kb_input_combination_key(0, HID_KEY_M,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_KM_N) == 0) {kb_input_combination_key(0, HID_KEY_N,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_KM_O) == 0) {kb_input_combination_key(0, HID_KEY_O,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_KM_P) == 0) {kb_input_combination_key(0, HID_KEY_P,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_KM_Q) == 0) {kb_input_combination_key(0, HID_KEY_Q,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_KM_R) == 0) {kb_input_combination_key(0, HID_KEY_R,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_KM_S) == 0) {kb_input_combination_key(0, HID_KEY_S,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_KM_T) == 0) {kb_input_combination_key(0, HID_KEY_T,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_KM_U) == 0) {kb_input_combination_key(0, HID_KEY_U,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_KM_V) == 0) {kb_input_combination_key(0, HID_KEY_V,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_KM_W) == 0) {kb_input_combination_key(0, HID_KEY_W,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_KM_X) == 0) {kb_input_combination_key(0, HID_KEY_X,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_KM_Y) == 0) {kb_input_combination_key(0, HID_KEY_Y,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_KM_Z) == 0) {kb_input_combination_key(0, HID_KEY_Z,0,0,0,0,0);}
    else {return false;}
    return true;
}

bool exec_cellphone_cmd(const char *cmd) {
    if (strcmp(cmd, CMD_SWIP_UP) == 0) {
        ch9329_send_mouse_rel_data(0, 0, 0, -1);
        mouse_release();
    } else if (strcmp(cmd, CMD_SWIP_DOWN) == 0) {
        ch9329_send_mouse_rel_data(0, 0, 0, 1);
        mouse_release();
    } else if (strcmp(cmd, CMD_SWIP_LEFT) == 0) {
        uint8_t i;
        uint16_t start_pos = 512;
        ch9329_send_mouse_abs_data(MOUSE_BUTTON_LEFT, start_pos, 0 , 0);
        mouse_press(MOUSE_BUTTON_LEFT);
        for (i = 0; i < 40; i ++) {
            ch9329_send_mouse_rel_data(MOUSE_BUTTON_LEFT, -2, 0, 1);
            uni_msleep(1);
        }
        mouse_release();
    } else if (strcmp(cmd, CMD_SWIP_RIGHT) == 0) {
        uint8_t i;
        uint16_t start_pos = 512;
        mouse_press(MOUSE_BUTTON_LEFT);
        for (i = 0; i < 40; i ++) {
            ch9329_send_mouse_rel_data(MOUSE_BUTTON_LEFT, 2, 0, 1);
            uni_msleep(1);
        }
        mouse_release();
    } else {return false;}
    return true;
}

bool exec_ppt_cmd(const char *cmd) {
    if (strcmp(cmd, CMD_PPT_PLAY) == 0)      {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTSHIFT, HID_KEY_F5,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_PPT_PLAY_FROM_START) == 0) {kb_input_combination_key(0, HID_KEY_F5,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_PPT_NEXT_SLIDE) == 0) {kb_input_combination_key(0, HID_KEY_ARROW_DOWN,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_PPT_PREV_SLIDE) == 0) {kb_input_combination_key(0, HID_KEY_ARROW_UP,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_PPT_CLEAR_PEN) == 0) {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_A,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_PPT_PEN_BRUSH) == 0) {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_P,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_PPT_HIGHLIGHTER) == 0) {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_I,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_PPT_ERASER) == 0) {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_E,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_PPT_NEW_SLIDE) == 0) {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_M,0,0,0,0,0);}
    else {return false;}
    return true;
}

bool exec_word_cmd(const char *cmd) {
    if (strcmp(cmd, CMD_WORD_OVER_STRIKING) == 0)      {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_B,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_WORD_ITALIC) == 0) {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_I,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_WORD_UNDERLINE) == 0) {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_U,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_WORD_FONT_SIZE_UP) == 0) {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_BRACKET_RIGHT,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_WORD_FONT_SIZE_DOWN) == 0) {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_BRACKET_LEFT,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_WORD_ALIGN_LEFT) == 0) {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_L,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_WORD_ALIGN_CENTER) == 0) {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_E,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_WORD_ALIGN_RIGHT) == 0) {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_R,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_WORD_ALIGN_JUSTIFY) == 0) {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_J,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_WORD_SCREENSHOT) == 0) {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL | KEYBOARD_MODIFIER_LEFTALT, HID_KEY_X,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_WORD_TRANSLATE) == 0) {kb_input_combination_key(0, HID_KEY_F6,0,0,0,0,0);}
    else {return false;}
    return true;
}

bool exec_excel_cmd(const char *cmd) {
    if (strcmp(cmd, CMD_EXCEL_LINE_BREAK) == 0)      {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTALT, HID_KEY_ENTER,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_EXCEL_INPUT_DATE) == 0) {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_SEMICOLON,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_EXCEL_INPUT_TIME) == 0) {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL | KEYBOARD_MODIFIER_LEFTSHIFT, HID_KEY_SEMICOLON,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_EXCEL_HYPERLINK) == 0) {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_K,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_EXCEL_MOVE_UP) == 0) {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTSHIFT, HID_KEY_KEYPAD_ENTER,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_EXCEL_MOVE_DOWN) == 0) {kb_input_combination_key(0, HID_KEY_KEYPAD_ENTER,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_EXCEL_MOVE_LEFT) == 0) {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTSHIFT, HID_KEY_TAB,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_EXCEL_MOVE_RIGHT) == 0) {kb_input_combination_key(0, HID_KEY_TAB,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_EXCEL_MERGE_CELLS) == 0) {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_M,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_EXCEL_CONTEXT_MENU) == 0) {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTSHIFT, HID_KEY_F10,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_EXCEL_FILTER) == 0) {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL | KEYBOARD_MODIFIER_LEFTSHIFT, HID_KEY_L,0,0,0,0,0);}
    else if (strcmp(cmd, CMD_EXCEL_FLASH_FILL) == 0) {kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_E,0,0,0,0,0);}
    else {return false;}
    return true;
}