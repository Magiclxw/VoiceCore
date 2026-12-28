#include "keyaction.h"
#include "envconfig.h"

#include <QMap>

// ============================================================
// HID Keycode to Display Name Mapping (USB usage page 0x07)
// ============================================================
const KeyNameEntry KEY_NAMES[] = {
    { HID_KEY_NONE,            "None" },
    { HID_KEY_A,               "A" },
    { HID_KEY_B,               "B" },
    { HID_KEY_C,               "C" },
    { HID_KEY_D,               "D" },
    { HID_KEY_E,               "E" },
    { HID_KEY_F,               "F" },
    { HID_KEY_G,               "G" },
    { HID_KEY_H,               "H" },
    { HID_KEY_I,               "I" },
    { HID_KEY_J,               "J" },
    { HID_KEY_K,               "K" },
    { HID_KEY_L,               "L" },
    { HID_KEY_M,               "M" },
    { HID_KEY_N,               "N" },
    { HID_KEY_O,               "O" },
    { HID_KEY_P,               "P" },
    { HID_KEY_Q,               "Q" },
    { HID_KEY_R,               "R" },
    { HID_KEY_S,               "S" },
    { HID_KEY_T,               "T" },
    { HID_KEY_U,               "U" },
    { HID_KEY_V,               "V" },
    { HID_KEY_W,               "W" },
    { HID_KEY_X,               "X" },
    { HID_KEY_Y,               "Y" },
    { HID_KEY_Z,               "Z" },
    { HID_KEY_1,               "1" },
    { HID_KEY_2,               "2" },
    { HID_KEY_3,               "3" },
    { HID_KEY_4,               "4" },
    { HID_KEY_5,               "5" },
    { HID_KEY_6,               "6" },
    { HID_KEY_7,               "7" },
    { HID_KEY_8,               "8" },
    { HID_KEY_9,               "9" },
    { HID_KEY_0,               "0" },
    { HID_KEY_ENTER,           "Enter" },
    { HID_KEY_ESCAPE,          "Escape" },
    { HID_KEY_BACKSPACE,       "Backspace" },
    { HID_KEY_TAB,             "Tab" },
    { HID_KEY_SPACE,           "Space" },
    { HID_KEY_MINUS,           "-" },
    { HID_KEY_EQUAL,           "=" },
    { HID_KEY_LEFTBRACE,       "[" },
    { HID_KEY_RIGHTBRACE,      "]" },
    { HID_KEY_BACKSLASH,       "\\" },
    { HID_KEY_HASHTILDE,       "#" },
    { HID_KEY_SEMICOLON,       ";" },
    { HID_KEY_APOSTROPHE,      "'" },
    { HID_KEY_GRAVE,           "`" },
    { HID_KEY_COMMA,           "," },
    { HID_KEY_DOT,             "." },
    { HID_KEY_SLASH,           "/" },
    { HID_KEY_CAPSLOCK,        "CapsLock" },
    { HID_KEY_F1,              "F1" },
    { HID_KEY_F2,              "F2" },
    { HID_KEY_F3,              "F3" },
    { HID_KEY_F4,              "F4" },
    { HID_KEY_F5,              "F5" },
    { HID_KEY_F6,              "F6" },
    { HID_KEY_F7,              "F7" },
    { HID_KEY_F8,              "F8" },
    { HID_KEY_F9,              "F9" },
    { HID_KEY_F10,             "F10" },
    { HID_KEY_F11,             "F11" },
    { HID_KEY_F12,             "F12" },
    { HID_KEY_F13,             "F13" },
    { HID_KEY_F14,             "F14" },
    { HID_KEY_F15,             "F15" },
    { HID_KEY_F16,             "F16" },
    { HID_KEY_F17,             "F17" },
    { HID_KEY_F18,             "F18" },
    { HID_KEY_F19,             "F19" },
    { HID_KEY_F20,             "F20" },
    { HID_KEY_F21,             "F21" },
    { HID_KEY_F22,             "F22" },
    { HID_KEY_F23,             "F23" },
    { HID_KEY_F24,             "F24" },
    { HID_KEY_SYSRQ,           "PrintScreen" },
    { HID_KEY_SCROLLLOCK,      "ScrollLock" },
    { HID_KEY_PAUSE,           "Pause" },
    { HID_KEY_INSERT,          "Insert" },
    { HID_KEY_HOME,            "Home" },
    { HID_KEY_PAGEUP,          "PageUp" },
    { HID_KEY_DELETE,          "Delete" },
    { HID_KEY_END,             "End" },
    { HID_KEY_PAGEDOWN,        "PageDown" },
    { HID_KEY_RIGHT,           "右箭头" },
    { HID_KEY_LEFT,            "左箭头" },
    { HID_KEY_DOWN,            "下箭头" },
    { HID_KEY_UP,              "上箭头" },
    { HID_KEY_KP_NUMLOCK,      "NumLock" },
    { HID_KEY_KP_SLASH,        "KP /" },
    { HID_KEY_KP_ASTERISK,     "KP *" },
    { HID_KEY_KP_MINUS,        "KP -" },
    { HID_KEY_KP_PLUS,         "KP +" },
    { HID_KEY_KP_ENTER,        "KP Enter" },
    { HID_KEY_KP_1,            "KP 1" },
    { HID_KEY_KP_2,            "KP 2" },
    { HID_KEY_KP_3,            "KP 3" },
    { HID_KEY_KP_4,            "KP 4" },
    { HID_KEY_KP_5,            "KP 5" },
    { HID_KEY_KP_6,            "KP 6" },
    { HID_KEY_KP_7,            "KP 7" },
    { HID_KEY_KP_8,            "KP 8" },
    { HID_KEY_KP_9,            "KP 9" },
    { HID_KEY_KP_0,            "KP 0" },
    { HID_KEY_KP_DOT,          "KP ." },
    // Modifier keys
    { HID_KEY_LCTRL,           "Left Ctrl" },
    { HID_KEY_LSHIFT,          "Left Shift" },
    { HID_KEY_LALT,            "Left Alt" },
    { HID_KEY_LGUI,            "Left Win" },
    { HID_KEY_RCTRL,           "Right Ctrl" },
    { HID_KEY_RSHIFT,          "Right Shift" },
    { HID_KEY_RALT,            "Right Alt" },
    { HID_KEY_RGUI,            "Right Win" },

    // Application / non-standard
    { HID_KEY_APPLICATION,     "Menu" },
    { HID_KEY_POWER,           "Power" },

    // Media keys
    { HID_KEY_MEDIA_PLAYPAUSE, "Play/Pause" },
    { HID_KEY_MEDIA_STOP,      "Stop" },
    { HID_KEY_MEDIA_PREV,      "Prev Track" },
    { HID_KEY_MEDIA_NEXT,      "Next Track" },
    { HID_KEY_MEDIA_EJECT,     "Eject" },
    { HID_KEY_MEDIA_VOL_UP,    "Vol+" },
    { HID_KEY_MEDIA_VOL_DOWN,  "Vol-" },
    { HID_KEY_MEDIA_MUTE,      "Mute" },
    { HID_KEY_MEDIA_WWW,       "WWW" },
    { HID_KEY_MEDIA_BACK,      "Back" },
    { HID_KEY_MEDIA_FORWARD,   "Forward" },
    { HID_KEY_MEDIA_SEARCH,    "Search" },
    { HID_KEY_MEDIA_RECORD,    "Record" },
};

