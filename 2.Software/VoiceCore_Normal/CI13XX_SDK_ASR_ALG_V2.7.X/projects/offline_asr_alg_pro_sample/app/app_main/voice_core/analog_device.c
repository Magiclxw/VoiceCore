#include "analog_device.h"
#include "data_manager.h"
#include "task.h"
#include "timers.h"
#include "ci130x_gpio.h"
#include "ci130x_dpmu.h"

const uint8_t conv_table[128][2] =  { HID_ASCII_TO_KEYCODE };
static TimerHandle_t keep_alive_timer;
static TimerHandle_t auto_click_timer;
static TimerHandle_t mouse_move_timer;
static TaskHandle_t macro_task_handler;


static auto_click_t auto_click = {0};
static uint8_t auto_click_counter = 0;

// 全局/静态状态，记录当前按下的所有键
static uint8_t s_pressed_modifier = 0;               // 当前按下的修饰键掩码
static uint8_t s_pressed_keys[6] = {0}; // 当前按下的普通键码，0表示空闲

static uint8_t s_macro_step_count = 0;
static macro_data_t s_macro_data[MAX_MACRO_STEP] = {0};

static mouse_move_dir_e s_mouse_move_dir = kMouseMoveDirUp;

static const cmd_map_t global_combo_map[] = {
  {CMD_WORD_GB_SELECT_ALL,   KEYBOARD_MODIFIER_LEFTCTRL, {HID_KEY_A, 0,0,0,0,0}},
  {CMD_WORD_GB_COPY,         KEYBOARD_MODIFIER_LEFTCTRL, {HID_KEY_C, 0,0,0,0,0}},
  {CMD_WORD_GB_CUT,          KEYBOARD_MODIFIER_LEFTCTRL, {HID_KEY_X, 0,0,0,0,0}},
  {CMD_WORD_GB_UNDO,         KEYBOARD_MODIFIER_LEFTCTRL, {HID_KEY_Z, 0,0,0,0,0}},
  {CMD_WORD_GB_REDO,         KEYBOARD_MODIFIER_LEFTCTRL, {HID_KEY_Y, 0,0,0,0,0}},
  {CMD_WORD_GB_PASTE,        KEYBOARD_MODIFIER_LEFTCTRL, {HID_KEY_V, 0,0,0,0,0}},
  {CMD_WORD_GB_SLEEP_LOCK,   KEYBOARD_MODIFIER_LEFTGUI,  {HID_KEY_L, 0,0,0,0,0}},
  {CMD_WORD_GB_FIND,         KEYBOARD_MODIFIER_LEFTCTRL, {HID_KEY_F, 0,0,0,0,0}},
  {CMD_WORD_GB_REPLACE,      KEYBOARD_MODIFIER_LEFTCTRL, {HID_KEY_H, 0,0,0,0,0}},
};
static const int global_combo_count = sizeof(global_combo_map) / sizeof(global_combo_map[0]);

static const cmd_map_t delta_force_cmd_map[] = {
  {CMD_WORD_DF_FLASH,         0,       {HID_KEY_U, 0,0,0,0,0}},
  {CMD_WORD_DF_IR,            0,       {HID_KEY_Y, 0,0,0,0,0}},
  {CMD_WORD_DF_TOGGLE_ZOOM,   0,       {HID_KEY_N, 0,0,0,0,0}},
  {CMD_WORD_DF_BIPOD,         0,       {HID_KEY_J, 0,0,0,0,0}},
  {CMD_WORD_DF_RANGE_FIND,    0,       {HID_KEY_K, 0,0,0,0,0}},
  {CMD_WORD_DF_CLEAR_DEBUFF,  0,       {HID_KEY_H, 0,0,0,0,0}},
  {CMD_WORD_DF_HEAL,          0,       {HID_KEY_5, 0,0,0,0,0}},
  {CMD_WORD_DF_MAP,           0,       {HID_KEY_M, 0,0,0,0,0}},
  {CMD_WORD_DF_DEFENSE,       0,       {HID_KEY_G, 0,0,0,0,0}},
  {CMD_WORD_DF_FLARE,         0,       {HID_KEY_X, 0,0,0,0,0}},
  {CMD_WORD_DF_SWITCH_MODE,   0,       {HID_KEY_Z, 0,0,0,0,0}},
  {CMD_WORD_DF_SWITCH_VIEW,   0,       {HID_KEY_C, 0,0,0,0,0}},
  {CMD_WORD_DF_PREPARE_THROW, 0,       {HID_KEY_V, 0,0,0,0,0}},
};
static const int delta_force_cmd_count = sizeof(delta_force_cmd_map) / sizeof(delta_force_cmd_map[0]);

static const cmd_map_t pubg_cmd_map[] = {
  {CMD_WORD_PUBG_PRONE,             0,                                {HID_KEY_Z, 0,0,0,0,0}},
  {CMD_WORD_PUBG_CROUCH,            0,                                {HID_KEY_C, 0,0,0,0,0}},
  {CMD_WORD_PUBG_FIRING_MODE,       0,                                {HID_KEY_B, 0,0,0,0,0}},
  {CMD_WORD_PUBG_HOLSTER_WEAPON,    0,                                {HID_KEY_X, 0,0,0,0,0}},
  {CMD_WORD_PUBG_FRAG_GRENADE,      0,                                {HID_KEY_KEYPAD_1, 0,0,0,0,0}},
  {CMD_WORD_PUBG_STUN_GRENADE,      0,                                {HID_KEY_KEYPAD_2, 0,0,0,0,0}},
  {CMD_WORD_PUBG_SMOKE_GRENADE,     0,                                {HID_KEY_KEYPAD_3, 0,0,0,0,0}},
  {CMD_WORD_PUBG_MOLOTOV_COCKTAIL,  0,                                {HID_KEY_KEYPAD_4, 0,0,0,0,0}},
  {CMD_WORD_PUBG_DECOY_GRENADE,     0,                                {HID_KEY_KEYPAD_5, 0,0,0,0,0}},
  {CMD_WORD_PUBG_SPIKE_TRAP,        0,                                {HID_KEY_KEYPAD_6, 0,0,0,0,0}},
  {CMD_WORD_PUBG_STICKY_BOMB,       0,                                {HID_KEY_KEYPAD_7, 0,0,0,0,0}},
  {CMD_WORD_PUBG_BZ_GRENADE,        0,                                {HID_KEY_KEYPAD_8, 0,0,0,0,0}},
  {CMD_WORD_PUBG_INSPECT_WEAPON,    0,                                {HID_KEY_J, 0,0,0,0,0}},
  {CMD_WORD_PUBG_MED_KIT,           0,                                {HID_KEY_7, 0,0,0,0,0}},
  {CMD_WORD_PUBG_FIRST_AID_KIT,     0,                                {HID_KEY_8, 0,0,0,0,0}},
  {CMD_WORD_PUBG_BANDAGE,           0,                                {HID_KEY_9, 0,0,0,0,0}},
  {CMD_WORD_PUBG_HEAL,              0,                                {HID_KEY_MINUS, 0,0,0,0,0}},
  {CMD_WORD_PUBG_AD_SYRINGE,        0,                                {HID_KEY_KEYPAD_SUBTRACT, 0,0,0,0,0}},
  {CMD_WORD_PUBG_PAINKILL,          0,                                {HID_KEY_KEYPAD_ADD, 0,0,0,0,0}},
  {CMD_WORD_PUBG_ENERGY_DRINK,      0,                                {HID_KEY_KEYPAD_DECIMAL, 0,0,0,0,0}},
  {CMD_WORD_PUBG_TOGGLE_MAP,        0,                                {HID_KEY_M, 0,0,0,0,0}},
  {CMD_WORD_PUBG_EMOTE_SPRAY1,      KEYBOARD_MODIFIER_LEFTCTRL,       {HID_KEY_KEYPAD_1, 0,0,0,0,0}},
  {CMD_WORD_PUBG_EMOTE_SPRAY2,      KEYBOARD_MODIFIER_LEFTCTRL,       {HID_KEY_KEYPAD_2, 0,0,0,0,0}},
  {CMD_WORD_PUBG_EMOTE_SPRAY3,      KEYBOARD_MODIFIER_LEFTCTRL,       {HID_KEY_KEYPAD_3, 0,0,0,0,0}},
  {CMD_WORD_PUBG_EMOTE_SPRAY4,      KEYBOARD_MODIFIER_LEFTCTRL,       {HID_KEY_KEYPAD_4, 0,0,0,0,0}},
  {CMD_WORD_PUBG_EMOTE_SPRAY5,      KEYBOARD_MODIFIER_LEFTCTRL,       {HID_KEY_KEYPAD_5, 0,0,0,0,0}},
  {CMD_WORD_PUBG_EMOTE_SPRAY6,      KEYBOARD_MODIFIER_LEFTCTRL,       {HID_KEY_KEYPAD_6, 0,0,0,0,0}},
  {CMD_WORD_PUBG_EMOTE_SPRAY7,      KEYBOARD_MODIFIER_LEFTCTRL,       {HID_KEY_KEYPAD_7, 0,0,0,0,0}},
  {CMD_WORD_PUBG_EMOTE_SPRAY8,      KEYBOARD_MODIFIER_LEFTCTRL,       {HID_KEY_KEYPAD_8, 0,0,0,0,0}},
};
static const int pubg_cmd_count = sizeof(pubg_cmd_map) / sizeof(pubg_cmd_map[0]);

