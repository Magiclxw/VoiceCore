#ifndef _ANALOG_DEVICE_H
#define _ANALOG_DEVICE_H

#include "FreeRTOS.h" 
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <math.h>
#include "user_ch9329.h"
#include "hid.h"
#include "string.h"

#define CMD_WORD_GOOD_BYE               (2)
#define CMD_WORD_RELEASE_ALL_KEYS       (3)

#define CMD_WORD_ENTER_OFFICE_MODE      (10)
#define CMD_WORD_ENTER_GAME_MODE        (11)
#define CMD_WORD_ENTER_SETTING_MODE     (12)
#define CMD_WORD_ENTER_AUTO_CLICK_MODE  (13)
#define CMD_WORD_ENTER_KP_AWAKE_MODE    (14)
#define CMD_WORD_ENTER_MACRO_MODE       (15)

#define CMD_WORD_EXIT_ALL_ENV           (20)    // 退出所有环境
#define CMD_WORD_ENTER_GLOBAL           (21)
#define CMD_WORD_EXIT_GLOBAL            (22)

#define CMD_WORD_ENTER_DELTA_FORCE      (23)
#define CMD_WORD_EXIT_DELTA_FORCE       (24)
#define CMD_WORD_ENTER_PUBG             (25)
#define CMD_WORD_EXIT_PUBG              (26)
#define CMD_WORD_ENTER_OVERWATCH        (27)
#define CMD_WORD_EXIT_OVERWATCH         (28)
#define CMD_WORD_ENTER_AREAN_BREAKOUT   (29)
#define CMD_WORD_EXIT_AREAN_BREAKOUT    (30)

#define CMD_WORD_ENTER_LC_EDA           (150)
#define CMD_WORD_EXIT_LC_EDA            (151)
#define CMD_WORD_ENTER_PPT              (152)
#define CMD_WORD_EXIT_PPT               (153)
#define CMD_WORD_ENTER_WORD             (154)
#define CMD_WORD_EXIT_WORD              (155)
#define CMD_WORD_ENTER_EXCEL            (156)
#define CMD_WORD_EXIT_EXCEL             (157)
#define CMD_WORD_ENTER_PS               (158)
#define CMD_WORD_EXIT_PS                (159)
#define CMD_WORD_ENTER_SOLIDWORKS       (160)
#define CMD_WORD_EXIT_SOLIDWORKS        (161)
#define CMD_WORD_ENTER_VSCODE           (162)
#define CMD_WORD_EXIT_VSCODE            (163)
#define CMD_WORD_ENTER_EDGE             (164)
#define CMD_WORD_EXIT_EDGE              (165)

#define CMD_WORD_AUTO_CLICK_1           (900)
#define CMD_WORD_AUTO_CLICK_2           (901)
#define CMD_WORD_AUTO_CLICK_3           (902)
#define CMD_WORD_AUTO_CLICK_4           (903)
#define CMD_WORD_AUTO_CLICK_5           (904)
#define CMD_WORD_AUTO_CLICK_6           (905)
#define CMD_WORD_AUTO_CLICK_7           (906)
#define CMD_WORD_AUTO_CLICK_8           (907)
#define CMD_WORD_AUTO_CLICK_9           (908)
#define CMD_WORD_AUTO_CLICK_10          (909)

#define CMD_WORD_MACRO_1                (950)
#define CMD_WORD_MACRO_2                (951)
#define CMD_WORD_MACRO_3                (952)
#define CMD_WORD_MACRO_4                (953)
#define CMD_WORD_MACRO_5                (954)
#define CMD_WORD_MACRO_6                (955)
#define CMD_WORD_MACRO_7                (956)
#define CMD_WORD_MACRO_8                (957)
#define CMD_WORD_MACRO_9                (958)
#define CMD_WORD_MACRO_10               (959)