const size_t KEY_NAME_COUNT = sizeof(KEY_NAMES) / sizeof(KEY_NAMES[0]);

// ============================================================
// Helper Functions
// ============================================================
const char* keycodeToName(uint8_t code)
{
    for (size_t i = 0; i < KEY_NAME_COUNT; ++i) {
        if (KEY_NAMES[i].code == code)
            return KEY_NAMES[i].name;
    }
    return nullptr;
}

uint8_t nameToKeycode(const QString &name)
{
    for (size_t i = 0; i < KEY_NAME_COUNT; ++i) {
        if (QString::fromUtf8(KEY_NAMES[i].name) == name)
            return KEY_NAMES[i].code;
    }
    return HID_KEY_NONE;
}

const char* modifierToName(HidModifier mod)
{
    switch (mod) {
    case HID_MOD_LCTRL:  return "Left Ctrl";
    case HID_MOD_LSHIFT: return "Left Shift";
    case HID_MOD_LALT:   return "Left Alt";
    case HID_MOD_LGUI:   return "Left Win";
    case HID_MOD_RCTRL:  return "Right Ctrl";
    case HID_MOD_RSHIFT: return "Right Shift";
    case HID_MOD_RALT:   return "Right Alt";
    case HID_MOD_RGUI:   return "Right Win";
    default:             return nullptr;
    }
}

HidModifier nameToModifier(const QString &name)
{
    if (name == "Left Ctrl")  return HID_MOD_LCTRL;
    if (name == "Left Shift") return HID_MOD_LSHIFT;
    if (name == "Left Alt")   return HID_MOD_LALT;
    if (name == "Left Win")   return HID_MOD_LGUI;
    if (name == "Right Ctrl") return HID_MOD_RCTRL;
    if (name == "Right Shift")return HID_MOD_RSHIFT;
    if (name == "Right Alt")  return HID_MOD_RALT;
    if (name == "Right Win")  return HID_MOD_RGUI;
    return HID_MOD_NONE;
}