static const cmd_map_t overwatch_cmd_map[] = { 
  {CMD_WORD_OW_CAP_1,               KEYBOARD_MODIFIER_LEFTCTRL,       {HID_KEY_KEYPAD_2, 0,0,0,0,0}},
  {CMD_WORD_OW_CAP_2,               KEYBOARD_MODIFIER_LEFTCTRL,       {HID_KEY_KEYPAD_3, 0,0,0,0,0}},
  {CMD_WORD_OW_EMOTE_1,             0,                                {HID_KEY_ARROW_UP, 0,0,0,0,0}},
  {CMD_WORD_OW_EMOTE_2,             0,                                {HID_KEY_ARROW_DOWN, 0,0,0,0,0}},
  {CMD_WORD_OW_EMOTE_3,             0,                                {HID_KEY_ARROW_LEFT, 0,0,0,0,0}},
  {CMD_WORD_OW_EMOTE_4,             0,                                {HID_KEY_ARROW_RIGHT, 0,0,0,0,0}},
  {CMD_WORD_OW_SPEECH_1,            KEYBOARD_MODIFIER_LEFTCTRL,       {HID_KEY_ARROW_UP, 0,0,0,0,0}},
  {CMD_WORD_OW_SPEECH_2,            KEYBOARD_MODIFIER_LEFTCTRL,       {HID_KEY_ARROW_DOWN, 0,0,0,0,0}},
  {CMD_WORD_OW_SPEECH_3,            KEYBOARD_MODIFIER_LEFTCTRL,       {HID_KEY_ARROW_LEFT, 0,0,0,0,0}},
  {CMD_WORD_OW_SPEECH_4,            KEYBOARD_MODIFIER_LEFTCTRL,       {HID_KEY_ARROW_RIGHT, 0,0,0,0,0}},
  {CMD_WORD_OW_ULTIMATE_SKILL,      0,                                {HID_KEY_Z, 0,0,0,0,0}},
  {CMD_WORD_OW_HELLO,               KEYBOARD_MODIFIER_LEFTCTRL,       {HID_KEY_KEYPAD_4, 0,0,0,0,0}},
  {CMD_WORD_OW_NEED_HEAL,           0,                                {HID_KEY_X, 0,0,0,0,0}},
  {CMD_WORD_OW_COME_TOGETHER,       KEYBOARD_MODIFIER_LEFTCTRL,       {HID_KEY_KEYPAD_5, 0,0,0,0,0}},
  {CMD_WORD_OW_UNDERSTAND,          KEYBOARD_MODIFIER_LEFTCTRL,       {HID_KEY_KEYPAD_6, 0,0,0,0,0}},
  {CMD_WORD_OW_THANK,               KEYBOARD_MODIFIER_LEFTCTRL,       {HID_KEY_KEYPAD_7, 0,0,0,0,0}},
};
static const int ow_cmd_count = sizeof(overwatch_cmd_map) / sizeof(overwatch_cmd_map[0]);

static const cmd_map_t arean_breakout_cmd_map[] = {
  {CMD_WORD_AB_CROUCH,              0,       {HID_KEY_C, 0,0,0,0,0}},
  {CMD_WORD_AB_PRONE,               0,       {HID_KEY_Z, 0,0,}},
  {CMD_WORD_AB_SILENT_STEPS,        0,       {HID_KEY_CAPS_LOCK, 0,0,}},
  {CMD_WORD_AB_SUPER_POWER,         0,       {HID_KEY_GRAVE, 0,0,}},
  {CMD_WORD_AB_CHECK_MAGACINE,      KEYBOARD_MODIFIER_LEFTALT,       {HID_KEY_T, 0,0,}},
  {CMD_WORD_AB_SWITCH_FIRE_MODE,    0,       {HID_KEY_B, 0,0,}},
  {CMD_WORD_AB_CHECK_FIRE_MODE,     KEYBOARD_MODIFIER_LEFTALT,       {HID_KEY_B, 0,0,}},
  {CMD_WORD_AB_INSPECT_WEAPON,      0,       {HID_KEY_U, 0,0,}},
  {CMD_WORD_AB_TOGGLE_EQUIPMENT,    0,       {HID_KEY_T, 0,0,}},
  {CMD_WORD_AB_TOGGLE_DEVICE,       0,       {HID_KEY_N, 0,0,}},
  {CMD_WORD_AB_HEAL,                0,       {HID_KEY_V, 0,0,}},
  {CMD_WORD_AB_TOGGLE_MAP,          0,       {HID_KEY_M, 0,0,}},
  {CMD_WORD_AB_ADD_BULLET,          KEYBOARD_MODIFIER_LEFTALT,       {HID_KEY_V, 0,0,}},
  {CMD_WORD_AB_SHORTCUT5,           0,       {HID_KEY_KEYPAD_5, 0,0,}},
  {CMD_WORD_AB_SHORTCUT6,           0,       {HID_KEY_KEYPAD_6, 0,0,}},
  {CMD_WORD_AB_SHORTCUT7,           0,       {HID_KEY_KEYPAD_7, 0,0,}},
  {CMD_WORD_AB_SHORTCUT8,           0,       {HID_KEY_KEYPAD_8, 0,0,}},
};
static const int arean_breakout_cmd_count = sizeof(arean_breakout_cmd_map) / sizeof(arean_breakout_cmd_map[0]);

static const cmd_map_t lc_eda_cmd_map[] = { 
  {CMD_WORD_LC_UNIT,            0,       {HID_KEY_Q, 0,0,0,0,0}},
  {CMD_WORD_LC_LEFT_ALIGN,      KEYBOARD_MODIFIER_LEFTCTRL | KEYBOARD_MODIFIER_LEFTSHIFT, {HID_KEY_L, 0,0,0,0,0}},
  {CMD_WORD_LC_H_ALIGN,         KEYBOARD_MODIFIER_LEFTSHIFT | KEYBOARD_MODIFIER_LEFTALT,  {HID_KEY_E, 0,0,0,0,0}},
  {CMD_WORD_LC_RIGHT_ALIGN,     KEYBOARD_MODIFIER_LEFTCTRL | KEYBOARD_MODIFIER_LEFTSHIFT, {HID_KEY_R, 0,0,0,0,0}},
  {CMD_WORD_LC_TOP_ALIGN,       KEYBOARD_MODIFIER_LEFTCTRL | KEYBOARD_MODIFIER_LEFTSHIFT, {HID_KEY_O, 0,0,0,0,0}},
  {CMD_WORD_LC_CENTER_Y_ALIGN,  KEYBOARD_MODIFIER_LEFTSHIFT | KEYBOARD_MODIFIER_LEFTALT,  {HID_KEY_H, 0,0,0,0,0}},
  {CMD_WORD_LC_BOTTOM_ALIGN,    KEYBOARD_MODIFIER_LEFTCTRL | KEYBOARD_MODIFIER_LEFTSHIFT, {HID_KEY_B, 0,0,0,0,0}},
  {CMD_WORD_LC_H_SPACING,       KEYBOARD_MODIFIER_LEFTCTRL | KEYBOARD_MODIFIER_LEFTSHIFT, {HID_KEY_H, 0,0,0,0,0}},
  {CMD_WORD_LC_V_SPACING,       KEYBOARD_MODIFIER_LEFTCTRL | KEYBOARD_MODIFIER_LEFTSHIFT, {HID_KEY_E, 0,0,0,0,0}},
  {CMD_WORD_LC_TAG,             KEYBOARD_MODIFIER_LEFTALT,                                {HID_KEY_N, 0,0,0,0,0}},
  {CMD_WORD_LC_TEXT,            KEYBOARD_MODIFIER_LEFTALT,                                {HID_KEY_T, 0,0,0,0,0}},
  {CMD_WORD_LC_DIFF_LINE,       KEYBOARD_MODIFIER_LEFTALT,                                {HID_KEY_D, 0,0,0,0,0}},
  {CMD_WORD_LC_EQ_ADJ,          KEYBOARD_MODIFIER_LEFTSHIFT,                              {HID_KEY_A, 0,0,0,0,0}},
  {CMD_WORD_LC_VIA_HOLE,        KEYBOARD_MODIFIER_LEFTALT,                                {HID_KEY_V, 0,0,0,0,0}},
  {CMD_WORD_LC_TOP_LAYER,       KEYBOARD_MODIFIER_LEFTALT,                                {HID_KEY_T, 0,0,0,0,0}},
  {CMD_WORD_LC_BOTTOM_LAYER,    KEYBOARD_MODIFIER_LEFTALT,                                {HID_KEY_B, 0,0,0,0,0}},
  {CMD_WORD_LC_RE_PLATING,      KEYBOARD_MODIFIER_LEFTSHIFT,                              {HID_KEY_B, 0,0,0,0,0}},
  {CMD_WORD_LC_MEASURE,         KEYBOARD_MODIFIER_LEFTALT,                                {HID_KEY_M, 0,0,0,0,0}},
  {CMD_WORD_LC_HIDE_WIRE,       KEYBOARD_MODIFIER_LEFTCTRL,                               {HID_KEY_R, 0,0,0,0,0}},
  {CMD_WORD_LC_PRV_LAYER,       0,                                                        {HID_KEY_KEYPAD_ADD, 0,0,0,0,0}},
  {CMD_WORD_LC_NEXT_LAYER,      0,                                                        {HID_KEY_KEYPAD_SUBTRACT, 0,0,0,0,0}},
};
static const int lc_eda_cmd_count = sizeof(lc_eda_cmd_map) / sizeof(lc_eda_cmd_map[0]);