#define CMD_WORD_GB_SELECT_ALL          (1000)
#define CMD_WORD_GB_COPY                (1001)
#define CMD_WORD_GB_CUT                 (1002)
#define CMD_WORD_GB_UNDO                (1003)
#define CMD_WORD_GB_REDO                (1004)
#define CMD_WORD_GB_PASTE               (1005)
#define CMD_WORD_GB_SLEEP_LOCK          (1006)
#define CMD_WORD_GB_FIND                (1007)
#define CMD_WORD_GB_REPLACE             (1008)
#define CMD_WORD_GB_LEFT_CLICK          (1009)
#define CMD_WORD_GB_RIGHT_CLICK         (1010)
#define CMD_WORD_GB_MUTE                (1011)
#define CMD_WORD_GB_VOLUME_UP           (1012)
#define CMD_WORD_GB_VOLUME_DOWN         (1013)
#define CMD_WORD_GB_PLAY_PAUSE          (1014)
#define CMD_WORD_GB_MAIL                (1015)
#define CMD_WORD_GB_CALCULATOR          (1016)
#define CMD_WORD_GB_PC                  (1017)
#define CMD_WORD_GB_BROWSER             (1018)
#define CMD_WORD_GB_CLICK_1             (1019)
#define CMD_WORD_GB_CLICK_2             (1020)
#define CMD_WORD_GB_CLICK_3             (1021)
#define CMD_WORD_GB_CLICK_4             (1022)
#define CMD_WORD_GB_MOUSE_UP            (1023)
#define CMD_WORD_GB_MOUSE_DOWN          (1024)
#define CMD_WORD_GB_MOUSE_LEFT          (1025)
#define CMD_WORD_GB_MOUSE_RIGHT         (1026)
#define CMD_WORD_GB_MOUSE_STOP          (1027)
#define CMD_WORD_GB_NEXT_TRACK          (1028)
#define CMD_WORD_GB_PREV_TRACK          (1029)
#define CMD_WORD_GB_COMBO_1             (1030)
#define CMD_WORD_GB_COMBO_2             (1031)
#define CMD_WORD_GB_COMBO_3             (1032)
#define CMD_WORD_GB_COMBO_4             (1033)
#define CMD_WORD_GB_COMBO_5             (1034)
#define CMD_WORD_GB_COMBO_6             (1035)
#define CMD_WORD_GB_COMBO_7             (1036)
#define CMD_WORD_GB_COMBO_8             (1037)
#define CMD_WORD_GB_COMBO_9             (1038)
#define CMD_WORD_GB_COMBO_10            (1039)
#define CMD_WORD_GB_UNLOCK_COMPUTER     (1040)

// 办公
#define CMD_WORD_LC_UNIT                (1180)
#define CMD_WORD_LC_LEFT_ALIGN          (1181)
#define CMD_WORD_LC_H_ALIGN             (1182)
#define CMD_WORD_LC_RIGHT_ALIGN         (1183)
#define CMD_WORD_LC_TOP_ALIGN           (1184)
#define CMD_WORD_LC_CENTER_Y_ALIGN      (1185)
#define CMD_WORD_LC_BOTTOM_ALIGN        (1186)
#define CMD_WORD_LC_H_SPACING           (1187)
#define CMD_WORD_LC_V_SPACING           (1188)
#define CMD_WORD_LC_TAG                 (1189)
#define CMD_WORD_LC_TEXT                (1190)
#define CMD_WORD_LC_DIFF_LINE           (1191)
#define CMD_WORD_LC_EQ_ADJ              (1192)
#define CMD_WORD_LC_VIA_HOLE            (1193)
#define CMD_WORD_LC_TOP_LAYER           (1194)
#define CMD_WORD_LC_BOTTOM_LAYER        (1195)
#define CMD_WORD_LC_RE_PLATING          (1196)
#define CMD_WORD_LC_MEASURE             (1197)
#define CMD_WORD_LC_HIDE_WIRE           (1198)
#define CMD_WORD_LC_PRV_LAYER           (1199)
#define CMD_WORD_LC_NEXT_LAYER          (1200)

#define CMD_WORD_PPT_PLAY               (1320)
#define CMD_WORD_PPT_PLAY_FROM_START    (1321)
#define CMD_WORD_PPT_NEXT_SLIDE         (1322)
#define CMD_WORD_PPT_PREV_SLIDE         (1323)
#define CMD_WORD_PPT_CLEAR_PEN          (1324)
#define CMD_WORD_PPT_PEN_BRUSH          (1325)
#define CMD_WORD_PPT_HIGH_LIGHTER       (1326)
#define CMD_WORD_PPT_ERASER             (1327)
#define CMD_WORD_PPT_NEW_SLIDE          (1328)
#define CMD_WORD_PPT_QUIT_PLAY          (1329) 