QString describeKey(uint8_t keycode)
{
    const char *name = keycodeToName(keycode);
    if (name)
        return QString::fromUtf8(name);
    if (keycode >= 0x04 && keycode <= 0x1D)
        return QString("Key(0x%1)").arg(keycode, 2, 16, QChar('0'));
    return QString("0x%1").arg(keycode, 2, 16, QChar('0'));
}

// ============================================================
// Modifier mask helpers
// ============================================================
QString describeModifierMask(uint8_t mask)
{
    if (mask == HID_MOD_NONE)
        return QStringLiteral("无");
    QStringList parts;
    if (mask & HID_MOD_LCTRL)  parts << QStringLiteral("LCtrl");
    if (mask & HID_MOD_LSHIFT) parts << QStringLiteral("LShift");
    if (mask & HID_MOD_LALT)   parts << QStringLiteral("LAlt");
    if (mask & HID_MOD_LGUI)   parts << QStringLiteral("LWin");
    if (mask & HID_MOD_RCTRL)  parts << QStringLiteral("RCtrl");
    if (mask & HID_MOD_RSHIFT) parts << QStringLiteral("RShift");
    if (mask & HID_MOD_RALT)   parts << QStringLiteral("RAlt");
    if (mask & HID_MOD_RGUI)   parts << QStringLiteral("RWin");
    return parts.join("+");
}

uint8_t modifierMaskFromCheckboxes(bool lctrl, bool lshift, bool lalt, bool lgui,
                                    bool rctrl, bool rshift, bool ralt, bool rgui)
{
    uint8_t mask = 0;
    if (lctrl)  mask |= HID_MOD_LCTRL;
    if (lshift) mask |= HID_MOD_LSHIFT;
    if (lalt)   mask |= HID_MOD_LALT;
    if (lgui)   mask |= HID_MOD_LGUI;
    if (rctrl)  mask |= HID_MOD_RCTRL;
    if (rshift) mask |= HID_MOD_RSHIFT;
    if (ralt)   mask |= HID_MOD_RALT;
    if (rgui)   mask |= HID_MOD_RGUI;
    return mask;
}


// ============================================================
// Category helpers
// ============================================================
const char* categoryNameForId(uint8_t buttonId)
{
    if (buttonId < MACRO_ID_START)      return "组合键";
    if (buttonId < AUTO_CLICK_ID_START) return "宏";
    return "自动点击";
}

int localIndexForId(uint8_t buttonId)
{
    return buttonId % BUTTONS_PER_CATEGORY;
}

// ============================================================
// KeyAction members
// ============================================================
QString multimediaKeyName(uint32_t code)
{
    switch (code) {
    case MEDIA_KEY_MEDIA:       return QStringLiteral("媒体播放器");
    case MEDIA_KEY_EXPLORER:    return QStringLiteral("文件资源管理器");
    case MEDIA_KEY_CALCULATOR:  return QStringLiteral("打开计算器");
    case MEDIA_KEY_COMPUTER:    return QStringLiteral("我的电脑");
    case MEDIA_KEY_EMAIL:       return QStringLiteral("打开邮箱");
    case MEDIA_KEY_SEARCH:      return QStringLiteral("搜索");
    case MEDIA_KEY_HOME:        return QStringLiteral("浏览器主页");
    case MEDIA_KEY_BACK:        return QStringLiteral("浏览器后退");
    case MEDIA_KEY_FORWARD:     return QStringLiteral("浏览器前进");
    case MEDIA_KEY_STOP:        return QStringLiteral("浏览器停止");
    case MEDIA_KEY_REFRESH:     return QStringLiteral("刷新");
    case MEDIA_KEY_VOLUME_UP:   return QStringLiteral("音量+");
    case MEDIA_KEY_VOLUME_DOWN: return QStringLiteral("音量-");
    case MEDIA_KEY_MUTE:        return QStringLiteral("静音");
    case MEDIA_KEY_PLAY_PAUSE:  return QStringLiteral("播放/暂停");
    case MEDIA_KEY_NEXT_TRACK:  return QStringLiteral("下一曲");
    case MEDIA_KEY_PREV_TRACK:  return QStringLiteral("上一曲");
    case MEDIA_KEY_CD_STOP:     return QStringLiteral("停止播放");
    case MEDIA_KEY_EJECT:       return QStringLiteral("弹出");
    case MEDIA_KEY_RECORD:      return QStringLiteral("录音");
    default:                    return QStringLiteral("多媒体键");
    }
}

