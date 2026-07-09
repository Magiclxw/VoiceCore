#ifndef _ANALOG_DEVICE_H
#define _ANALOG_DEVICE_H

#include "FreeRTOS.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include "user_ch9329.h"
#include "hid_protocol.h"
#include "hid.h"

#define SWITCH_SIGNAL_GPIO  GPIO_NUM_B3

/* ============= 模式切换命令 (来自 cmd_reply_data.json) ============= */
#define CMD_TO_NORMAL_MODE      "toNormalMode"
#define CMD_TO_KEEP_AWAKE       "toKeepAwake"
#define CMD_TO_AUTO_CLICK       "toAutoClick"
#define CMD_TO_MACRO            "toMacro"
#define CMD_TO_SETTING          "toSetting"

/* ============= 环境进入/退出命令 ============= */
#define CMD_EXIT_ALL_ENV        "exitAllEnv"
#define CMD_ENTER_GLOBAL        "enterGlobal"
#define CMD_EXIT_GLOBAL         "exitGlobal"
#define CMD_ENTER_DELTA_FORCE   "enterDeltaForce"
#define CMD_EXIT_DELTA_FORCE    "exitDeltaForce"
#define CMD_ENTER_PUBG          "enterPUBG"
#define CMD_EXIT_PUBG           "exitPUBG"
#define CMD_ENTER_OVERWATCH     "enterOverWatch"
#define CMD_EXIT_OVERWATHC      "exitOverWatch"
#define CMD_ENTER_ABREAKOUT     "enterABreakout"
#define CMD_EXIT_ABREAKOUT      "exitABreakout"
#define CMD_ENTER_LC_EDA        "enterLceda"
#define CMD_EXIT_LC_EDA         "exitLceda"
#define CMD_ENTER_PPT           "enterPpt"
#define CMD_EXIT_PPT            "exitPpt"
#define CMD_ENTER_WORD          "enterWord"
#define CMD_EXIT_WORD           "exitWord"
#define CMD_ENTER_EXCEL         "enterExcel"
#define CMD_EXIT_EXCEL          "exitExcel"
#define CMD_ENTER_PS            "enterPs"
#define CMD_EXIT_PS             "exitPs"
#define CMD_ENTER_SOLIDWORKS    "enterSolidworks"
#define CMD_EXIT_SOLIDWORKS     "exitSolidworks"
#define CMD_ENTER_VSCODE        "enterVscode"
#define CMD_EXIT_VSCODE         "exitVscode"
#define CMD_ENTER_LINUX         "enterLinux"
#define CMD_EXIT_LINUX          "exitLinux"
#define CMD_ENTER_BROWSER       "enterBrowser"
#define CMD_EXIT_BROWSER        "exitBrowser"

/* ============= 全局通用命令 ============= */
#define CMD_SELECT_ALL      "selectAll"
#define CMD_COPY            "copy"
#define CMD_CUT             "cut"
#define CMD_UNDO            "undo"
#define CMD_REDO            "redo"
#define CMD_PASTE           "paste"
#define CMD_SLEEP_LOCK      "sleepLock"
#define CMD_FIND            "find"
#define CMD_REPLACE         "replace"
#define CMD_LEFT_CLICK      "leftClick"
#define CMD_RIGHT_CLICK     "rightClick"
#define CMD_MUTE            "mute"
#define CMD_VOL_UP          "volUp"
#define CMD_VOL_DOWN        "volDown"
#define CMD_PLAY_PAUSE      "playPause"
#define CMD_OPEN_MAIL       "openMail"
#define CMD_OPEN_CALC       "openCalc"
#define CMD_OPEN_PC         "openPc"
#define CMD_OPEN_BROWSER    "openBrowser"
#define CMD_KEY_1           "key1"
#define CMD_KEY_2           "key2"
#define CMD_KEY_3           "key3"
#define CMD_MOUSE_UP        "mouseUp"
#define CMD_MOUSE_DOWN      "mouseDown"
#define CMD_MOUSE_LEFT      "mouseLeft"
#define CMD_MOUSE_RIGHT     "mouseRight"
#define CMD_MOUSE_STOP      "mouseStop"
#define CMD_PREV_TRACK      "prevTrack"
#define CMD_NEXT_TRACK      "nextTrack"