static const cmd_map_t ppt_cmd_map[] = {
  {CMD_WORD_PPT_PLAY,             KEYBOARD_MODIFIER_LEFTSHIFT,                            {HID_KEY_F5, 0,0,0,0,0}},
  {CMD_WORD_PPT_PLAY_FROM_START,  0,                                                      {HID_KEY_F5, 0,0,0,0,0}},
  {CMD_WORD_PPT_NEXT_SLIDE,       0,                                                      {HID_KEY_ARROW_DOWN, 0,0,0,0,0}},
  {CMD_WORD_PPT_PREV_SLIDE,       0,                                                      {HID_KEY_ARROW_UP, 0,0,0,0,0}},
  {CMD_WORD_PPT_CLEAR_PEN,        KEYBOARD_MODIFIER_LEFTCTRL,                             {HID_KEY_A, 0,0,0,0,0}},
  {CMD_WORD_PPT_PEN_BRUSH,        KEYBOARD_MODIFIER_LEFTCTRL,                             {HID_KEY_P, 0,0,0,0,0}},
  {CMD_WORD_PPT_HIGH_LIGHTER,     KEYBOARD_MODIFIER_LEFTCTRL,                             {HID_KEY_I, 0,0,0,0,0}},
  {CMD_WORD_PPT_ERASER,           KEYBOARD_MODIFIER_LEFTCTRL,                             {HID_KEY_E, 0,0,0,0,0}},
  {CMD_WORD_PPT_NEW_SLIDE,        KEYBOARD_MODIFIER_LEFTCTRL,                             {HID_KEY_M, 0,0,0,0,0}},
  {CMD_WORD_PPT_QUIT_PLAY,        0,                                                      {HID_KEY_ESCAPE, 0,0,0,0,0}},
};
static const int ppt_cmd_count = sizeof(ppt_cmd_map) / sizeof(ppt_cmd_map[0]);

static const cmd_map_t word_cmd_map[] = { 
  {CMD_WORD_WORD_OVER_STRIKING,     KEYBOARD_MODIFIER_LEFTCTRL,                             {HID_KEY_B, 0,0,0,0,0}},
  {CMD_WORD_WORD_ITALIC,            KEYBOARD_MODIFIER_LEFTCTRL,                             {HID_KEY_I, 0,0,0,0,0}},
  {CMD_WORD_WORD_UNDER_LINE,        KEYBOARD_MODIFIER_LEFTCTRL,                             {HID_KEY_U, 0,0,0,0,0}},
  {CMD_WORD_WORD_FONT_SIZE_UP,      KEYBOARD_MODIFIER_LEFTCTRL,                             {HID_KEY_BRACKET_RIGHT, 0,0,0,0,0}},
  {CMD_WORD_WORD_FONT_SIZE_DOWN,    KEYBOARD_MODIFIER_LEFTCTRL,                             {HID_KEY_BRACKET_LEFT, 0,0,0,0,0}},
  {CMD_WORD_WORD_ALIGN_LEFT,        KEYBOARD_MODIFIER_LEFTCTRL,                             {HID_KEY_L, 0,0,0,0,0}},
  {CMD_WORD_WORD_ALIGN_CENTER,      KEYBOARD_MODIFIER_LEFTCTRL,                             {HID_KEY_E, 0,0,0,0,0}},
  {CMD_WORD_WORD_ALIGN_RIGHT,       KEYBOARD_MODIFIER_LEFTCTRL,                             {HID_KEY_R, 0,0,0,0,0}},
  {CMD_WORD_WORD_ALIGN_JUSTIFY,     KEYBOARD_MODIFIER_LEFTCTRL,                             {HID_KEY_J, 0,0,0,0,0}},
  {CMD_WORD_WORD_SCREENSHOT,        KEYBOARD_MODIFIER_LEFTCTRL | KEYBOARD_MODIFIER_LEFTALT, {HID_KEY_X, 0,0,0,0,0}},
  {CMD_WORD_WORD_TRANSLATE,         0,                                                      {HID_KEY_F6, 0,0,0,0,0}},
};
static const int word_cmd_count = sizeof(word_cmd_map) / sizeof(word_cmd_map[0]);

static const cmd_map_t excel_cmd_map[] = {
  {CMD_WORD_EXCEL_FONT_SIZE_UP,     KEYBOARD_MODIFIER_LEFTCTRL | KEYBOARD_MODIFIER_LEFTSHIFT,     {HID_KEY_PERIOD, 0,0,0,0,0}},
  {CMD_WORD_EXCEL_FONT_SIZE_DOWN,   KEYBOARD_MODIFIER_LEFTCTRL | KEYBOARD_MODIFIER_LEFTSHIFT,     {HID_KEY_COMMA, 0,0,0,0,0}},
  {CMD_WORD_EXCEL_LINE_BREAK,       KEYBOARD_MODIFIER_LEFTALT,                                    {HID_KEY_ENTER, 0,0,0,0,0}},
  {CMD_WORD_EXCEL_INPUT_DATE,       KEYBOARD_MODIFIER_LEFTCTRL,                                   {HID_KEY_SEMICOLON, 0,0,0,0,0}},
  {CMD_WORD_EXCEL_INPUT_TIME,       KEYBOARD_MODIFIER_LEFTCTRL | KEYBOARD_MODIFIER_LEFTSHIFT,     {HID_KEY_SEMICOLON, 0,0,0,0,0}},
  {CMD_WORD_EXCEL_HYPER_LINK,       KEYBOARD_MODIFIER_LEFTCTRL,                                   {HID_KEY_K, 0,0,0,0,0}},
  {CMD_WORD_EXCEL_MOVE_UP,          KEYBOARD_MODIFIER_LEFTSHIFT,                                  {HID_KEY_KEYPAD_ENTER, 0,0,0,0,0}},
  {CMD_WORD_EXCEL_MOVE_DOWN,        0,                                                            {HID_KEY_KEYPAD_ENTER, 0,0,0,0,0}},
  {CMD_WORD_EXCEL_MOVE_LEFT,        KEYBOARD_MODIFIER_LEFTSHIFT,                                  {HID_KEY_TAB, 0,0,0,0,0}},
  {CMD_WORD_EXCEL_MOVE_RIGHT,       0,                                                            {HID_KEY_TAB, 0,0,0,0,0}},
  {CMD_WORD_EXCEL_MERGE_CELLS,      KEYBOARD_MODIFIER_LEFTCTRL,                                   {HID_KEY_M, 0,0,0,0,0}},
  {CMD_WORD_EXCEL_CONTEXT_MENU,     KEYBOARD_MODIFIER_LEFTSHIFT,                                  {HID_KEY_F10, 0,0,0,0,0}},
  {CMD_WORD_EXCEL_FILTER,           KEYBOARD_MODIFIER_LEFTCTRL | KEYBOARD_MODIFIER_LEFTSHIFT,     {HID_KEY_L, 0,0,0,0,0}},
  {CMD_WORD_EXCEL_FLASH_FILL,       KEYBOARD_MODIFIER_LEFTCTRL,                                   {HID_KEY_E, 0,0,0,0,0}},
};
static const int excel_cmd_count = sizeof(excel_cmd_map) / sizeof(excel_cmd_map[0]);