#define CMD_WORD_WORD_OVER_STRIKING     (1350)
#define CMD_WORD_WORD_ITALIC            (1351)
#define CMD_WORD_WORD_UNDER_LINE        (1352)
#define CMD_WORD_WORD_FONT_SIZE_UP      (1353)
#define CMD_WORD_WORD_FONT_SIZE_DOWN    (1354)
#define CMD_WORD_WORD_ALIGN_LEFT        (1181)
#define CMD_WORD_WORD_ALIGN_CENTER      (1355)
#define CMD_WORD_WORD_ALIGN_RIGHT       (1183)
#define CMD_WORD_WORD_ALIGN_JUSTIFY     (1356)
#define CMD_WORD_WORD_SCREENSHOT        (1357)
#define CMD_WORD_WORD_TRANSLATE         (1358)

#define CMD_WORD_EXCEL_FONT_SIZE_UP     (1353)
#define CMD_WORD_EXCEL_FONT_SIZE_DOWN   (1354)
#define CMD_WORD_EXCEL_LINE_BREAK       (1380)
#define CMD_WORD_EXCEL_INPUT_DATE       (1381)
#define CMD_WORD_EXCEL_INPUT_TIME       (1382)
#define CMD_WORD_EXCEL_HYPER_LINK       (1383)
#define CMD_WORD_EXCEL_MOVE_UP          (1384)
#define CMD_WORD_EXCEL_MOVE_DOWN        (1385)
#define CMD_WORD_EXCEL_MOVE_LEFT        (1386)
#define CMD_WORD_EXCEL_MOVE_RIGHT       (1387)
#define CMD_WORD_EXCEL_MERGE_CELLS      (1388)
#define CMD_WORD_EXCEL_CONTEXT_MENU     (1389)
#define CMD_WORD_EXCEL_FILTER           (1390)
#define CMD_WORD_EXCEL_FLASH_FILL       (1391)

#define CMD_WORD_PS_MOVE_TOOL           (1400)
#define CMD_WORD_PS_MARQUEE_TOOL        (1401)
#define CMD_WORD_PS_LASSO_TOOL          (1402)
#define CMD_WORD_PS_MAGIC_WAND          (1403)
#define CMD_WORD_PS_CROP_TOOL           (1404)
#define CMD_WORD_PS_EYE_DROPPER_TOOL    (1405)
#define CMD_WORD_PS_BRUSH_TOOL          (1406)
#define CMD_WORD_PS_ERASER_TOOL         (1407)
#define CMD_WORD_PS_GRADIENT_TOOL       (1408)
#define CMD_WORD_PS_TEXT_TOOL           (1409)
#define CMD_WORD_PS_HAND_TOOL           (1410)
#define CMD_WORD_PS_ZOOM_TOOL           (1411)
#define CMD_WORD_PS_DUP_LAYER           (1412)
#define CMD_WORD_PS_NEW_LAYER           (1413)
#define CMD_WORD_PS_MERGE_LAYER         (1414)
#define CMD_WORD_PS_DE_SELECT           (1415)
#define CMD_WORD_PS_RE_SELECT           (1416)
#define CMD_WORD_PS_FREE_TRANSFORM      (1417)
#define CMD_WORD_PS_LEVELS              (1418)
#define CMD_WORD_PS_CURVES              (1419)
#define CMD_WORD_PS_COLOR_CORRECT       (1420)
#define CMD_WORD_PS_BLACK_WHITE         (1421)
#define CMD_WORD_PS_REPEAT_FILTER       (1422)
#define CMD_WORD_PS_TOGGLE_GRID         (1423)
#define CMD_WORD_PS_TOGGLE_GUIDE        (1424)
#define CMD_WORD_PS_TOGGLE_PANEL        (1425)

#define CMD_WORD_SW_FACE_FRONT          (1450)
#define CMD_WORD_SW_ZOOM_FIT            (1451)
#define CMD_WORD_SW_TOOL_BAR            (1452)
#define CMD_WORD_SW_DRAW_LINE           (1453)
#define CMD_WORD_SW_DRAW_RECT           (1454)
#define CMD_WORD_SW_DRAW_CIRCLE         (1455)
#define CMD_WORD_SW_DRAW_TRIANGLE       (1456)
#define CMD_WORD_SW_HIDE_PART           (1457)
#define CMD_WORD_SW_SHOW_PART           (1458)

