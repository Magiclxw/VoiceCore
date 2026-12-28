#ifndef KEYACTION_H
#define KEYACTION_H

#include <QString>
#include <QList>
#include <QMetaType>
#include <cstdint>

// ============================================================
// USB HID Keyboard Usage IDs (usage page 0x07)
// Keycode range: 0x00 = Reserved/None, 0x04 = 'a', 0x05 = 'b', ...
// ============================================================
enum HidKeycode : uint8_t {
    HID_KEY_NONE        = 0x00,
    HID_KEY_ERROR_ROLL  = 0x01,
    HID_KEY_POST_FAIL   = 0x02,
    HID_KEY_ERROR_UNDEF = 0x03,

    // Letters
    HID_KEY_A           = 0x04,
    HID_KEY_B           = 0x05,
    HID_KEY_C           = 0x06,
    HID_KEY_D           = 0x07,
    HID_KEY_E           = 0x08,
    HID_KEY_F           = 0x09,
    HID_KEY_G           = 0x0A,
    HID_KEY_H           = 0x0B,
    HID_KEY_I           = 0x0C,
    HID_KEY_J           = 0x0D,
    HID_KEY_K           = 0x0E,
    HID_KEY_L           = 0x0F,
    HID_KEY_M           = 0x10,
    HID_KEY_N           = 0x11,
    HID_KEY_O           = 0x12,
    HID_KEY_P           = 0x13,
    HID_KEY_Q           = 0x14,
    HID_KEY_R           = 0x15,
    HID_KEY_S           = 0x16,
    HID_KEY_T           = 0x17,
    HID_KEY_U           = 0x18,
    HID_KEY_V           = 0x19,
    HID_KEY_W           = 0x1A,
    HID_KEY_X           = 0x1B,
    HID_KEY_Y           = 0x1C,
    HID_KEY_Z           = 0x1D,

    // Numbers (top row)
    HID_KEY_1           = 0x1E,
    HID_KEY_2           = 0x1F,
    HID_KEY_3           = 0x20,
    HID_KEY_4           = 0x21,
    HID_KEY_5           = 0x22,
    HID_KEY_6           = 0x23,
    HID_KEY_7           = 0x24,
    HID_KEY_8           = 0x25,
    HID_KEY_9           = 0x26,
    HID_KEY_0           = 0x27,

    HID_KEY_ENTER       = 0x28,
    HID_KEY_ESCAPE      = 0x29,
    HID_KEY_BACKSPACE   = 0x2A,
    HID_KEY_TAB         = 0x2B,
    HID_KEY_SPACE       = 0x2C,
    HID_KEY_MINUS       = 0x2D,
    HID_KEY_EQUAL       = 0x2E,
    HID_KEY_LEFTBRACE   = 0x2F,
    HID_KEY_RIGHTBRACE  = 0x30,
    HID_KEY_BACKSLASH   = 0x31,
    HID_KEY_HASHTILDE   = 0x32,
    HID_KEY_SEMICOLON   = 0x33,
    HID_KEY_APOSTROPHE  = 0x34,
    HID_KEY_GRAVE       = 0x35,
    HID_KEY_COMMA       = 0x36,
    HID_KEY_DOT         = 0x37,
    HID_KEY_SLASH       = 0x38,
    HID_KEY_CAPSLOCK    = 0x39,

    // Function keys
    HID_KEY_F1          = 0x3A,
    HID_KEY_F2          = 0x3B,
    HID_KEY_F3          = 0x3C,
    HID_KEY_F4          = 0x3D,
    HID_KEY_F5          = 0x3E,
    HID_KEY_F6          = 0x3F,
    HID_KEY_F7          = 0x40,
    HID_KEY_F8          = 0x41,
    HID_KEY_F9          = 0x42,
    HID_KEY_F10         = 0x43,
    HID_KEY_F11         = 0x44,
    HID_KEY_F12         = 0x45,
    HID_KEY_F13         = 0x68,
    HID_KEY_F14         = 0x69,
    HID_KEY_F15         = 0x6A,
    HID_KEY_F16         = 0x6B,
    HID_KEY_F17         = 0x6C,
    HID_KEY_F18         = 0x6D,
    HID_KEY_F19         = 0x6E,
    HID_KEY_F20         = 0x6F,
    HID_KEY_F21         = 0x70,
    HID_KEY_F22         = 0x71,
    HID_KEY_F23         = 0x72,
    HID_KEY_F24         = 0x73,