static const cmd_map_t vscode_cmd_map[] = {
  {CMD_WORD_VSCODE_CMD_PALETTE,       KEYBOARD_MODIFIER_LEFTCTRL | KEYBOARD_MODIFIER_LEFTSHIFT,   {HID_KEY_P, 0,0,0,0,0}},
  {CMD_WORD_VSCODE_OPEN_TERM,         KEYBOARD_MODIFIER_LEFTCTRL,                                 {HID_KEY_COMMA, 0,0,0}},
  {CMD_WORD_VSCODE_NEW_WINDOW,        KEYBOARD_MODIFIER_LEFTCTRL | KEYBOARD_MODIFIER_LEFTSHIFT,   {HID_KEY_N, 0,0,0,0,0}},
  {CMD_WORD_VSCODE_CLOSE_WINDOW,      KEYBOARD_MODIFIER_LEFTCTRL | KEYBOARD_MODIFIER_LEFTSHIFT,   {HID_KEY_W, 0,0,0,0,0}},
  {CMD_WORD_VSCODE_FORMAT_CODE,       KEYBOARD_MODIFIER_LEFTSHIFT | KEYBOARD_MODIFIER_LEFTALT,    {HID_KEY_F, 0,0,0,0,0}},
  {CMD_WORD_VSCODE_COMMENT_LINE,      KEYBOARD_MODIFIER_LEFTSHIFT | KEYBOARD_MODIFIER_LEFTALT,    {HID_KEY_A, 0,0,0,0,0}},
  {CMD_WORD_VSCODE_INDENT,            KEYBOARD_MODIFIER_LEFTCTRL,                                 {HID_KEY_BRACKET_RIGHT, 0,0,0,0,0}},
  {CMD_WORD_VSCODE_OUT_DENT,          KEYBOARD_MODIFIER_LEFTCTRL,                                 {HID_KEY_BRACKET_LEFT, 0,0,0,0,0}},
  {CMD_WORD_VSCODE_GO_HOME,           0,                                                          {HID_KEY_HOME, 0,0,0,0,0}},
  {CMD_WORD_VSCODE_GO_END,            0,                                                          {HID_KEY_END, 0,0,0,0,0}},
  {CMD_WORD_VSCODE_START_DEBUG,       0,                                                          {HID_KEY_F5, 0,0,0,0,0}},
  {CMD_WORD_VSCODE_STOP_DEBUG,        KEYBOARD_MODIFIER_LEFTSHIFT,                                {HID_KEY_F5, 0,0,0,0,0}},
  {CMD_WORD_VSCODE_PREV_POS,          KEYBOARD_MODIFIER_LEFTCTRL | KEYBOARD_MODIFIER_LEFTALT,     {HID_KEY_ARROW_LEFT, 0,0,0,0,0}},
  {CMD_WORD_VSCODE_NEXT_POS,          KEYBOARD_MODIFIER_LEFTCTRL | KEYBOARD_MODIFIER_LEFTALT,     {HID_KEY_ARROW_RIGHT, 0,0,0,0,0}},
  {CMD_WORD_VSCODE_GO_TO_DEF,         0,                                                          {HID_KEY_F12, 0,0,0,0,0}},
  {CMD_WORD_VSCODE_GO_TO_DECL,        KEYBOARD_MODIFIER_LEFTCTRL,                                 {HID_KEY_F12, 0,0,0,0,0}},
};
static const int vscode_cmd_count = sizeof(vscode_cmd_map) / sizeof(vscode_cmd_map[0]);

static const cmd_map_t ps_cmd_map[] = {
  {CMD_WORD_PS_MOVE_TOOL,           0,                                                        {HID_KEY_V, 0,0,0,0,0}},
  {CMD_WORD_PS_MARQUEE_TOOL,        0,                                                        {HID_KEY_M, 0,0,0,0,0}},
  {CMD_WORD_PS_LASSO_TOOL,          0,                                                        {HID_KEY_L, 0,0,0,0,0}},
  {CMD_WORD_PS_MAGIC_WAND,          0,                                                        {HID_KEY_W, 0,0,0,0,0}},
  {CMD_WORD_PS_CROP_TOOL,           0,                                                        {HID_KEY_C, 0,0,0,0,0}},
  {CMD_WORD_PS_EYE_DROPPER_TOOL,    0,                                                        {HID_KEY_I, 0,0,0,0,0}},
  {CMD_WORD_PS_BRUSH_TOOL,          0,                                                        {HID_KEY_B, 0,0,0,0,0}},
  {CMD_WORD_PS_ERASER_TOOL,         0,                                                        {HID_KEY_E, 0,0,0,0,0}},
  {CMD_WORD_PS_GRADIENT_TOOL,       0,                                                        {HID_KEY_G, 0,0,0,0,0}},
  {CMD_WORD_PS_TEXT_TOOL,           0,                                                        {HID_KEY_T, 0,0,0,0,0}},
  {CMD_WORD_PS_HAND_TOOL,           0,                                                        {HID_KEY_H, 0,0,0,0,0}},
  {CMD_WORD_PS_ZOOM_TOOL,           0,                                                        {HID_KEY_Z, 0,0,0,0,0}},
  {CMD_WORD_PS_DUP_LAYER,           KEYBOARD_MODIFIER_LEFTCTRL,                               {HID_KEY_J, 0,0,0,0,0}},
  {CMD_WORD_PS_NEW_LAYER,           KEYBOARD_MODIFIER_LEFTCTRL | KEYBOARD_MODIFIER_LEFTSHIFT, {HID_KEY_N, 0,0,0,0,0}},
  {CMD_WORD_PS_MERGE_LAYER,         KEYBOARD_MODIFIER_LEFTCTRL,                               {HID_KEY_E, 0,0,0,0,0}},
  {CMD_WORD_PS_DE_SELECT,           KEYBOARD_MODIFIER_LEFTCTRL,                               {HID_KEY_D, 0,0,0,0,0}},
  {CMD_WORD_PS_RE_SELECT,           KEYBOARD_MODIFIER_LEFTCTRL | KEYBOARD_MODIFIER_LEFTSHIFT, {HID_KEY_D, 0,0,0,0,0}},
  {CMD_WORD_PS_FREE_TRANSFORM,      KEYBOARD_MODIFIER_LEFTCTRL,                               {HID_KEY_T, 0,0,0,0,0}},
  {CMD_WORD_PS_LEVELS,              KEYBOARD_MODIFIER_LEFTCTRL,                               {HID_KEY_L, 0,0,0,0,0}},
  {CMD_WORD_PS_CURVES,              KEYBOARD_MODIFIER_LEFTCTRL,                               {HID_KEY_M, 0,0,0,0,0}},
  {CMD_WORD_PS_COLOR_CORRECT,       KEYBOARD_MODIFIER_LEFTCTRL | KEYBOARD_MODIFIER_LEFTALT | KEYBOARD_MODIFIER_LEFTSHIFT, {HID_KEY_B, 0,0,0,0,0}},
  {CMD_WORD_PS_BLACK_WHITE,         KEYBOARD_MODIFIER_LEFTCTRL | KEYBOARD_MODIFIER_LEFTSHIFT, {HID_KEY_B, 0,0,0,0,0}},
  {CMD_WORD_PS_REPEAT_FILTER,       KEYBOARD_MODIFIER_LEFTCTRL,                               {HID_KEY_F, 0,0,0,0,0}},
  {CMD_WORD_PS_TOGGLE_GRID,         KEYBOARD_MODIFIER_LEFTCTRL,                               {HID_KEY_SEMICOLON, 0,0,0,0,0}},
  {CMD_WORD_PS_TOGGLE_GUIDE,        KEYBOARD_MODIFIER_LEFTCTRL | KEYBOARD_MODIFIER_LEFTSHIFT, {HID_KEY_SEMICOLON, 0,0,0,0,0}},
  {CMD_WORD_PS_TOGGLE_PANEL,        0,                                                        {HID_KEY_TAB, 0,0,0,0,0}},
};
static const int ps_cmd_count = sizeof(ps_cmd_map) / sizeof(ps_cmd_map[0]);

static const cmd_map_t sw_cmd_map[] = {
  {CMD_WORD_SW_FACE_FRONT,          KEYBOARD_MODIFIER_LEFTCTRL,                               {HID_KEY_8, 0,0,0,0,0}},
  {CMD_WORD_SW_ZOOM_FIT,            0,                                                        {HID_KEY_F, 0,0,0,0,0}},
  {CMD_WORD_SW_TOOL_BAR,            0,                                                        {HID_KEY_S, 0,0,0,0,0}},
  {CMD_WORD_SW_DRAW_LINE,           0,                                                        {HID_KEY_L, 0,0,0,0,0}},
  {CMD_WORD_SW_DRAW_RECT,           0,                                                        {HID_KEY_R, 0,0,0,0,0}},
  {CMD_WORD_SW_DRAW_CIRCLE,         0,                                                        {HID_KEY_C, 0,0,0,0,0}},
  {CMD_WORD_SW_DRAW_TRIANGLE,       0,                                                        {HID_KEY_T, 0,0,0,0,0}},
  {CMD_WORD_SW_HIDE_PART,           0,                                                        {HID_KEY_TAB, 0,0,0,0,0}},
  {CMD_WORD_SW_SHOW_PART,           KEYBOARD_MODIFIER_LEFTSHIFT,                              {HID_KEY_TAB, 0,0,0,0,0}},
};
static const int sw_cmd_count = sizeof(sw_cmd_map) / sizeof(sw_cmd_map[0]);