/* 组合键 1~10 */
#define CMD_COMB_1  "comb1"
#define CMD_COMB_2  "comb2"
#define CMD_COMB_3  "comb3"
#define CMD_COMB_4  "comb4"
#define CMD_COMB_5  "comb5"
#define CMD_COMB_6  "comb6"
#define CMD_COMB_7  "comb7"
#define CMD_COMB_8  "comb8"
#define CMD_COMB_9  "comb9"
#define CMD_COMB_10 "comb10"

/* 宏 1~10  */
#define CMD_MACRO_1  "macro1"
#define CMD_MACRO_2  "macro2"
#define CMD_MACRO_3  "macro3"
#define CMD_MACRO_4  "macro4"
#define CMD_MACRO_5  "macro5"
#define CMD_MACRO_6  "macro6"
#define CMD_MACRO_7  "macro7"
#define CMD_MACRO_8  "macro8"
#define CMD_MACRO_9  "macro9"
#define CMD_MACRO_10 "macro10"

/* 自动点击 1~10 */
#define CMD_AUTO_CLICK_1  "autoClick1"
#define CMD_AUTO_CLICK_2  "autoClick2"
#define CMD_AUTO_CLICK_3  "autoClick3"
#define CMD_AUTO_CLICK_4  "autoClick4"
#define CMD_AUTO_CLICK_5  "autoClick5"
#define CMD_AUTO_CLICK_6  "autoClick6"
#define CMD_AUTO_CLICK_7  "autoClick7"
#define CMD_AUTO_CLICK_8  "autoClick8"
#define CMD_AUTO_CLICK_9  "autoClick9"
#define CMD_AUTO_CLICK_10 "autoClick10"

/* ============= 立创 EDA ============= */
#define CMD_LC_TOGGLE_UNIT     "toggleUnit"
#define CMD_LC_ALIGN_LEFT      "alignLeft"
#define CMD_LC_ALIGN_CENTER_X  "alignCenterX"
#define CMD_LC_ALIGN_RIGHT     "alignRight"
#define CMD_LC_ALIGN_TOP       "alignTop"
#define CMD_LC_ALIGN_CENTER_Y  "alignCenterY"
#define CMD_LC_ALIGN_BOTTOM    "alignBottom"
#define CMD_LC_DISTRIBUTE_X    "distributeX"
#define CMD_LC_DISTRIBUTE_Y    "distributeY"
#define CMD_LC_PLACE_LABEL     "placeLabel"
#define CMD_LC_DRAW_TEXT       "drawText"
#define CMD_LC_DIFF_PAIR       "diffPair"
#define CMD_LC_LENGTH_TUNE     "lengthTune"
#define CMD_LC_PLACE_VIA       "placeVia"
#define CMD_LC_TO_TOP_LAYER    "toTopLayer"
#define CMD_LC_TO_BOTTOM_LAYER "toBottomLayer"
#define CMD_LC_REBUILD_COPPER  "rebuildCopper"
#define CMD_LC_MEASURE_DIST    "measureDist"
#define CMD_LC_HIDE_LINE       "hideLine"
#define CMD_LC_NEXT_LAYER      "nextLayer"
#define CMD_LC_PRV_LAYER       "prvLayer"

/* ============= PPT ============= */
#define CMD_PPT_PLAY             "play"
#define CMD_PPT_PLAY_FROM_START  "playFromStart"
#define CMD_PPT_NEXT_SLIDE       "nextSlide"
#define CMD_PPT_PREV_SLIDE       "prevSlide"
#define CMD_PPT_CLEAR_PEN        "clearPen"
#define CMD_PPT_PEN_BRUSH        "penBrush"
#define CMD_PPT_HIGHLIGHTER      "highlighter"
#define CMD_PPT_ERASER           "eraser"
#define CMD_PPT_NEW_SLIDE        "newSlide"

/* ============= Word ============= */
#define CMD_WORD_OVER_STRIKING   "overStriking"
#define CMD_WORD_ITALIC          "italic"
#define CMD_WORD_UNDERLINE       "underline"
#define CMD_WORD_FONT_SIZE_UP    "fontSizeUp"
#define CMD_WORD_FONT_SIZE_DOWN  "fontSizeDown"
#define CMD_WORD_ALIGN_LEFT      "alignLeft"
#define CMD_WORD_ALIGN_CENTER    "alignCenter"
#define CMD_WORD_ALIGN_RIGHT     "alignRight"
#define CMD_WORD_ALIGN_JUSTIFY   "alignJustify"
#define CMD_WORD_SCREENSHOT      "screenshot"
#define CMD_WORD_TRANSLATE       "translate"