#define CMD_WORD_VSCODE_CMD_PALETTE     (1500)
#define CMD_WORD_VSCODE_OPEN_TERM       (1501)
#define CMD_WORD_VSCODE_NEW_WINDOW      (1502)
#define CMD_WORD_VSCODE_CLOSE_WINDOW    (1503)
#define CMD_WORD_VSCODE_FORMAT_CODE     (1504)
#define CMD_WORD_VSCODE_COMMENT_LINE    (1505)
#define CMD_WORD_VSCODE_INDENT          (1506)
#define CMD_WORD_VSCODE_OUT_DENT        (1507)
#define CMD_WORD_VSCODE_GO_HOME         (1508)
#define CMD_WORD_VSCODE_GO_END          (1509)
#define CMD_WORD_VSCODE_START_DEBUG     (1510)
#define CMD_WORD_VSCODE_STOP_DEBUG      (1511)
#define CMD_WORD_VSCODE_PREV_POS        (1512)
#define CMD_WORD_VSCODE_NEXT_POS        (1513)
#define CMD_WORD_VSCODE_GO_TO_DEF       (1514)
#define CMD_WORD_VSCODE_GO_TO_DECL      (1515)

#define CMD_WORD_EDGE_HISTORY           (1580)
#define CMD_WORD_EDGE_OPEN_DOWNLOAD     (1581)
#define CMD_WORD_EDGE_NEXT_TAB          (1582)
#define CMD_WORD_EDGE_PREV_TAB          (1583)
#define CMD_WORD_EDGE_BACK              (1584)
#define CMD_WORD_EDGE_FORWARD           (1585)
#define CMD_WORD_EDGE_FULL_SCREEN       (1586)
#define CMD_WORD_EDGE_SCROLL_UP         (1587)
#define CMD_WORD_EDGE_SCROLL_DOWN       (1588)

// 游戏
#define CMD_WORD_DF_FLASH               (20000)
#define CMD_WORD_DF_IR                  (20001)
#define CMD_WORD_DF_TOGGLE_ZOOM         (20002)
#define CMD_WORD_DF_BIPOD               (20003)
#define CMD_WORD_DF_RANGE_FIND          (20004)
#define CMD_WORD_DF_CLEAR_DEBUFF        (20005)
#define CMD_WORD_DF_HEAL                (20006)
#define CMD_WORD_DF_MAP                 (20007)
#define CMD_WORD_DF_DEFENSE             (20008)
#define CMD_WORD_DF_FLARE               (20009)
#define CMD_WORD_DF_SWITCH_MODE         (20010)
#define CMD_WORD_DF_SWITCH_VIEW         (20011)
#define CMD_WORD_DF_PREPARE_THROW       (20012)

#define CMD_WORD_PUBG_PRONE             (20030)
#define CMD_WORD_PUBG_CROUCH            (20031)
#define CMD_WORD_PUBG_FIRING_MODE       (20032)
#define CMD_WORD_PUBG_HOLSTER_WEAPON    (20033)
#define CMD_WORD_PUBG_SIGHT_CHANGE      (20034)
#define CMD_WORD_PUBG_FRAG_GRENADE      (20035)
#define CMD_WORD_PUBG_STUN_GRENADE      (20036)
#define CMD_WORD_PUBG_SMOKE_GRENADE     (20037)
#define CMD_WORD_PUBG_MOLOTOV_COCKTAIL  (20038)
#define CMD_WORD_PUBG_DECOY_GRENADE     (20039)
#define CMD_WORD_PUBG_SPIKE_TRAP        (20040)
#define CMD_WORD_PUBG_STICKY_BOMB       (20041)
#define CMD_WORD_PUBG_BZ_GRENADE        (20042)
#define CMD_WORD_PUBG_INSPECT_WEAPON    (20043)
#define CMD_WORD_PUBG_MED_KIT           (20044)
#define CMD_WORD_PUBG_FIRST_AID_KIT     (20045)
#define CMD_WORD_PUBG_BANDAGE           (20046)
#define CMD_WORD_PUBG_HEAL              (20006)
#define CMD_WORD_PUBG_AD_SYRINGE        (20048)
#define CMD_WORD_PUBG_PAINKILL          (20049)
#define CMD_WORD_PUBG_ENERGY_DRINK      (20050)
#define CMD_WORD_PUBG_TOGGLE_MAP        (20007)
#define CMD_WORD_PUBG_EMOTE_SPRAY1      (20052)
#define CMD_WORD_PUBG_EMOTE_SPRAY2      (20053)
#define CMD_WORD_PUBG_EMOTE_SPRAY3      (20054)
#define CMD_WORD_PUBG_EMOTE_SPRAY4      (20055)
#define CMD_WORD_PUBG_EMOTE_SPRAY5      (20056)
#define CMD_WORD_PUBG_EMOTE_SPRAY6      (20057) 
#define CMD_WORD_PUBG_EMOTE_SPRAY7      (20058)
#define CMD_WORD_PUBG_EMOTE_SPRAY8      (20059)