static const cmd_map_t edge_cmd_map[] = {
  {CMD_WORD_EDGE_HISTORY,           KEYBOARD_MODIFIER_LEFTCTRL,                               {HID_KEY_H, 0,0,0,0,0}},
  {CMD_WORD_EDGE_OPEN_DOWNLOAD,     KEYBOARD_MODIFIER_LEFTCTRL,                               {HID_KEY_J, 0,0,0,0,0}},
  {CMD_WORD_EDGE_NEXT_TAB,          KEYBOARD_MODIFIER_LEFTCTRL,                               {HID_KEY_TAB, 0,0,0,0,0}},
  {CMD_WORD_EDGE_PREV_TAB,          KEYBOARD_MODIFIER_LEFTCTRL | KEYBOARD_MODIFIER_LEFTSHIFT, {HID_KEY_TAB, 0,0,0,0,0}},
  {CMD_WORD_EDGE_BACK,              KEYBOARD_MODIFIER_LEFTALT,                                {HID_KEY_ARROW_LEFT, 0,0,0,0,0}},
  {CMD_WORD_EDGE_FORWARD,           KEYBOARD_MODIFIER_LEFTALT,                                {HID_KEY_ARROW_RIGHT, 0,0,0,0,0}},
  {CMD_WORD_EDGE_FULL_SCREEN,       0,                                                        {HID_KEY_F11, 0,0,0,0,0}},
  {CMD_WORD_EDGE_SCROLL_UP,         0,                                                        {HID_KEY_KEYPAD_BACKSPACE, 0,0,0,0,0}},
  {CMD_WORD_EDGE_SCROLL_DOWN,       KEYBOARD_MODIFIER_LEFTSHIFT,                              {HID_KEY_KEYPAD_BACKSPACE, 0,0,0,0,0}},
};
static const int edge_cmd_count = sizeof(edge_cmd_map) / sizeof(edge_cmd_map[0]);

static const cmd_map_t keyboard_mouse_cmd_map[] = {
  {CMD_WORD_KB_A,            0,                          {HID_KEY_A, 0,0,0,0,0}},
  {CMD_WORD_KB_B,            0,                          {HID_KEY_B, 0,0,0,0,0}},
  {CMD_WORD_KB_C,            0,                          {HID_KEY_C, 0,0,0,0,0}},
  {CMD_WORD_KB_D,            0,                          {HID_KEY_D, 0,0,0,0,0}},
  {CMD_WORD_KB_E,            0,                          {HID_KEY_E, 0,0,0,0,0}},
  {CMD_WORD_KB_F,            0,                          {HID_KEY_F, 0,0,0,0,0}},
  {CMD_WORD_KB_G,            0,                          {HID_KEY_G, 0,0,0,0,0}},
  {CMD_WORD_KB_H,            0,                          {HID_KEY_H, 0,0,0,0,0}},
  {CMD_WORD_KB_I,            0,                          {HID_KEY_I, 0,0,0,0,0}},
  {CMD_WORD_KB_J,            0,                          {HID_KEY_J, 0,0,0,0,0}},
  {CMD_WORD_KB_K,            0,                          {HID_KEY_K, 0,0,0,0,0}},
  {CMD_WORD_KB_L,            0,                          {HID_KEY_L, 0,0,0,0,0}},
  {CMD_WORD_KB_M,            0,                          {HID_KEY_M, 0,0,0,0,0}},
  {CMD_WORD_KB_N,            0,                          {HID_KEY_N, 0,0,0,0,0}},
  {CMD_WORD_KB_O,            0,                          {HID_KEY_O, 0,0,0,0,0}},
  {CMD_WORD_KB_P,            0,                          {HID_KEY_P, 0,0,0,0,0}},
  {CMD_WORD_KB_Q,            0,                          {HID_KEY_Q, 0,0,0,0,0}},
  {CMD_WORD_KB_R,            0,                          {HID_KEY_R, 0,0,0,0,0}},
  {CMD_WORD_KB_S,            0,                          {HID_KEY_S, 0,0,0,0,0}},
  {CMD_WORD_KB_T,            0,                          {HID_KEY_T, 0,0,0,0,0}},
  {CMD_WORD_KB_U,            0,                          {HID_KEY_U, 0,0,0,0,0}},
  {CMD_WORD_KB_V,            0,                          {HID_KEY_V, 0,0,0,0,0}},
  {CMD_WORD_KB_W,            0,                          {HID_KEY_W, 0,0,0,0,0}},
  {CMD_WORD_KB_X,            0,                          {HID_KEY_X, 0,0,0,0,0}},
  {CMD_WORD_KB_Y,            0,                          {HID_KEY_Y, 0,0,0,0,0}},
  {CMD_WORD_KB_Z,            0,                          {HID_KEY_Z, 0,0,0,0,0}},
  {CMD_WORD_KB_0,            0,                          {HID_KEY_0, 0,0,0,0,0}},
  {CMD_WORD_KB_1,            0,                          {HID_KEY_1, 0,0,0,0,0}},
  {CMD_WORD_KB_2,            0,                          {HID_KEY_2, 0,0,0,0,0}},
  {CMD_WORD_KB_3,            0,                          {HID_KEY_3, 0,0,0,0,0}},
  {CMD_WORD_KB_4,            0,                          {HID_KEY_4, 0,0,0,0,0}},
  {CMD_WORD_KB_5,            0,                          {HID_KEY_5, 0,0,0,0,0}},
  {CMD_WORD_KB_6,            0,                          {HID_KEY_6, 0,0,0,0,0}},
  {CMD_WORD_KB_7,            0,                          {HID_KEY_7, 0,0,0,0,0}},
  {CMD_WORD_KB_8,            0,                          {HID_KEY_8, 0,0,0,0,0}},
  {CMD_WORD_KB_9,            0,                          {HID_KEY_9, 0,0,0,0,0}},
  {CMD_WORD_KB_SHIFT,        KEYBOARD_MODIFIER_LEFTSHIFT,{0,0,0,0,0,0}},
  {CMD_WORD_KB_CTRL,         KEYBOARD_MODIFIER_LEFTCTRL, {0,0,0,0,0,0}},
  {CMD_WORD_KB_ALT,          KEYBOARD_MODIFIER_LEFTALT,  {0,0,0,0,0,0}},
  {CMD_WORD_KB_WIN,          KEYBOARD_MODIFIER_LEFTGUI,  {0,0,0,0,0,0}},
  {CMD_WORD_KB_MENU,         0,                          {HID_KEY_MENU, 0,0,0,0,0}},
  {CMD_WOPD_KB_ENTER,        0,                          {HID_KEY_ENTER, 0,0,0,0,0}},
  {CMD_WORD_KB_SPACE,        0,                          {HID_KEY_SPACE, 0,0,0,0,0}},
  {CMD_WORD_KB_TAB,          0,                          {HID_KEY_TAB, 0,0,0,0,0}},
  {CMD_WORD_KB_BACKSPACE,    0,                          {HID_KEY_BACKSPACE, 0,0,0,0,0}},
  {CMD_WORD_KB_DELETE,       0,                          {HID_KEY_DELETE, 0,0,0,0,0}},
  {CMD_WORD_KB_INSERT,       0,                          {HID_KEY_INSERT, 0,0,0,0,0}},
  {CMD_WORD_KB_HOME,         0,                          {HID_KEY_HOME, 0,0,0,0,0}},
  {CMD_WORD_KB_END,          0,                          {HID_KEY_END, 0,0,0,0,0}},
  {CMD_WORD_KB_PAGE_UP,      0,                          {HID_KEY_PAGE_UP, 0,0,0,0,0}},
  {CMD_WORD_KB_PAGE_DOWN,    0,                          {HID_KEY_PAGE_DOWN, 0,0,0,0,0}},
  {CMD_WORD_KB_CAPS_LOCK,    0,                          {HID_KEY_CAPS_LOCK, 0,0,0,0,0}},
  {CMD_WORD_KB_ESC,          0,                          {HID_KEY_ESCAPE, 0,0,0,0,0}},
  {CMD_WORD_KB_SCREEN_SHOT,  0,                          {HID_KEY_PRINT_SCREEN, 0,0,0,0,0}},
  {CMD_WORD_KB_F1,           0,                          {HID_KEY_F1, 0,0,0,0,0}},
  {CMD_WORD_KB_F2,           0,                          {HID_KEY_F2, 0,0,0,0,0}},
  {CMD_WORD_KB_F3,           0,                          {HID_KEY_F3, 0,0,0,0,0}},
  {CMD_WORD_KB_F4,           0,                          {HID_KEY_F4, 0,0,0,0,0}},
  {CMD_WORD_KB_F5,           0,                          {HID_KEY_F5, 0,0,0,0,0}},
  {CMD_WORD_KB_F6,           0,                          {HID_KEY_F6, 0,0,0,0,0}},
  {CMD_WORD_KB_F7,           0,                          {HID_KEY_F7, 0,0,0,0,0}},
  {CMD_WORD_KB_F8,           0,                          {HID_KEY_F8, 0,0,0,0,0}},
  {CMD_WORD_KB_F9,           0,                          {HID_KEY_F9, 0,0,0,0,0}},
  {CMD_WORD_KB_F10,          0,                          {HID_KEY_F10, 0,0,0,0,0}},
  {CMD_WORD_KB_F11,          0,                          {HID_KEY_F11, 0,0,0,0,0}},
  {CMD_WORD_KB_F12,          0,                          {HID_KEY_F12, 0,0,0,0,0}},
  {CMD_WORD_KB_ARROW_UP,     0,                          {HID_KEY_ARROW_UP, 0,0,0,0,0}},
  {CMD_WORD_KB_ARROW_DOWN,   0,                          {HID_KEY_ARROW_DOWN, 0,0,0,0,0}},
};
static const int kb_mouse_cmd_count = sizeof(keyboard_mouse_cmd_map) / sizeof(keyboard_mouse_cmd_map[0]);