QString KeyAction::description() const
{
    switch (actionType) {
    case ACTION_COMBO: {
        QStringList parts;
        if (modifierMask) {
            if (modifierMask & HID_MOD_LCTRL)  parts << "LCtrl";
            if (modifierMask & HID_MOD_LSHIFT) parts << "LShift";
            if (modifierMask & HID_MOD_LALT)   parts << "LAlt";
            if (modifierMask & HID_MOD_LGUI)   parts << "LWin";
            if (modifierMask & HID_MOD_RCTRL)  parts << "RCtrl";
            if (modifierMask & HID_MOD_RSHIFT) parts << "RShift";
            if (modifierMask & HID_MOD_RALT)   parts << "RAlt";
            if (modifierMask & HID_MOD_RGUI)   parts << "RWin";
        }
        for (int i = 0; i < comboKeyCount && i < MAX_COMBO_KEYS; ++i) {
            QString name = QString::fromUtf8(keycodeToName(comboKeycodes[i]));
            if (!name.isEmpty())
                parts << name;
        }
        if (parts.isEmpty())
            return QStringLiteral("空");
        return parts.join("+");
    }

    case ACTION_MEDIA:
        return multimediaKeyName(mediaKeyCode);

    case ACTION_MACRO: {
        if (macroSteps.isEmpty())
            return QStringLiteral("空");
        QStringList preview;
        int showCount = qMin(macroSteps.size(), 4);
        for (int i = 0; i < showCount; ++i) {
            const auto &s = macroSteps[i];
            switch (s.type) {
            case MACRO_KEY_DOWN:
                preview << QStringLiteral("↓%1").arg(describeKey(s.keycode));
                break;
            case MACRO_KEY_UP:
                preview << QStringLiteral("↑%1").arg(describeKey(s.keycode));
                break;
            case MACRO_DELAY:
                preview << QStringLiteral("延时%1ms").arg(s.keycode * 10);
                break;
            case MACRO_MOD_DOWN:
                preview << QStringLiteral("↓[%1]").arg(describeModifierMask(s.keycode));
                break;
            case MACRO_MOD_UP:
                preview << QStringLiteral("↑[%1]").arg(describeModifierMask(s.keycode));
                break;
            }
        }
        QString text = preview.join(", ");
        if (macroSteps.size() > showCount)
            text += QStringLiteral("...");
        return QStringLiteral("%1 步: %2").arg(macroSteps.size()).arg(text);
    }

    case ACTION_AUTO_CLICK: {
        if (autoClickType == AUTO_CLICK_KEY) {
            QString countStr = isInfiniteClick()
                ? QStringLiteral("无限")
                : QStringLiteral("%1次").arg(autoClickCount);
            int sec = autoClickIntervalMs / 1000;
            int ms = autoClickIntervalMs % 1000;
            if (sec > 0)
                return QStringLiteral("按键%1 %2, 间隔%3.%4s")
                    .arg(QString::fromUtf8(keycodeToName(autoClickKeycode)),
                         countStr).arg(sec).arg(ms / 100, 1, 10, QChar('0'));
            return QStringLiteral("按键%1 %2, 间隔%3ms")
                .arg(QString::fromUtf8(keycodeToName(autoClickKeycode)),
                     countStr).arg(autoClickIntervalMs);
        } else {
            // Mouse type
            QString btnStr;
            switch (autoClickMouseButton) {
            case MOUSE_BTN_LEFT:   btnStr = QStringLiteral("左键"); break;
            case MOUSE_BTN_RIGHT:  btnStr = QStringLiteral("右键"); break;
            case MOUSE_BTN_MIDDLE: btnStr = QStringLiteral("中键"); break;
            default:               btnStr = QStringLiteral("按键%1").arg(autoClickMouseButton); break;
            }
            QString countStr = isInfiniteClick()
                ? QStringLiteral("无限")
                : QStringLiteral("%1次").arg(autoClickCount);
            QString posStr = (autoClickTargetX == 0 && autoClickTargetY == 0)
                ? QString()
                : QStringLiteral(" @(%1,%2)").arg(autoClickTargetX).arg(autoClickTargetY);
            int sec = autoClickIntervalMs / 1000;
            int ms = autoClickIntervalMs % 1000;
            QString scrollStr = (autoClickScrollValue != 0)
                ? QStringLiteral(" 滚轮%1").arg(autoClickScrollValue)
                : QString();
            if (sec > 0)
                return QStringLiteral("鼠标%1%2%3, 间隔%4.%5s")
                    .arg(btnStr, posStr, scrollStr).arg(sec).arg(ms / 100, 1, 10, QChar('0'));
            return QStringLiteral("鼠标%1%2%3 %4, 间隔%5ms")
                .arg(btnStr, posStr, scrollStr, countStr).arg(autoClickIntervalMs);
        }
    }

    default:
        return QStringLiteral("未知");
    }
}