/* ============= Excel ============= */
#define CMD_EXCEL_LINE_BREAK     "lineBreak"
#define CMD_EXCEL_INPUT_DATE     "inputDate"
#define CMD_EXCEL_INPUT_TIME     "inputTime"
#define CMD_EXCEL_HYPERLINK      "hyperlink"
#define CMD_EXCEL_MOVE_UP        "moveUp"
#define CMD_EXCEL_MOVE_DOWN      "moveDown"
#define CMD_EXCEL_MOVE_LEFT      "moveLeft"
#define CMD_EXCEL_MOVE_RIGHT     "moveRight"
#define CMD_EXCEL_MERGE_CELLS    "mergeCells"
#define CMD_EXCEL_CONTEXT_MENU   "contextMenu"
#define CMD_EXCEL_FILTER         "filter"
#define CMD_EXCEL_FLASH_FILL     "flashFill"

/* ============= VSCode ============= */
#define CMD_VSCODE_CMD_PALETTE   "cmdPalette"
#define CMD_VSCODE_OPEN_TERM     "openTerm"
#define CMD_VSCODE_NEW_WINDOW    "newWindow"
#define CMD_VSCODE_CLOSE_WINDOW  "closeWindow"
#define CMD_VSCODE_FORMAT_CODE   "formatCode"
#define CMD_VSCODE_COMMENT_LINE  "commentLine"
#define CMD_VSCODE_INDENT        "indent"
#define CMD_VSCODE_OUTDENT       "outdent"
#define CMD_VSCODE_GO_HOME       "goHome"
#define CMD_VSCODE_GO_END        "goEnd"
#define CMD_VSCODE_START_DEBUG   "startDebug"
#define CMD_VSCODE_STOP_DEBUG    "stopDebug"
#define CMD_VSCODE_PREV_POS      "prevPos"
#define CMD_VSCODE_NEXT_POS      "nextPos"
#define CMD_VSCODE_GO_TO_DEF     "goToDef"
#define CMD_VSCODE_GO_TO_DECL    "goToDecl"

/* ============= 三角洲行动 ============= */
#define CMD_DF_FLASH            "flash"
#define CMD_DF_IR               "ir"
#define CMD_DF_TOGGLE_ZOOM      "toggleZoom"
#define CMD_DF_BIPOD            "bipod"
#define CMD_DF_RANGE_FIND       "rangeFind"
#define CMD_DF_CLEAR_DEBUFF     "clearDebuff"
#define CMD_DF_HEAL             "heal"
#define CMD_DF_TOGGLE_MAP       "toggleMap"
#define CMD_DF_PREPARE_THROW    "prepareThrow"
#define CMD_DF_QUIET_STEPS      "quietSteps"
#define CMD_DF_NIGHT_SIGHT      "nightSight"
#define CMD_DF_DEFENSE          "defense"
#define CMD_DF_FLARE            "flare"
#define CMD_DF_TOGGLE_FLY_MODE  "toggleFlyMode"
#define CMD_DF_TOGGLE_VIEW      "toggleView"
#define CMD_DF_HEALTH           "health"

/* ============= PUBG ============= */
#define CMD_PUBG_PRONE           "prone"
#define CMD_PUBG_CROUCH          "crouch"
#define CMD_PUBG_FIRING_MODE     "firingMode"
#define CMD_PUBG_HOLSTER         "holsterWeapons"
#define CMD_PUBG_SIGHT_CHANGE    "sightChange"
#define CMD_PUBG_FRAG_GRENADE    "fragGrenade"
#define CMD_PUBG_STUN_GRENADE    "stunGrenade"
#define CMD_PUBG_SMOKE_GRENADE   "smokeGrenade"
#define CMD_PUBG_MOLOTOV         "molotovCocktail"
#define CMD_PUBG_DECOY_GRENADE   "decoyGrenade"
#define CMD_PUBG_SPIKE_TRAP      "spikeTrap"
#define CMD_PUBG_STICKY_BOMB     "stickyBomb"
#define CMD_PUBG_BZ_GRENADE      "bzGrenade"
#define CMD_PUBG_INSPECT_WEAPON  "inspectWeapon"
#define CMD_PUBG_MED_KIT         "medKit"
#define CMD_PUBG_FIRST_AID       "firstAidKit"
#define CMD_PUBG_BANDAGE         "bandage"
#define CMD_PUBG_HEAL            "heal"
#define CMD_PUBG_AD_SYRINGE      "adSyringe"
#define CMD_PUBG_PAIN_KILLER     "painkiller"
#define CMD_PUBG_ENERGY_DRINK    "energyDrink"
#define CMD_PUBG_TOGGLE_MAP      "toggleMap"
#define CMD_PUBG_EMOTE_1  "emoteSpray1"
#define CMD_PUBG_EMOTE_2  "emoteSpray2"
#define CMD_PUBG_EMOTE_3  "emoteSpray3"
#define CMD_PUBG_EMOTE_4  "emoteSpray4"
#define CMD_PUBG_EMOTE_5  "emoteSpray5"
#define CMD_PUBG_EMOTE_6  "emoteSpray6"
#define CMD_PUBG_EMOTE_7  "emoteSpray7"
#define CMD_PUBG_EMOTE_8  "emoteSpray8"
#define CMD_PUBG_EMOTE_9  "emoteSpray9"
#define CMD_PUBG_EMOTE_10 "emoteSpray10"