static const cmd_map_t macro_cmd_map[] = { 
  {CMD_WORD_SW_FACE_FRONT,},
  {CMD_WORD_SW_ZOOM_FIT,},
  {CMD_WORD_SW_TOOL_BAR,},
  {CMD_WORD_SW_DRAW_LINE,},
  {CMD_WORD_SW_DRAW_RECT,},
  {CMD_WORD_SW_DRAW_CIRCLE,},
  {CMD_WORD_SW_DRAW_TRIANGLE,},
  {CMD_WORD_SW_HIDE_PART,},
  {CMD_WORD_SW_SHOW_PART,},
};

static void kb_input_ascii(char c);
static void kb_input_string(const char *str);
static void keep_alive_timer_callback(TimerHandle_t xTimer);
static void auto_click_timer_callback(TimerHandle_t xTimer);
static void mouse_move_timer_callback(TimerHandle_t xTimer);
static void macro_task(void *pvParameters);

void init_device() {
  scu_set_device_gate((unsigned int)PA,ENABLE);
  dpmu_set_io_reuse(PA6,FIRST_FUNCTION);               //设置引脚功能复用为GPIO
  dpmu_set_io_direction(PA6,DPMU_IO_DIRECTION_OUTPUT); //设置引脚功能为输出模式
  // dpmu_set_io_open_drain(PA6,ENABLE);
  dpmu_set_io_pull(PA6,DPMU_IO_PULL_UP);          //设置关闭上下拉

  gpio_set_output_mode(PA6,pin_6);                      //GPIO的pin脚配置成输出模式
  gpio_set_output_level_single(PA6,pin_6,1);            //输出低电平

  keep_alive_timer = xTimerCreate("keep_alive_timer", pdMS_TO_TICKS(50), pdTRUE,
                                NULL, keep_alive_timer_callback);
  auto_click_timer = xTimerCreate("auto_click_timer", pdMS_TO_TICKS(100), pdTRUE,
                                NULL, auto_click_timer_callback);
  mouse_move_timer = xTimerCreate("mouse_move_timer", pdMS_TO_TICKS(MOUSE_MOVE_INTERVAL_MS), pdTRUE,
                                NULL, mouse_move_timer_callback);
}

static void kb_input_ascii(char c) {
  uint8_t keycode[6] = {0};
  uint8_t modifier = 0;

  if ( conv_table[(uint8_t)c][0] ) modifier = KEYBOARD_MODIFIER_LEFTSHIFT;

  keycode[0] = conv_table[(uint8_t)c][1];

  ch9329_send_kb_data(modifier, keycode);

  // vTaskDelay(pdMS_TO_TICKS(DEVICE_CLICK_INTERVAL_MS));

  keycode[0] = 0;
  ch9329_send_kb_data(0, keycode);
}

static void kb_input_string(const char *str) {
  while (*str) {
    kb_input_ascii(*str);
    str++;
  }
}

static void kb_input_combination_key(uint8_t modifier, uint8_t keycode0, uint8_t keycode1, uint8_t keycode2, uint8_t keycode3, uint8_t keycode4, uint8_t keycode5) {
  uint8_t keycode[6] = {keycode0, keycode1, keycode2, keycode3, keycode4, keycode5};

  ch9329_send_kb_data(modifier, keycode);

  vTaskDelay(pdMS_TO_TICKS(DEVICE_CLICK_INTERVAL_MS));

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
  // vTaskDelay(pdMS_TO_TICKS(DEVICE_CLICK_INTERVAL_MS));
  ch9329_send_kb_media_acpi_data(MEDIA_KEY_CODE_ACPI_RELEASE);
}

static void kb_click_media_key(uint32_t key_code) {
  ch9329_send_kb_media_data(key_code);
  vTaskDelay(pdMS_TO_TICKS(DEVICE_CLICK_INTERVAL_MS));
  ch9329_send_kb_media_data(MEDIA_KEY_CODE_RELEASE);
}

static void mouse_click(uint8_t button) {
  ch9329_send_mouse_rel_data(button, 0, 0, 0);
  // vTaskDelay(pdMS_TO_TICKS(DEVICE_CLICK_INTERVAL_MS));
  ch9329_send_mouse_rel_data(0, 0, 0, 0);
}



static void mouse_move(int8_t x_offset, int8_t y_offset) {
  ch9329_send_mouse_rel_data(0, x_offset, y_offset, 0);
}

void exec_start_keep_awake() {
  xTimerStart(keep_alive_timer, 0);
}

void kb_release_all_keys() {
  uint8_t keycode[6] = {0, 0, 0, 0, 0, 0};
  ch9329_send_kb_data(0, keycode);
  ch9329_send_kb_media_acpi_data(0);
  ch9329_send_kb_media_data(0);
  ch9329_send_mouse_rel_data(0, 0, 0, 0);
}

void exec_stop_keep_awake() {
  xTimerStop(keep_alive_timer, 0);
}

void exec_start_auto_click(uint8_t index) {
  dm_read_auto_click_data(index, &auto_click.type, &auto_click.count, &auto_click.keycode, &auto_click.interval_10ms, &auto_click.coor_x, &auto_click.coor_y, &auto_click.scroll);
  mprintf("auto click: type:%d, count:%d, keycode:%d, interval:%d, x:%d, y:%d, scroll:%d", auto_click.type, auto_click.count, auto_click.keycode, auto_click.interval_10ms, auto_click.coor_x, auto_click.coor_y, auto_click.scroll);
  auto_click_counter = 0;
  xTimerChangePeriod(auto_click_timer, pdMS_TO_TICKS(auto_click.interval_10ms * 10), 0);
  xTimerStart(auto_click_timer, 0);
}

void exec_stop_auto_click() {
  xTimerStop(auto_click_timer, 0);
}

void exec_start_mouse_move(mouse_move_dir_e dir) { 
  s_mouse_move_dir = dir;
  xTimerStart(mouse_move_timer, 0);
}

void exec_stop_mouse_move() {
  if (s_mouse_move_dir == kMouseMoveDirDown) {
    mouse_move(0, -(MOUSE_MOVE_STEP * 10));
  } else if (s_mouse_move_dir == kMouseMoveDirLeft) {
    mouse_move(MOUSE_MOVE_STEP * 10, 0);
  } else if (s_mouse_move_dir == kMouseMoveDirRight) {
    mouse_move(-(MOUSE_MOVE_STEP * 10), 0);
  } else {
    mouse_move(0, MOUSE_MOVE_STEP * 10);
  }
  xTimerStop(mouse_move_timer, 0);
}


bool exec_global_cmd(uint16_t id) {
  // 1) 尝试查找固定组合键
    for (int i = 0; i < global_combo_count; i++) {
        if (global_combo_map[i].cmd_id == id) {
            kb_input_combination_key(global_combo_map[i].modifier,
                                     global_combo_map[i].keycode[0],
                                     global_combo_map[i].keycode[1],
                                     global_combo_map[i].keycode[2],
                                     global_combo_map[i].keycode[3],
                                     global_combo_map[i].keycode[4],
                                     global_combo_map[i].keycode[5]);
            return true;
        }
    }

    // 2) 处理动态组合键（从 NVM 读取）
    if (id >= CMD_WORD_GB_COMBO_1 && id <= CMD_WORD_GB_COMBO_10) {
        uint8_t index = id - CMD_WORD_GB_COMBO_1;
        uint8_t modifier;
        uint8_t keycode[6] = {0};
        dm_read_combo_data(index, &modifier, keycode);
        kb_input_combination_key(modifier, keycode[0], keycode[1], keycode[2],
                                 keycode[3], keycode[4], keycode[5]);
        return true;
    }

    // 3) 非组合键命令（鼠标、媒体、方向控制等）
    switch (id) {
        case CMD_WORD_GB_LEFT_CLICK:  mouse_click(MOUSE_BUTTON_LEFT);  return true;
        case CMD_WORD_GB_RIGHT_CLICK: mouse_click(MOUSE_BUTTON_RIGHT); return true;
        case CMD_WORD_GB_MUTE:        kb_click_media_key(MEDIA_KEY_CODE_MUTE); return true;
        case CMD_WORD_GB_PLAY_PAUSE:  kb_click_media_key(MEDIA_KEY_CODE_PLAY_PAUSE); return true;
        case CMD_WORD_GB_VOLUME_UP:   kb_click_media_key(MEDIA_KEY_CODE_VOLUME_UP); return true;
        case CMD_WORD_GB_VOLUME_DOWN: kb_click_media_key(MEDIA_KEY_CODE_VOLUME_DOWN); return true;
        case CMD_WORD_GB_MAIL:        kb_click_media_key(MEDIA_KEY_CODE_EMAIL); return true;
        case CMD_WORD_GB_CALCULATOR:  kb_click_media_key(MEDIA_KEY_CODE_CALCULATOR); return true;
        case CMD_WORD_GB_PC:          kb_click_media_key(MEDIA_KEY_CODE_COMPUTER); return true;
        case CMD_WORD_GB_BROWSER:     kb_click_media_key(MEDIA_KEY_CODE_EXPLORER); return true;
        case CMD_WORD_GB_NEXT_TRACK:  kb_click_media_key(MEDIA_KEY_CODE_NEXT_TRACK); return true;
        case CMD_WORD_GB_PREV_TRACK:  kb_click_media_key(MEDIA_KEY_CODE_PREV_TRACK); return true;
        case CMD_WORD_GB_MOUSE_UP:    exec_start_mouse_move(kMouseMoveDirUp); return true;
        case CMD_WORD_GB_MOUSE_DOWN:  exec_start_mouse_move(kMouseMoveDirDown); return true;
        case CMD_WORD_GB_MOUSE_LEFT:  exec_start_mouse_move(kMouseMoveDirLeft); return true;
        case CMD_WORD_GB_MOUSE_RIGHT: exec_start_mouse_move(kMouseMoveDirRight); return true;
        case CMD_WORD_GB_MOUSE_STOP:  exec_stop_mouse_move(); return true;
        case CMD_WORD_GB_UNLOCK_COMPUTER: exec_input_pc_password(); return true;
        default: return false;
    }
}