    // Navigation
    HID_KEY_SYSRQ       = 0x46, // also F13
    HID_KEY_SCROLLLOCK  = 0x47, // also F14
    HID_KEY_PAUSE       = 0x48, // also F15
    HID_KEY_INSERT      = 0x49, // also F16
    HID_KEY_HOME        = 0x4A, // also F17
    HID_KEY_PAGEUP      = 0x4B, // also F18
    HID_KEY_DELETE      = 0x4C, // also F19
    HID_KEY_END         = 0x4D, // also F20
    HID_KEY_PAGEDOWN    = 0x4E, // also F21
    HID_KEY_RIGHT       = 0x4F, // also F22
    HID_KEY_LEFT        = 0x50, // also F23
    HID_KEY_DOWN        = 0x51, // also F24
    HID_KEY_UP          = 0x52,

    // Keypad
    HID_KEY_KP_NUMLOCK  = 0x53,
    HID_KEY_KP_SLASH    = 0x54,
    HID_KEY_KP_ASTERISK = 0x55,
    HID_KEY_KP_MINUS    = 0x56,
    HID_KEY_KP_PLUS     = 0x57,
    HID_KEY_KP_ENTER    = 0x58,
    HID_KEY_KP_1        = 0x59,
    HID_KEY_KP_2        = 0x5A,
    HID_KEY_KP_3        = 0x5B,
    HID_KEY_KP_4        = 0x5C,
    HID_KEY_KP_5        = 0x5D,
    HID_KEY_KP_6        = 0x5E,
    HID_KEY_KP_7        = 0x5F,
    HID_KEY_KP_8        = 0x60,
    HID_KEY_KP_9        = 0x61,
    HID_KEY_KP_0        = 0x62,
    HID_KEY_KP_DOT      = 0x63,

    // Application / non-standard
    HID_KEY_APPLICATION = 0x65, // Context menu / Menu key
    HID_KEY_POWER       = 0x66,
    HID_KEY_KP_EQUAL    = 0x67,
    HID_KEY_F13_ALT     = 0x68,
    HID_KEY_F14_ALT     = 0x69,
    HID_KEY_F15_ALT     = 0x6A,
    HID_KEY_F16_ALT     = 0x6B,
    HID_KEY_F17_ALT     = 0x6C,
    HID_KEY_F18_ALT     = 0x6D,
    HID_KEY_F19_ALT     = 0x6E,
    HID_KEY_F20_ALT     = 0x6F,
    HID_KEY_F21_ALT     = 0x70,
    HID_KEY_F22_ALT     = 0x71,
    HID_KEY_F23_ALT     = 0x72,
    HID_KEY_F24_ALT     = 0x73,

    // Modifier keys (0xE0-0xE7: HID keyboard page modifier codes)
    HID_KEY_LCTRL       = 0xE0,
    HID_KEY_LSHIFT      = 0xE1,
    HID_KEY_LALT        = 0xE2,
    HID_KEY_LGUI        = 0xE3,
    HID_KEY_RCTRL       = 0xE4,
    HID_KEY_RSHIFT      = 0xE5,
    HID_KEY_RALT        = 0xE6,
    HID_KEY_RGUI        = 0xE7,

    // Media keys (usage page 0x0C, mapped as consumer control)
    HID_KEY_MEDIA_PLAYPAUSE = 0xE8,
    HID_KEY_MEDIA_STOP      = 0xE9,
    HID_KEY_MEDIA_PREV      = 0xEA,
    HID_KEY_MEDIA_NEXT      = 0xEB,
    HID_KEY_MEDIA_EJECT     = 0xEC,
    HID_KEY_MEDIA_VOL_UP    = 0xED,
    HID_KEY_MEDIA_VOL_DOWN  = 0xEE,
    HID_KEY_MEDIA_MUTE      = 0xEF,
    HID_KEY_MEDIA_WWW       = 0xF0,
    HID_KEY_MEDIA_BACK      = 0xF1,
    HID_KEY_MEDIA_FORWARD   = 0xF2,
    HID_KEY_MEDIA_STOP_ALT  = 0xF3,
    HID_KEY_MEDIA_SEARCH    = 0xF4,
    HID_KEY_MEDIA_RECORD    = 0xF5,
};

// Modifier masks (used in combo and keyboard report)
enum HidModifier : uint8_t {
    HID_MOD_NONE        = 0x00,
    HID_MOD_LCTRL       = 0x01,
    HID_MOD_LSHIFT      = 0x02,
    HID_MOD_LALT        = 0x04,
    HID_MOD_LGUI        = 0x08,  // Left Windows/Command
    HID_MOD_RCTRL       = 0x10,
    HID_MOD_RSHIFT      = 0x20,
    HID_MOD_RALT        = 0x40,
    HID_MOD_RGUI        = 0x80,  // Right Windows/Command
};

// Macro step types
enum MacroStepType : uint8_t {
    MACRO_KEY_DOWN  = 0x00,  // data = HID keycode
    MACRO_KEY_UP    = 0x01,  // data = HID keycode
    MACRO_DELAY     = 0x02,  // data = delay in 10ms units (0-255)
    MACRO_MOD_DOWN  = 0x03,  // data = modifier bitmask (HidModifier)
    MACRO_MOD_UP    = 0x04,  // data = modifier bitmask (HidModifier)
};

