#include "analog_device.h"
#include "data_manager.h"
#include "hid_protocol.h"
#include "task.h"
#include "timers.h"
#include "uni_log.h"
#include "string.h"

#define TAG "analog_dev"

const uint8_t conv_table[128][2] = { HID_ASCII_TO_KEYCODE };


/* 绉佹湁鍑芥暟澹版槑 */
static void kb_input_ascii(char c);
static void kb_input_combination_key(uint8_t modifier, uint8_t k0, uint8_t k1, uint8_t k2, uint8_t k3, uint8_t k4, uint8_t k5);
static void kb_press_key(uint8_t keycode);
static void kb_click_media_acpi_key(uint16_t key_code);
static void kb_click_media_key(uint32_t key_code);
static void mouse_click(uint8_t button);
static void kb_release_all_keys(void);
static void mouse_move(int16_t x_offset, int16_t y_offset);
static bool add_pressed_key(uint8_t keycode);
static bool remove_pressed_key(uint8_t keycode);
static void send_current_key_state(void);

void init_device(void) {
    // 拉高模拟开关控制引脚，导通CH9329与USB通信
    user_gpio_init();
    user_gpio_set_mode(SWITCH_SIGNAL_GPIO, GPIO_MODE_OUT);
    user_gpio_set_pull_mode(SWITCH_SIGNAL_GPIO, GPIO_PULL_UP_DOWN);
    user_gpio_set_value(SWITCH_SIGNAL_GPIO, 1);
}

static void kb_input_ascii(char c) {
    uint8_t keycode[6] = {0};
    uint8_t modifier = 0;
    if (conv_table[(uint8_t)c][0]) modifier = KEYBOARD_MODIFIER_LEFTSHIFT;
    keycode[0] = conv_table[(uint8_t)c][1];
    ch9329_send_kb_data(modifier, keycode);
    uni_msleep(DEVICE_CLICK_INTERVAL_MS);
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

static void kb_press_key(uint8_t keycode) {
    uint8_t keycode_array[6] = {0};
    keycode_array[0] = keycode;
    ch9329_send_kb_data(0, keycode_array);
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

static void kb_release_all_keys(void) {
    uint8_t keycode[6] = {0};
    ch9329_send_kb_data(0, keycode);
}

static void mouse_move(int16_t x_offset, int16_t y_offset) {
    ch9329_send_mouse_rel_data(0, x_offset, y_offset, 0);
}


bool exec_global_cmd(const char *cmd) {
    LOGT(TAG, "exec glaobal");
    if (strcmp(cmd, CMD_SELECT_ALL) == 0)   { LOGT(TAG, "exec glaobal select all");kb_input_combination_key(KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_A,0,0,0,0,0); }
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
    else if (strcmp(cmd, CMD_MOUSE_UP) == 0)     { exec_start_mouse_move(kMouseMoveDirUp); }
    else if (strcmp(cmd, CMD_MOUSE_DOWN) == 0)   { exec_start_mouse_move(kMouseMoveDirDown); }
    else if (strcmp(cmd, CMD_MOUSE_LEFT) == 0)   { exec_start_mouse_move(kMouseMoveDirLeft); }
    else if (strcmp(cmd, CMD_MOUSE_RIGHT) == 0)  { exec_start_mouse_move(kMouseMoveDirRight); }
    else if (strcmp(cmd, CMD_MOUSE_STOP) == 0)   { exec_stop_mouse_move(); }
    else if (strcmp(cmd, CMD_NEXT_TRACK) == 0)   { kb_click_media_key(MEDIA_KEY_CODE_NEXT_TRACK); }
    else if (strcmp(cmd, CMD_PREV_TRACK) == 0)   { kb_click_media_key(MEDIA_KEY_CODE_PREV_TRACK); }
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
    else if (strcmp(cmd, CMD_DF_PREPARE_THROW) == 0) { kb_release_all_keys(); kb_press_key(HID_KEY_V); }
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