bool exec_macro_cmd(uint16_t id) {
  uint8_t index = id - CMD_WORD_MACRO_1;
  dm_read_macro_data(index, &s_macro_step_count, s_macro_data);
  mprintf("macro step count: %d\n", s_macro_step_count);
  if (macro_task_handler != NULL) {
    kb_release_all_keys();
    vTaskDelete(macro_task_handler);
  }
  xTaskCreate(macro_task, "macro_data_task", 1024, NULL, 5, &macro_task_handler);

  return false;
}

bool exec_delta_force_cmd(uint16_t id) {
  for (int i = 0; i < delta_force_cmd_count; i++) {
    if (delta_force_cmd_map[i].cmd_id == id) {
        kb_input_combination_key(delta_force_cmd_map[i].modifier,
                                  delta_force_cmd_map[i].keycode[0],
                                  delta_force_cmd_map[i].keycode[1],
                                  delta_force_cmd_map[i].keycode[2],
                                  delta_force_cmd_map[i].keycode[3],
                                  delta_force_cmd_map[i].keycode[4],
                                  delta_force_cmd_map[i].keycode[5]);
        return true;
    }
  }
  return false;
}

bool exec_pubg_cmd(uint16_t id) {
  for (int i = 0; i < pubg_cmd_count; i++) {
    if (pubg_cmd_map[i].cmd_id == id) {
        kb_input_combination_key(pubg_cmd_map[i].modifier,
                                  pubg_cmd_map[i].keycode[0],
                                  pubg_cmd_map[i].keycode[1],
                                  pubg_cmd_map[i].keycode[2],
                                  pubg_cmd_map[i].keycode[3],
                                  pubg_cmd_map[i].keycode[4],
                                  pubg_cmd_map[i].keycode[5]);
        return true;
    }
  }

  switch (id) {
    case CMD_WORD_PUBG_SIGHT_CHANGE:
    {
      uint8_t modifier = KEYBOARD_MODIFIER_LEFTALT;
      uint8_t keycode[6] = {0, 0, 0, 0, 0, 0};
      ch9329_send_kb_data(modifier, keycode);
      ch9329_send_mouse_rel_data(1, 0, 0, 0);
      ch9329_send_kb_data(0, keycode);
      ch9329_send_mouse_rel_data(0, 0, 0, 0);
      return true;
    }
    default : return false;
  }
  return false;
}

bool exec_overwatch_cmd(uint16_t id) {
  for (int i = 0; i < ow_cmd_count; i++) {
    if (overwatch_cmd_map[i].cmd_id == id) {
        kb_input_combination_key(overwatch_cmd_map[i].modifier,
                                  overwatch_cmd_map[i].keycode[0],
                                  overwatch_cmd_map[i].keycode[1],
                                  overwatch_cmd_map[i].keycode[2],
                                  overwatch_cmd_map[i].keycode[3],
                                  overwatch_cmd_map[i].keycode[4],
                                  overwatch_cmd_map[i].keycode[5]);
        return true;
    }
  }
  return false;
}

bool exec_arena_breakout_cmd(uint16_t id) {
  for (int i = 0; i < arean_breakout_cmd_count; i++) {
    if (arean_breakout_cmd_map[i].cmd_id == id) {
        kb_input_combination_key(arean_breakout_cmd_map[i].modifier,
                                  arean_breakout_cmd_map[i].keycode[0],
                                  arean_breakout_cmd_map[i].keycode[1],
                                  arean_breakout_cmd_map[i].keycode[2],
                                  arean_breakout_cmd_map[i].keycode[3],
                                  arean_breakout_cmd_map[i].keycode[4],
                                  arean_breakout_cmd_map[i].keycode[5]);
        return true;
    }
  }

  switch (id) {
    case CMD_WORD_AB_TOGGLE_ZOOM:
    {
      uint8_t modifier = KEYBOARD_MODIFIER_LEFTALT;
      uint8_t keycode[6] = {0, 0, 0, 0, 0, 0};
      ch9329_send_kb_data(modifier, keycode);
      ch9329_send_mouse_rel_data(2, 0, 0, 0);
      ch9329_send_kb_data(0, keycode);
      ch9329_send_mouse_rel_data(0, 0, 0, 0);
      return true;
    }
    default : return false;
  }

  return false;
}

bool exec_lc_eda_cmd(uint16_t id) {
  for (int i = 0; i < lc_eda_cmd_count; i++) {
    if (lc_eda_cmd_map[i].cmd_id == id) {
        kb_input_combination_key(lc_eda_cmd_map[i].modifier,
                                  lc_eda_cmd_map[i].keycode[0],
                                  lc_eda_cmd_map[i].keycode[1],
                                  lc_eda_cmd_map[i].keycode[2],
                                  lc_eda_cmd_map[i].keycode[3],
                                  lc_eda_cmd_map[i].keycode[4],
                                  lc_eda_cmd_map[i].keycode[5]);
        return true;
    }
  }
  return false;
}

bool exec_ppt_cmd(uint16_t id) {
  for (int i = 0; i < ppt_cmd_count; i++) {
    if (ppt_cmd_map[i].cmd_id == id) {
        kb_input_combination_key(ppt_cmd_map[i].modifier,
                                  ppt_cmd_map[i].keycode[0],
                                  ppt_cmd_map[i].keycode[1],
                                  ppt_cmd_map[i].keycode[2],
                                  ppt_cmd_map[i].keycode[3],
                                  ppt_cmd_map[i].keycode[4],
                                  ppt_cmd_map[i].keycode[5]);
        return true;
    }
  }
  return false;
}

bool exec_word_cmd(uint16_t id) {
  for (int i = 0; i < word_cmd_count; i++) {
    if (word_cmd_map[i].cmd_id == id) {
        kb_input_combination_key(word_cmd_map[i].modifier,
                                  word_cmd_map[i].keycode[0],
                                  word_cmd_map[i].keycode[1],
                                  word_cmd_map[i].keycode[2],
                                  word_cmd_map[i].keycode[3],
                                  word_cmd_map[i].keycode[4],
                                  word_cmd_map[i].keycode[5]);
        return true;
    }
  }
  return false;
}

bool exec_excel_cmd(uint16_t id) {
  for (int i = 0; i < excel_cmd_count; i++) {
    if (excel_cmd_map[i].cmd_id == id) {
        kb_input_combination_key(excel_cmd_map[i].modifier,
                                  excel_cmd_map[i].keycode[0],
                                  excel_cmd_map[i].keycode[1],
                                  excel_cmd_map[i].keycode[2],
                                  excel_cmd_map[i].keycode[3],
                                  excel_cmd_map[i].keycode[4],
                                  excel_cmd_map[i].keycode[5]);
        return true;
    }
  }
  return false;
}

bool exec_vscode_cmd(uint16_t id) {
  for (int i = 0; i < vscode_cmd_count; i++) {
    if (vscode_cmd_map[i].cmd_id == id) {
        kb_input_combination_key(vscode_cmd_map[i].modifier,
                                  vscode_cmd_map[i].keycode[0],
                                  vscode_cmd_map[i].keycode[1],
                                  vscode_cmd_map[i].keycode[2],
                                  vscode_cmd_map[i].keycode[3],
                                  vscode_cmd_map[i].keycode[4],
                                  vscode_cmd_map[i].keycode[5]);
        return true;
    }
  }
  return false;
}

bool exec_ps_cmd(uint16_t id) {
  for (int i = 0; i < ps_cmd_count; i++) {
    if (ps_cmd_map[i].cmd_id == id) {
        kb_input_combination_key(ps_cmd_map[i].modifier,
                                  ps_cmd_map[i].keycode[0],
                                  ps_cmd_map[i].keycode[1],
                                  ps_cmd_map[i].keycode[2],
                                  ps_cmd_map[i].keycode[3],
                                  ps_cmd_map[i].keycode[4],
                                  ps_cmd_map[i].keycode[5]);
        return true;
    }
  }
  return false;
}

bool exec_sw_cmd(uint16_t id) { 
  for (int i = 0; i < sw_cmd_count; i++) {
    if (sw_cmd_map[i].cmd_id == id) {
        kb_input_combination_key(sw_cmd_map[i].modifier,
                                  sw_cmd_map[i].keycode[0],
                                  sw_cmd_map[i].keycode[1],
                                  sw_cmd_map[i].keycode[2],
                                  sw_cmd_map[i].keycode[3],
                                  sw_cmd_map[i].keycode[4],
                                  sw_cmd_map[i].keycode[5]);
        return true;
    }
  }
  return false;
}