// Action types for a button
enum ActionType : uint8_t {
    ACTION_DISABLED = 0x00,
    ACTION_COMBO      = 0x01,    // 1–6 keycodes + modifiers
    ACTION_MACRO      = 0x02,
    ACTION_AUTO_CLICK = 0x03,
    ACTION_MEDIA      = 0x04,    // HID Consumer Control multimedia key
};

// HID Consumer Control usages used by CH9329.
// Values are the 32-bit CH9329 media-key codes, not raw HID usage IDs.
enum MultimediaKey : uint32_t {
    MEDIA_KEY_MEDIA        = 0x02000001,  // media player
    MEDIA_KEY_EXPLORER     = 0x02000002,  // file explorer / browser
    MEDIA_KEY_CALCULATOR   = 0x02000004,  // calculator
    MEDIA_KEY_COMPUTER     = 0x02000010,  // my computer
    MEDIA_KEY_EMAIL        = 0x02000100,  // mail
    MEDIA_KEY_SEARCH       = 0x02000200,
    MEDIA_KEY_HOME         = 0x02000800,
    MEDIA_KEY_BACK         = 0x02001000,
    MEDIA_KEY_FORWARD      = 0x02002000,
    MEDIA_KEY_STOP         = 0x02004000,
    MEDIA_KEY_REFRESH      = 0x02008000,
    MEDIA_KEY_VOLUME_UP    = 0x02010000,
    MEDIA_KEY_VOLUME_DOWN  = 0x02020000,
    MEDIA_KEY_MUTE         = 0x02040000,
    MEDIA_KEY_PLAY_PAUSE   = 0x02080000,
    MEDIA_KEY_NEXT_TRACK   = 0x02100000,
    MEDIA_KEY_PREV_TRACK   = 0x02200000,
    MEDIA_KEY_CD_STOP      = 0x02400000,
    MEDIA_KEY_EJECT        = 0x02800000,
    MEDIA_KEY_RECORD       = 0x02000040,
};

// A single macro step
struct MacroStep {
    MacroStepType type = MACRO_KEY_DOWN;
    uint8_t keycode = 0;

    // For MACRO_DELAY: keycode holds delay value in 10ms units
    // For MACRO_KEY_DOWN/UP: keycode is the HID usage ID
};

// Auto-click types
enum AutoClickType : uint8_t {
    AUTO_CLICK_MOUSE = 0x00,  // simulate mouse click
    AUTO_CLICK_KEY   = 0x01,  // simulate keyboard key press
};

// Mouse buttons for auto-click mouse type (bitwise, same as USB HID mouse report)
enum AutoClickMouseButton : uint8_t {
    MOUSE_BTN_LEFT   = 0x01,
    MOUSE_BTN_RIGHT  = 0x02,
    MOUSE_BTN_MIDDLE = 0x04,
};

// Auto-click: count=0 means infinite
constexpr uint8_t INFINITE_CLICKS = 0;

// Max keycodes in a combo
constexpr int MAX_COMBO_KEYS = 6;

// Category layout: 3 types × 10 each = 30 buttons
constexpr int BUTTONS_PER_CATEGORY = 10;
constexpr int CATEGORY_COUNT       = 3;
constexpr int TOTAL_BUTTONS        = CATEGORY_COUNT * BUTTONS_PER_CATEGORY;

// Button ID ranges
constexpr int COMBO_ID_START       = 0;
constexpr int MACRO_ID_START       = 10;
constexpr int AUTO_CLICK_ID_START  = 20;

// Get fixed type for a button ID
inline ActionType fixedTypeForId(uint8_t id) {
    if (id < MACRO_ID_START)      return ACTION_COMBO;
    if (id < AUTO_CLICK_ID_START) return ACTION_MACRO;
    return ACTION_AUTO_CLICK;
}

// Full action configuration for one button
struct KeyAction {
    uint8_t buttonId = 0;
    ActionType actionType = ACTION_COMBO;  // fixed by buttonId
    bool enabled = false;                  // read-only: determined by hardware

    // For COMBO (1–6 keycodes + optional modifiers)
    uint8_t modifierMask = 0;
    uint8_t comboKeyCount = 0;             // 1–6
    uint8_t comboKeycodes[MAX_COMBO_KEYS] = {};

    // For MACRO
    QList<MacroStep> macroSteps;

    // For MEDIA (HID Consumer Control)
    uint32_t mediaKeyCode = 0;