#define CMD_WORD_OW_CAP_1               (20101)
#define CMD_WORD_OW_CAP_2               (20102)
#define CMD_WORD_OW_EMOTE_1             (20103) 
#define CMD_WORD_OW_EMOTE_2             (20104) 
#define CMD_WORD_OW_EMOTE_3             (20105) 
#define CMD_WORD_OW_EMOTE_4             (20106) 
#define CMD_WORD_OW_SPEECH_1            (20107)
#define CMD_WORD_OW_SPEECH_2            (20108)
#define CMD_WORD_OW_SPEECH_3            (20109)
#define CMD_WORD_OW_SPEECH_4            (20110)
#define CMD_WORD_OW_ULTIMATE_SKILL      (20111)
#define CMD_WORD_OW_HELLO               (20112)
#define CMD_WORD_OW_NEED_HEAL           (20113)
#define CMD_WORD_OW_COME_TOGETHER       (20114)
#define CMD_WORD_OW_UNDERSTAND          (20115)
#define CMD_WORD_OW_THANK               (20116)

#define CMD_WORD_AB_CROUCH              (20031)
#define CMD_WORD_AB_PRONE               (20030)
#define CMD_WORD_AB_SILENT_STEPS        (20132)
#define CMD_WORD_AB_SUPER_POWER         (20133)
#define CMD_WORD_AB_CHECK_MAGACINE      (20134)
#define CMD_WORD_AB_SWITCH_FIRE_MODE    (20135)
#define CMD_WORD_AB_CHECK_FIRE_MODE     (20136)
#define CMD_WORD_AB_INSPECT_WEAPON      (20043)
#define CMD_WORD_AB_TOGGLE_ZOOM         (20002)
#define CMD_WORD_AB_TOGGLE_EQUIPMENT    (20139)
#define CMD_WORD_AB_TOGGLE_DEVICE       (20140)
#define CMD_WORD_AB_HEAL                (20006)
#define CMD_WORD_AB_TOGGLE_MAP          (20007)
#define CMD_WORD_AB_ADD_BULLET          (20141)
#define CMD_WORD_AB_SHORTCUT5           (20142)
#define CMD_WORD_AB_SHORTCUT6           (20143)
#define CMD_WORD_AB_SHORTCUT7           (20144)
#define CMD_WORD_AB_SHORTCUT8           (20145)


#define DEVICE_CLICK_INTERVAL_MS (50)
#define MOUSE_MOVE_STEP (3)
#define MOUSE_MOVE_INTERVAL_MS (50)

typedef enum{
    kAutoClickTypeMouse = 0,
    kAutoClickTypeKeyboard,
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
    uint16_t coor_x;
    uint16_t coor_y;
    uint8_t scroll;
} auto_click_t;

typedef struct {
    uint16_t cmd_id;
    uint8_t modifier;
    uint8_t keycode[6];
} cmd_map_t;


void init_device();
void exec_start_keep_awake();
void exec_stop_keep_awake();
void exec_start_auto_click(uint8_t index);
void exec_stop_auto_click();
bool exec_global_cmd(uint16_t id);
bool exec_delta_force_cmd(uint16_t id);
bool exec_pubg_cmd(uint16_t id);
bool exec_overwatch_cmd(uint16_t id);
bool exec_arena_breakout_cmd(uint16_t id);
bool exec_lc_eda_cmd(uint16_t id);
bool exec_ppt_cmd(uint16_t id);
bool exec_word_cmd(uint16_t id);
bool exec_excel_cmd(uint16_t id);
bool exec_vscode_cmd(uint16_t id);
bool exec_ps_cmd(uint16_t id);
bool exec_sw_cmd(uint16_t id);
bool exec_edge_cmd(uint16_t id);
bool exec_auto_click_cmd(uint16_t id);
bool exec_macro_cmd(uint16_t id);
void exec_input_pc_password();
void kb_release_all_keys();

#endif