bool exec_edge_cmd(uint16_t id) { 
  for (int i = 0; i < edge_cmd_count; i++) {
    if (edge_cmd_map[i].cmd_id == id) {
        kb_input_combination_key(edge_cmd_map[i].modifier,
                                  edge_cmd_map[i].keycode[0],
                                  edge_cmd_map[i].keycode[1],
                                  edge_cmd_map[i].keycode[2],
                                  edge_cmd_map[i].keycode[3],
                                  edge_cmd_map[i].keycode[4],
                                  edge_cmd_map[i].keycode[5]);
        return true;
    }
  }
  return false;
}

bool exec_kb_ms_cmd(uint16_t id) {
  for (int i = 0; i < kb_mouse_cmd_count; i++) {
    if (keyboard_mouse_cmd_map[i].cmd_id == id) {
        kb_input_combination_key(keyboard_mouse_cmd_map[i].modifier,
                                  keyboard_mouse_cmd_map[i].keycode[0],
                                  keyboard_mouse_cmd_map[i].keycode[1],
                                  keyboard_mouse_cmd_map[i].keycode[2],
                                  keyboard_mouse_cmd_map[i].keycode[3],
                                  keyboard_mouse_cmd_map[i].keycode[4],
                                  keyboard_mouse_cmd_map[i].keycode[5]);
        return true;
    }
  }
  return false;
}

bool exec_auto_click_cmd(uint16_t id) {
  uint8_t index = 0;

  switch (id) {
    case CMD_WORD_AUTO_CLICK_1:
    {
      index = 0;
      break;
    }
    case CMD_WORD_AUTO_CLICK_2:
    {
      index = 1;
      break;
    }
    case CMD_WORD_AUTO_CLICK_3:
    {
      index = 2;
      break;
    }
    case CMD_WORD_AUTO_CLICK_4:
    {
      index = 3;
      break;
    }
    case CMD_WORD_AUTO_CLICK_5:
    {
      index = 4;
      break;
    }
    case CMD_WORD_AUTO_CLICK_6:
    {
      index = 5;
      break;
    }
    case CMD_WORD_AUTO_CLICK_7:
    {
      index = 6;
      break;
    }
    case CMD_WORD_AUTO_CLICK_8:
    {
      index = 7;
      break;
    }
    case CMD_WORD_AUTO_CLICK_9:
    {
      index = 8;
      break;
    }
    case CMD_WORD_AUTO_CLICK_10:
    {
      index = 9;
      break;
    }
    default : return false;
  }
  exec_start_auto_click(index);
  return true;
}

void exec_input_pc_password() {
  uint8_t length = 0;
  uint8_t password[NV_PC_PASSWORD_DATA_SIZE] = {0};
  dm_read_pc_password(password, &length);
  if (length == 0) {
    return;
  }
  // 先按下ESC，防止未显示输入框
  kb_input_combination_key(0, HID_KEY_ESCAPE, 0, 0, 0, 0, 0);
  vTaskDelay(pdMS_TO_TICKS(500));
  kb_input_string(password);
  // 输入回车
  kb_input_combination_key(0, HID_KEY_ENTER, 0, 0, 0, 0, 0);
}

static void keep_alive_timer_callback(TimerHandle_t xTimer) {
  // 定义正方形轨迹参数
  static int step = 0;          // 当前步骤: 0=右, 1=下, 2=左, 3=上
  static int sub_step = 0;      // 当前边内的子步数
  const int steps_per_side = 2; // 每条边分为多少步移动完成 (数值越大越平滑但速度慢，越小越快但跳跃感强)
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

static void auto_click_timer_callback(TimerHandle_t xTimer) {
  if (auto_click.count == 0) {
    if (auto_click.type == kAutoClickTypeMouse) {
      ch9329_send_mouse_abs_data(auto_click.keycode, auto_click.coor_x, auto_click.coor_y, auto_click.scroll);
      vTaskDelay(pdMS_TO_TICKS(DEVICE_CLICK_INTERVAL_MS));
      ch9329_send_mouse_abs_data(0, auto_click.coor_x, auto_click.coor_y, 0);
    } else if (auto_click.type == kAutoClickTypeKeyboard) {
      kb_input_combination_key(0, auto_click.keycode, 0, 0, 0, 0, 0);
    }
  } else {
    if (auto_click_counter < auto_click.count) {
      if (auto_click.type == kAutoClickTypeMouse) {
        ch9329_send_mouse_abs_data(auto_click.keycode, auto_click.coor_x, auto_click.coor_y, auto_click.scroll);
        vTaskDelay(pdMS_TO_TICKS(DEVICE_CLICK_INTERVAL_MS));
        ch9329_send_mouse_abs_data(0, auto_click.coor_x, auto_click.coor_y, 0);
      } else if (auto_click.type == kAutoClickTypeKeyboard) {
        kb_input_combination_key(0, auto_click.keycode, 0, 0, 0, 0, 0);
      }
      auto_click_counter++;
    } else {
      auto_click_counter = 0;
      xTimerStop(auto_click_timer, 0);
    }
  }
}

static void mouse_move_timer_callback(TimerHandle_t xTimer) {
  if (s_mouse_move_dir == kMouseMoveDirDown) {
    mouse_move(0, MOUSE_MOVE_STEP);
  } else if (s_mouse_move_dir == kMouseMoveDirLeft) {
    mouse_move(-MOUSE_MOVE_STEP, 0);
  } else if (s_mouse_move_dir == kMouseMoveDirRight) {
    mouse_move(MOUSE_MOVE_STEP, 0);
  } else {
    mouse_move(0, -MOUSE_MOVE_STEP);
  }
}

// 辅助函数：向 pressed_keys 数组中添加一个键码
static bool add_pressed_key(uint8_t keycode) {
    for (int i = 0; i < 6; i++) {
        if (s_pressed_keys[i] == 0) {
            s_pressed_keys[i] = keycode;
            return true;
        }
    }
    return false; // 无空位，无法按下更多键
}

// 辅助函数：从 pressed_keys 数组中移除一个键码
static bool remove_pressed_key(uint8_t keycode) {
    for (int i = 0; i < 6; i++) {
        if (s_pressed_keys[i] == keycode) {
            s_pressed_keys[i] = 0;
            return true;
        }
    }
    return false; // 未找到要释放的键
}

// 辅助函数：发送当前所有按下的键（修饰键+普通键）
static void send_current_key_state(void) {
    // 调用底层发送函数，参数顺序：修饰键，然后是6个普通键
    // kb_input_combination_key(s_pressed_modifier,
    //                          s_pressed_keys[0], s_pressed_keys[1],
    //                          s_pressed_keys[2], s_pressed_keys[3],
    //                          s_pressed_keys[4], s_pressed_keys[5]);
    ch9329_send_kb_data(s_pressed_modifier, s_pressed_keys);
}

static void macro_task(void *pvParameters) {
    // 宏开始时重置按键状态（确保不会残留上一次宏的状态）
    s_pressed_modifier = 0;
    memset(s_pressed_keys, 0, sizeof(s_pressed_keys));
    mprintf("macro task start\n");
    for (uint8_t cur_step = 0; cur_step < s_macro_step_count; cur_step++) {
        macro_data_t cur_step_data = s_macro_data[cur_step];
        
        switch (cur_step_data.type) {
            case KEY_DOWN: {
                // 按下普通键
                uint8_t keycode = cur_step_data.operation;
                if (add_pressed_key(keycode)) {
                    send_current_key_state();
                }
                // 如果同时指定了修饰键（可选），则一并处理
                // if (cur_step_data.operation != 0) {
                //     s_pressed_modifier |= cur_step_data.operation;
                //     send_current_key_state();
                // }
                break;
            }
            
            case KEY_UP: {
                // 释放普通键
                uint8_t keycode = cur_step_data.operation;
                if (remove_pressed_key(keycode)) {
                    send_current_key_state();
                }
                // 如果同时指定了修饰键释放（可选）
                // if (cur_step_data.operation != 0) {
                //     s_pressed_modifier &= ~cur_step_data.operation;
                //     send_current_key_state();
                // }
                break;
            }
            
            case DELAY: {
                // 延迟，单位为 10ms
                uint32_t delay_ms = cur_step_data.operation * 10;
                vTaskDelay(pdMS_TO_TICKS(delay_ms));
                break;
            }
            
            case MODIFY_DOWN: {
                // 按下修饰键（支持多个修饰键同时按下）
                s_pressed_modifier |= cur_step_data.operation;
                send_current_key_state();
                break;
            }
            
            case MODIFY_UP: {
                // 释放修饰键
                s_pressed_modifier &= ~cur_step_data.operation;
                send_current_key_state();
                break;
            }
            
            default:
                break;
        }
    }
    // 主动释放所有按键
    kb_release_all_keys();
    vTaskDelete(NULL);

    macro_task_handler = NULL;
    // 宏结束后可选择性释放所有按键（避免粘连）
    // 但通常由宏的最后一步自行释放，此处不做强制
}