/* ============= Overwatch ================ */
#define CMD_OW_SWITCH_CAP   "swtichCap"
#define CMD_OW_CAP1         "cap1"
#define CMD_OW_CAP2         "cap2"
#define CMD_OW_EMOTE1       "emote1"
#define CMD_OW_EMOTE2       "emote2"
#define CMD_OW_EMOTE3       "emote3"
#define CMD_OW_EMOTE4       "emote4"
#define CMD_OW_SPEECH1      "speech1"
#define CMD_OW_SPEECH2      "speech2"
#define CMD_OW_SPEECH3      "speech3"
#define CMD_OW_SPEECH4      "speech4"
#define CMD_OW_ULTIMATE_SKILL   "ultimateSkill"
#define CMD_OW_HELLO        "hello"
#define CMD_OW_NEED_HEAL    "needHeal"
#define CMD_OW_COME_TOGETHER    "comeTogether"
#define CMD_OW_UNDERSTAND   "understand"
#define CMD_OW_THANK        "thank"

/* ================== 暗区突围 ==================== */
#define CMD_AB_CROUCH       "crouch"
#define CMD_AB_PRONE        "prone"
#define CMD_AB_SILENT_STEPS "silentSteps"
#define CMD_AB_SUPER_POWER  "superPower"
#define CMD_AB_CHECK_MAGACINE   "checkMagacine"
#define CMD_AB_SWITCH_FIRE_MODE "switchFireMode"
#define CMD_AB_CHECK_FIRE_MODE  "checkFireMode"
#define CMD_AB_INSPECT_WEAPON   "inspectWeapon"
#define CMD_AB_TOGGLE_ZOOM      "toggleZoom"
#define CMD_AB_TOGGLE_EQUIPMENT "toggleEquipment"
#define CMD_AB_TOGGLE_DEVICE    "toggleDevice"
#define CMD_AB_HEAL             "heal"
#define CMD_AB_TOGGLE_MAP       "toggleMap"
#define CMD_AB_ADD_BULLET       "addBullet"
#define CMD_AB_SHORTCUT_5       "shortcut5"
#define CMD_AB_SHORTCUT_6       "shortcut6"
#define CMD_AB_SHORTCUT_7       "shortcut7"
#define CMD_AB_SHORTCUT_8       "shortcut8"


/* ============= 设备常量 ============= */
#define DEVICE_CLICK_INTERVAL_MS (50)
#define MOUSE_MOVE_STEP (3)
#define MOUSE_MOVE_INTERVAL_MS (50)

/* ============= 数据类型 ============= */
#define CMD_WORD_PREFIX "cmd_word_"

typedef enum{
    AUTO_CLICK_TYPE_MOUSE = 0,
    AUTO_CLICK_TYPE_KEYBOARD,
} auto_click_type_e;

typedef enum {
    kMouseMoveDirUp = 0,
    kMouseMoveDirDown,
    kMouseMoveDirLeft,
    kMouseMoveDirRight,
} mouse_move_dir_e;

typedef struct {
    auto_click_type_e type;
    uint8_t count;
    uint8_t interval_10ms;
    uint8_t keycode;
} auto_click_t;

typedef struct {
    uint16_t cmd_id;
    uint8_t modifier;
    uint8_t keycode[6];
} cmd_map_t;

/* ============= 函数声明 ============= */
void init_device(void);
bool exec_global_cmd(const char *cmd);
bool exec_delta_force_cmd(const char *cmd);
bool exec_pubg_cmd(const char *cmd);
bool exec_overwatch_cmd(const char *cmd);
bool exec_arena_breakout_cmd(const char *cmd);
void handle_parsed_cmd(const parsed_cmd_t *cmd);

#endif