// ============================================================
// Device Mode / Status
// ============================================================
const char* deviceModeName(DeviceMode mode)
{
    switch (mode) {
    case MODE_OFFICE:      return "办公模式";
    case MODE_GAMING:      return "游戏模式";
    case MODE_SETTINGS:    return "设置模式";
    case MODE_KEEP_AWAKE:  return "保持唤醒";
    case MODE_AUTO_CLICK:  return "自动点击";
    default:               return "未知";
    }
}

const char* officeEnvName(OfficeEnv env)
{
    int id = static_cast<int>(env);
    QString name = EnvConfig::officeEnvName(id);
    if (name.isEmpty()) {
        // Fall back to a numeric label so it's never blank
        return nullptr;
    }
    // Cache the UTF-8 byte array so the returned pointer stays valid
    static QMap<int, QByteArray> s_cache;
    if (!s_cache.contains(id))
        s_cache[id] = name.toUtf8();
    return s_cache[id].constData();
}

const char* gameEnvName(GameEnv env)
{
    int id = static_cast<int>(env);
    QString name = EnvConfig::gameEnvName(id);
    if (name.isEmpty())
        return nullptr;
    static QMap<int, QByteArray> s_cache;
    if (!s_cache.contains(id))
        s_cache[id] = name.toUtf8();
    return s_cache[id].constData();
}

bool DeviceStatus::isOfficeEnvActive(OfficeEnv env) const
{
    if (mode != MODE_OFFICE) return false;
    return (officeBitmask & (1ULL << static_cast<int>(env))) != 0;
}

void DeviceStatus::setOfficeEnvs(uint16_t mask)
{
    mode = MODE_OFFICE;
    officeBitmask = mask;
    gameBitmask = 0;
}

uint16_t DeviceStatus::officeEnvMask() const
{
    return officeBitmask;
}

bool DeviceStatus::isGameEnvActive(GameEnv env) const
{
    if (mode != MODE_GAMING) return false;
    return (gameBitmask & (1ULL << static_cast<int>(env))) != 0;
}

void DeviceStatus::setGameBitmask(uint32_t mask)
{
    mode = MODE_GAMING;
    gameBitmask = mask;
    officeBitmask = 0;
}

uint32_t DeviceStatus::gameEnvMask() const
{
    return gameBitmask;
}

AutoClickSub DeviceStatus::autoClickSub() const
{
    if (mode != MODE_AUTO_CLICK)
        return CLICK_PROFILE_1;
    return static_cast<AutoClickSub>(autoClickProfile);
}

void DeviceStatus::setAutoClickSub(AutoClickSub profile)
{
    mode = MODE_AUTO_CLICK;
    autoClickProfile = static_cast<uint8_t>(profile);
}

QString DeviceStatus::description() const
{
    QString desc = QString::fromUtf8(deviceModeName(mode));
    if (mode == MODE_OFFICE && officeBitmask > 0) {
        QStringList envs;
        const auto &envList = EnvConfig::officeEnvs();
        for (const EnvEntry &entry : envList) {
            if (officeBitmask & (1ULL << entry.id)) {
                envs << entry.name;
            }
        }
        if (!envs.isEmpty())
            desc += QStringLiteral(" [%1]").arg(envs.join(", "));
    } else if (mode == MODE_GAMING && gameBitmask > 0) {
        QStringList envs;
        const auto &envList = EnvConfig::gameEnvs();
        for (const EnvEntry &entry : envList) {
            if (gameBitmask & (1ULL << entry.id)) {
                envs << entry.name;
            }
        }
        if (!envs.isEmpty())
            desc += QStringLiteral(" [%1]").arg(envs.join(", "));
    } else if (mode == MODE_AUTO_CLICK) {
        desc += QStringLiteral(" #%1").arg(autoClickProfile);
    }
    return desc;
}

bool KeyAction::isValid() const
{
    if (!enabled)
        return false;
    switch (actionType) {
    case ACTION_DISABLED:
        return true;
    case ACTION_COMBO:
        return comboKeyCount > 0;
    case ACTION_MACRO:
        return !macroSteps.isEmpty();
    case ACTION_MEDIA:
        return mediaKeyCode != 0;
    case ACTION_AUTO_CLICK:
        return true;
    default:
        return false;
    }
}