    // For AUTO_CLICK
    AutoClickType autoClickType = AUTO_CLICK_MOUSE;
    uint8_t autoClickCount = 1;
    uint16_t autoClickIntervalMs = 100;
    uint8_t autoClickKeycode = 0;  // used when type == AUTO_CLICK_KEY

    // For AUTO_CLICK mouse type with position
    uint8_t autoClickMouseButton = MOUSE_BTN_LEFT;  // mouse button
    uint16_t autoClickTargetX = 0;      // X in 4096 absolute coordinate space
    uint16_t autoClickTargetY = 0;      // Y in 4096 absolute coordinate space
    uint8_t autoClickScrollValue = 0;   // scroll wheel value

    // Utility
    QString description() const;
    bool isValid() const;
    bool isInfiniteClick() const { return actionType == ACTION_AUTO_CLICK && autoClickCount == 0; }
};

Q_DECLARE_METATYPE(KeyAction)

// Helper: lookup table for HID keycode → display name
struct KeyNameEntry {
    uint8_t code;
    const char *name;
};
extern const KeyNameEntry KEY_NAMES[];
extern const size_t KEY_NAME_COUNT;

// Helper functions
const char* keycodeToName(uint8_t code);

// Category names / group label helpers
const char* categoryNameForId(uint8_t buttonId);
int localIndexForId(uint8_t buttonId);
uint8_t nameToKeycode(const QString &name);
const char* modifierToName(HidModifier mod);
HidModifier nameToModifier(const QString &name);
QString describeKey(uint8_t keycode);
QString multimediaKeyName(uint32_t code);

// Modifier mask helpers
QString describeModifierMask(uint8_t mask);
uint8_t modifierMaskFromCheckboxes(bool lctrl, bool lshift, bool lalt, bool lgui,
                                   bool rctrl, bool rshift, bool ralt, bool rgui);

// ============================================================
// Device mode & status
// ============================================================
enum DeviceMode : uint8_t {
    MODE_OFFICE       = 0x00,
    MODE_GAMING       = 0x01,
    MODE_SETTINGS     = 0x02,
    MODE_KEEP_AWAKE   = 0x03,
    MODE_AUTO_CLICK   = 0x04,
};

// Working environments (each corresponds to a bit position in the bitmask)
// Note: 三角洲行动 and 吃鸡 moved to GameEnv (separate bitmask)
enum OfficeEnv : uint8_t {
    OFFICE_GENERAL       = 0,
    OFFICE_LCEDA         = 1,
    OFFICE_SLIDES        = 2,
    OFFICE_DOCUMENTS     = 3,
    OFFICE_SPREADSHEETS  = 4,
    OFFICE_CODE_EDIT     = 5,
    OFFICE_PHOTO_EDIT    = 6,
    OFFICE_3D_MODELING   = 7,
    OFFICE_BROWSER       = 8,
    OFFICE_ENV_COUNT     = 9,
};

// Game environments (separate 32-bit bitmask, mutually exclusive single-select UX)
enum GameEnv : uint8_t {
    GAME_NONE         = 0xFF, // sentinel: no game env active
    GAME_DELTA_FORCE  = 0,    // 三角洲行动
    GAME_PUBG         = 1,    // 吃鸡
    GAME_COUNT        = 2,
};

// Sub-states for auto-click mode (mutually exclusive)
enum AutoClickSub : uint8_t {
    CLICK_PROFILE_1 = 0x01,
    CLICK_PROFILE_2 = 0x02,
    CLICK_PROFILE_3 = 0x03,
    CLICK_PROFILE_4 = 0x04,
    CLICK_PROFILE_5 = 0x05,
    CLICK_PROFILE_6 = 0x06,
    CLICK_PROFILE_7 = 0x07,
    CLICK_PROFILE_8 = 0x08,
    CLICK_PROFILE_9 = 0x09,
    CLICK_PROFILE_10 = 0x0A,
};

struct DeviceStatus {
    DeviceMode mode = MODE_OFFICE;
    uint32_t officeBitmask = 0;           // bitmask for office environments (bit index = OfficeEnv)
    uint32_t gameBitmask = 0;             // bitmask for game environments (bit index = GameEnv)
    uint8_t autoClickProfile = 1;          // profile ID 1-10 for auto-click mode

    // Helpers
    bool isOfficeEnvActive(OfficeEnv env) const;
    void setOfficeEnvs(uint16_t mask);
    uint16_t officeEnvMask() const;
    bool isGameEnvActive(GameEnv env) const;
    void setGameBitmask(uint32_t mask);
    uint32_t gameEnvMask() const;
    AutoClickSub autoClickSub() const;
    void setAutoClickSub(AutoClickSub profile);
    QString description() const;
};

// Name helpers
const char* deviceModeName(DeviceMode mode);
const char* officeEnvName(OfficeEnv env);
const char* gameEnvName(GameEnv env);

#endif // KEYACTION_H
