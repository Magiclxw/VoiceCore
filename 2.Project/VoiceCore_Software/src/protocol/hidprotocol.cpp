#include "hidprotocol.h"

#include <QDebug>

// ============================================================
// FrameBuilder
// ============================================================
QByteArray FrameBuilder::buildFrame(uint8_t type, const QByteArray &data)
{
    QByteArray frame;
    frame.reserve(2 + data.size());

    frame.append(static_cast<char>(type));
    frame.append(static_cast<char>(static_cast<uint8_t>(data.size())));
    frame.append(data);

    return frame;
}

QByteArray FrameBuilder::buildSetCombo(uint8_t buttonId, uint8_t modifierMask,
                                       const uint8_t keycodes[], int keyCount)
{
    QByteArray data;
    data.append(static_cast<char>(buttonId));
    data.append(static_cast<char>(modifierMask));
    // Always send exactly MAX_COMBO_KEYS (6) keycode bytes; 0x00 = unused
    for (int i = 0; i < MAX_COMBO_KEYS; ++i) {
        uint8_t code = (i < keyCount) ? keycodes[i] : 0x00;
        data.append(static_cast<char>(code));
    }
    return buildFrame(CMD_SET_COMBO, data);
}

QByteArray FrameBuilder::buildSetMacro(uint8_t buttonId, const QList<MacroStep> &steps)
{
    QByteArray data;
    data.append(static_cast<char>(buttonId));
    int count = qMin(steps.size(), MAX_MACRO_STEPS);
    data.append(static_cast<char>(static_cast<uint8_t>(count)));
    for (int i = 0; i < count; ++i) {
        data.append(static_cast<char>(static_cast<uint8_t>(steps[i].type)));
        data.append(static_cast<char>(steps[i].keycode));
    }
    return buildFrame(CMD_SET_MACRO, data);
}

QByteArray FrameBuilder::buildSetAutoClick(uint8_t buttonId, uint8_t autoClickType,
                                            uint8_t clickCount, uint8_t interval10ms,
                                            uint8_t keycode,
                                            uint8_t mouseButton,
                                            uint16_t targetX, uint16_t targetY,
                                            uint8_t scrollValue)
{
    QByteArray data;
    data.append(static_cast<char>(buttonId));
    data.append(static_cast<char>(autoClickType));
    data.append(static_cast<char>(clickCount));
    data.append(static_cast<char>(interval10ms));

    if (autoClickType == 0x00) {
        // Mouse type: keycode byte reused as mouse_button, + X(2) + Y(2) + scroll(1)
        data.append(static_cast<char>(mouseButton));
        data.append(static_cast<char>(static_cast<uint8_t>(targetX & 0xFF)));           // X low
        data.append(static_cast<char>(static_cast<uint8_t>((targetX >> 8) & 0xFF)));    // X high
        data.append(static_cast<char>(static_cast<uint8_t>(targetY & 0xFF)));           // Y low
        data.append(static_cast<char>(static_cast<uint8_t>((targetY >> 8) & 0xFF)));    // Y high
        data.append(static_cast<char>(scrollValue));
    } else {
        // Key type: original format
        data.append(static_cast<char>(keycode));
    }

    return buildFrame(CMD_SET_AUTOCLICK, data);
}

QByteArray FrameBuilder::buildSave()     { return buildFrame(CMD_SAVE); }
QByteArray FrameBuilder::buildReset()    { return buildFrame(CMD_RESET); }
QByteArray FrameBuilder::buildGetStatus(){ return buildFrame(CMD_GET_STATUS); }

bool FrameBuilder::parseSingleButtonConfig(const QByteArray &payload, KeyAction &action)
{
    // Format: [type:1] [index:1] [type-specific data...]
    // type 字节已包含按键类型信息，无需 action_type �?flags
    if (payload.size() < 2)
        return false;

    int pos = 0;
    uint8_t type  = static_cast<uint8_t>(payload[pos++]);  // 0=combo, 1=macro, 2=autoclick
    uint8_t index = static_cast<uint8_t>(payload[pos++]);  // 0~9
    action.buttonId   = static_cast<uint8_t>(type * BUTTONS_PER_CATEGORY + index);
    action.actionType = fixedTypeForId(action.buttonId);
    action.enabled    = true;  // 硬件决定启用与否，主机不做限�?

    // Reset variable-length fields
    action.modifierMask = 0;
    action.comboKeyCount = 0;
    for (int k = 0; k < MAX_COMBO_KEYS; ++k)
        action.comboKeycodes[k] = 0;
    action.macroSteps.clear();
    action.autoClickType = AUTO_CLICK_MOUSE;
    action.autoClickCount = 1;
    action.autoClickIntervalMs = 100;
    action.autoClickKeycode = 0;

    // type 直接决定了该按键的动作类�?
    switch (type) {
    case 0: {  // 组合�?
        if (pos + 7 > payload.size()) return false;
        action.modifierMask = static_cast<uint8_t>(payload[pos++]);
        action.comboKeyCount = 0;
        for (int k = 0; k < MAX_COMBO_KEYS; ++k) {
            uint8_t code = static_cast<uint8_t>(payload[pos++]);
            action.comboKeycodes[k] = code;
            if (code != 0x00)
                action.comboKeyCount = k + 1;
        }
        break;
    }
    case 1: {  // �?
        if (pos + 1 > payload.size()) return false;
        int stepCount = static_cast<uint8_t>(payload[pos++]);
        for (int s = 0; s < stepCount && pos + 1 < payload.size(); ++s) {
            MacroStep step;
            step.type    = static_cast<MacroStepType>(static_cast<uint8_t>(payload[pos++]));
            step.keycode = static_cast<uint8_t>(payload[pos++]);
            action.macroSteps.append(step);
        }
        break;
    }
    case 2: {  // 自动点击
        if (pos + 4 > payload.size()) return false;
        action.autoClickType = static_cast<AutoClickType>(static_cast<uint8_t>(payload[pos++]));
        action.autoClickCount = static_cast<uint8_t>(payload[pos++]);
        action.autoClickIntervalMs = static_cast<uint8_t>(payload[pos++]) * 10;

        if (action.autoClickType == AUTO_CLICK_MOUSE && payload.size() >= pos + 6) {
            // Extended mouse format with position data
            action.autoClickMouseButton = static_cast<uint8_t>(payload[pos++]);
            uint8_t xl = static_cast<uint8_t>(payload[pos++]);
            uint8_t xh = static_cast<uint8_t>(payload[pos++]);
            uint8_t yl = static_cast<uint8_t>(payload[pos++]);
            uint8_t yh = static_cast<uint8_t>(payload[pos++]);
            action.autoClickTargetX = static_cast<uint16_t>(xl) | (static_cast<uint16_t>(xh) << 8);
            action.autoClickTargetY = static_cast<uint16_t>(yl) | (static_cast<uint16_t>(yh) << 8);
            action.autoClickScrollValue = static_cast<uint8_t>(payload[pos++]);
        } else if (action.autoClickType == AUTO_CLICK_KEY) {
            action.autoClickKeycode = static_cast<uint8_t>(payload[pos++]);
        } else {
            // Legacy mouse format (no position data), just skip the keycode byte
            if (pos < payload.size())
                pos++;
        }
        break;
    }
    default:
        return false;
    }

    return true;
}

QByteArray FrameBuilder::buildGetSupportedTags()
{
    return buildFrame(CMD_GET_SUPPORTED_TAGS);
}

QList<uint16_t> FrameBuilder::parseSupportedTags(const QByteArray &payload)
{
    // Format: [tag0:2 LE] [tag1:2 LE] ... [tagN:2 LE]
    // No count prefix �?max ~25 items per packet (50 bytes payload)
    QList<uint16_t> tags;
    int itemCount = payload.size() / 2;
    // Cap at 50 bytes / 25 items as safety limit
    if (itemCount > 25)
        itemCount = 25;

    for (int i = 0; i < itemCount; ++i) {
        int offset = i * 2;
        uint16_t tag = (static_cast<uint8_t>(payload[offset]))
                     | (static_cast<uint8_t>(payload[offset + 1]) << 8);
        tags.append(tag);
    }
    return tags;
}

QByteArray FrameBuilder::buildGetVersion()
{
    return buildFrame(CMD_GET_VERSION);
}

DeviceVersionInfo FrameBuilder::parseVersionData(const QByteArray &payload)
{
    DeviceVersionInfo info;
    if (payload.size() < 5)
        return info;

    info.type  = static_cast<uint8_t>(payload[0]);
    info.major = static_cast<uint8_t>(payload[1]);
    info.minor = static_cast<uint8_t>(payload[2]);
    info.patch = static_cast<uint8_t>(payload[3]);
    info.build = static_cast<uint8_t>(payload[4]);
    return info;
}

static const char* versionTypeName(uint8_t type)
{
    switch (type) {
    case VERSION_GENERAL: return "通用";
    case VERSION_EXPRESS: return "极速版";
    default:              return "未知";
    }
}

QString DeviceVersionInfo::typeName() const
{
    return QString::fromUtf8(versionTypeName(type));
}

QString DeviceVersionInfo::versionString() const
{
    return QStringLiteral("%1.%2.%3.%4")
        .arg(major).arg(minor).arg(patch).arg(build);
}

// ── Batch config request builders ──
QByteArray FrameBuilder::buildGetComboConfig(uint8_t index)
{
    QByteArray data;
    data.append(static_cast<char>(index));
    return buildFrame(CMD_GET_COMBO_CONFIG, data);
}

QByteArray FrameBuilder::buildGetMacroConfig(uint8_t index)
{
    QByteArray data;
    data.append(static_cast<char>(index));
    return buildFrame(CMD_GET_MACRO_CONFIG, data);
}

QByteArray FrameBuilder::buildGetAutoClickConfig(uint8_t index)
{
    QByteArray data;
    data.append(static_cast<char>(index));
    return buildFrame(CMD_GET_AUTOCLICK_CONFIG, data);
}

// ── Type-specific config parsers ──
bool FrameBuilder::parseComboConfigData(const QByteArray &payload, KeyAction &action)
{
    // Format: [index:1] [modifier:1] [keycodes:6]
    if (payload.size() < 8)
        return false;
    int pos = 0;
    uint8_t index = static_cast<uint8_t>(payload[pos++]);
    action.buttonId = index; // local index for combo (0-9)
    action.actionType = ACTION_COMBO;
    action.enabled = true;
    action.modifierMask = static_cast<uint8_t>(payload[pos++]);
    action.comboKeyCount = 0;
    for (int k = 0; k < MAX_COMBO_KEYS; ++k) {
        uint8_t code = static_cast<uint8_t>(payload[pos++]);
        action.comboKeycodes[k] = code;
        if (code != 0x00)
            action.comboKeyCount = k + 1;
    }
    return true;
}

bool FrameBuilder::parseMacroConfigData(const QByteArray &payload, KeyAction &action)
{
    // Format: [index:1] [step_count:1] [stepType:1] [keycode:1] ...
    if (payload.size() < 2)
        return false;
    int pos = 0;
    uint8_t index = static_cast<uint8_t>(payload[pos++]);
    action.buttonId = index + 10; // macro buttons start at id 10
    action.actionType = ACTION_MACRO;
    action.enabled = true;
    action.macroSteps.clear();
    int stepCount = static_cast<uint8_t>(payload[pos++]);
    for (int s = 0; s < stepCount && pos + 1 < payload.size(); ++s) {
        MacroStep step;
        step.type = static_cast<MacroStepType>(static_cast<uint8_t>(payload[pos++]));
        step.keycode = static_cast<uint8_t>(payload[pos++]);
        action.macroSteps.append(step);
    }
    return true;
}

bool FrameBuilder::parseAutoClickConfigData(const QByteArray &payload, KeyAction &action)
{
    // Format (common header 4 bytes): [index:1] [autoClickType:1] [clickCount:1] [interval10ms:1]
    // Key type:  (5 bytes total) [keycode:1]
    // Mouse type: (10 bytes total) [mouseBtn:1] [X_low:1] [X_high:1] [Y_low:1] [Y_high:1] [scroll:1]
    if (payload.size() < 5)
        return false;
    int pos = 0;
    uint8_t index = static_cast<uint8_t>(payload[pos++]);
    action.buttonId = index + 20; // auto-click buttons start at id 20
    action.actionType = ACTION_AUTO_CLICK;
    action.enabled = true;
    action.autoClickType = static_cast<AutoClickType>(static_cast<uint8_t>(payload[pos++]));
    action.autoClickCount = static_cast<uint8_t>(payload[pos++]);
    action.autoClickIntervalMs = static_cast<uint8_t>(payload[pos++]) * 10;

    if (action.autoClickType == AUTO_CLICK_KEY) {
        // Key type: the 5th byte is the keycode
        action.autoClickKeycode = static_cast<uint8_t>(payload[pos++]);
        // Firmware may pad to 10 bytes; skip any remaining bytes
    } else if (payload.size() >= pos + 6) {
        // Mouse type: [mouseBtn:1] [X_low:1] [X_high:1] [Y_low:1] [Y_high:1] [scroll:1]
        action.autoClickMouseButton = static_cast<uint8_t>(payload[pos++]);
        uint8_t xl = static_cast<uint8_t>(payload[pos++]);
        uint8_t xh = static_cast<uint8_t>(payload[pos++]);
        uint8_t yl = static_cast<uint8_t>(payload[pos++]);
        uint8_t yh = static_cast<uint8_t>(payload[pos++]);
        action.autoClickTargetX = static_cast<uint16_t>(xl) | (static_cast<uint16_t>(xh) << 8);
        action.autoClickTargetY = static_cast<uint16_t>(yl) | (static_cast<uint16_t>(yh) << 8);
        action.autoClickScrollValue = static_cast<uint8_t>(payload[pos++]);
    } else {
        return false;
    }
    return true;
}

// ============================================================
// Sleep timeout (4-byte uint32_t, milliseconds)
// ============================================================
QByteArray FrameBuilder::buildGetSleepTimeout()
{
    return buildFrame(CMD_GET_SLEEP_TIMEOUT);
}

QByteArray FrameBuilder::buildSetSleepTimeout(uint32_t timeoutMs)
{
    QByteArray data;
    data.append(static_cast<char>(timeoutMs & 0xFF));
    data.append(static_cast<char>((timeoutMs >> 8) & 0xFF));
    data.append(static_cast<char>((timeoutMs >> 16) & 0xFF));
    data.append(static_cast<char>((timeoutMs >> 24) & 0xFF));
    return buildFrame(CMD_SET_SLEEP_TIMEOUT, data);
}

uint32_t FrameBuilder::parseSleepTimeoutData(const QByteArray &payload)
{
    if (payload.size() < 4)
        return 0;
    uint32_t val = 0;
    val  = static_cast<uint32_t>(static_cast<uint8_t>(payload[0]));
    val |= static_cast<uint32_t>(static_cast<uint8_t>(payload[1])) << 8;
    val |= static_cast<uint32_t>(static_cast<uint8_t>(payload[2])) << 16;
    val |= static_cast<uint32_t>(static_cast<uint8_t>(payload[3])) << 24;
    return val;
}

QByteArray FrameBuilder::buildSetMode(const DeviceStatus &status)
{
    QByteArray data;
    // Protocol: mode byte = DeviceMode enum value directly
    // 0x00=OFFICE, 0x01=GAMING, 0x02=SETTINGS, 0x03=KEEP_AWAKE, 0x04=AUTO_CLICK
    // env field is repurposed per mode:
    //   OFFICE     → office environment bitmask
    //   GAMING     → game environment bitmask
    //   AUTO_CLICK → auto-click profile number
    //   others     → 0
    uint8_t modeByte = static_cast<uint8_t>(status.mode);
    uint32_t envBits = 0;

    switch (status.mode) {
    case MODE_OFFICE:
        envBits = status.officeBitmask;
        break;
    case MODE_GAMING:
        envBits = status.gameBitmask;
        break;
    case MODE_AUTO_CLICK:
        envBits = status.autoClickProfile;
        break;
    default:
        break;
    }

    data.append(static_cast<char>(modeByte));
    data.append(static_cast<char>(envBits & 0xFF));
    data.append(static_cast<char>((envBits >> 8) & 0xFF));
    data.append(static_cast<char>((envBits >> 16) & 0xFF));
    data.append(static_cast<char>((envBits >> 24) & 0xFF));

    return buildFrame(CMD_SET_MODE, data);
}

bool FrameBuilder::parseStatusData(const QByteArray &payload, DeviceStatus &status)
{
    if (payload.size() < 9) return false;
    status.officeBitmask = 0;
    status.gameBitmask = 0;
    status.autoClickProfile = 1;

    // Protocol byte is the enum value directly
    uint8_t modeByte = static_cast<uint8_t>(payload[0]);
    uint8_t data0 = static_cast<uint8_t>(payload[1]);
    uint8_t data1 = static_cast<uint8_t>(payload[2]);
    uint8_t data2 = static_cast<uint8_t>(payload[3]);
    uint8_t data3 = static_cast<uint8_t>(payload[4]);
    uint8_t data4 = static_cast<uint8_t>(payload[5]);
    uint8_t data5 = static_cast<uint8_t>(payload[6]);
    uint8_t data6 = static_cast<uint8_t>(payload[7]);
    uint8_t data7 = static_cast<uint8_t>(payload[8]);

    qDebug() << "=== parseStatusData ===";
    qDebug() << "  raw modeByte:" << modeByte;
    qDebug() << "  raw payload hex:" << payload.toHex();
    qDebug() << "  data0-3 (office):" << data0 << data1 << data2 << data3;
    qDebug() << "  data4-7 (game):" << data4 << data5 << data6 << data7;

    // Protocol byte matches enum value order directly
    // 0x00=OFFICE, 0x01=GAMING, 0x02=SETTINGS, 0x03=KEEP_AWAKE, 0x04=AUTO_CLICK
    status.officeBitmask  = static_cast<uint32_t>(data0)
                          | (static_cast<uint32_t>(data1) << 8)
                          | (static_cast<uint32_t>(data2) << 16)
                          | (static_cast<uint32_t>(data3) << 24);
    status.gameBitmask = static_cast<uint32_t>(data4)
                       | (static_cast<uint32_t>(data5) << 8)
                       | (static_cast<uint32_t>(data6) << 16)
                       | (static_cast<uint32_t>(data7) << 24);

    if (modeByte == 0x00) {
        // MODE_OFFICE — use configured bitmask for sub-state display
        status.mode = MODE_OFFICE;
    } else if (modeByte == 0x01) {
        status.mode = MODE_GAMING;
    } else if (modeByte == 0x02) {
        status.mode = MODE_SETTINGS;
    } else if (modeByte == 0x03) {
        status.mode = MODE_KEEP_AWAKE;
    } else if (modeByte == 0x04) {
        status.mode = MODE_AUTO_CLICK;
        status.autoClickProfile = data0;
    } else {
        // Unknown mode byte — fall back by examining bitmasks
        status.mode = MODE_OFFICE;
        if (status.gameBitmask > 0 && status.officeBitmask == 0)
            status.mode = MODE_GAMING;
        qDebug() << "status: unknown mode byte" << (int)modeByte;
    }

    qDebug() << "  parsed mode enum:" << (int)status.mode
             << "officeBitmask:" << status.officeBitmask
             << "gameBitmask:" << status.gameBitmask;
    return true;
}

// ============================================================
// FrameParser (V3: no header/footer, frame starts with TYPE + LEN)
// ============================================================
void FrameParser::reset()
{
    m_buffer.clear();
}

ParsedFrame FrameParser::parse(const QByteArray &bytes)
{
    m_buffer.append(bytes);

    // V3 minimum frame size = 2 (TYPE + LEN, data can be empty)
    while (m_buffer.size() >= 2) {
        uint8_t type = static_cast<uint8_t>(m_buffer[0]);
        uint8_t len  = static_cast<uint8_t>(m_buffer[1]);
        int frameSize = 1 + 1 + len;  // TYPE + LEN + DATA

        if (m_buffer.size() < frameSize)
            break;  // Wait for more data

        QByteArray payload = m_buffer.mid(2, len);
        m_buffer = m_buffer.mid(frameSize);

        return ParsedFrame{ .valid = true, .type = type, .data = payload };
    }

    return ParsedFrame{ .valid = false, .type = 0, .data = QByteArray() };
}

// ============================================================
// Boot password (max 20 bytes UTF-8)
// ============================================================
QByteArray FrameBuilder::buildSetBootPassword(const QString &password)
{
    QByteArray pwdBytes = password.toUtf8();
    if (pwdBytes.size() > MAX_BOOT_PASSWORD_LEN)
        pwdBytes = pwdBytes.left(MAX_BOOT_PASSWORD_LEN);
    QByteArray data;
    data.append(static_cast<char>(static_cast<uint8_t>(pwdBytes.size())));
    data.append(pwdBytes);
    return buildFrame(CMD_SET_BOOT_PASSWORD, data);
}

// ============================================================
// Firmware update countdown (1–60 seconds)
// ============================================================
QByteArray FrameBuilder::buildSetUpdateCountdown(uint8_t seconds)
{
    uint8_t value = qBound<uint8_t>(
        static_cast<uint8_t>(UPDATE_COUNTDOWN_MIN),
        seconds,
        static_cast<uint8_t>(UPDATE_COUNTDOWN_MAX));

    QByteArray data;
    data.append(static_cast<char>(value));
    return buildFrame(CMD_SET_UPDATE_COUNTDOWN, data);
}

// ============================================================
// Display mode (emoji / clock)
// ============================================================
QByteArray FrameBuilder::buildGetDisplayMode()
{
    return buildFrame(CMD_GET_DISPLAY_MODE);
}

QByteArray FrameBuilder::buildSetDisplayMode(uint8_t mode)
{
    // Only EMOJI and CLOCK are defined; anything else falls back to EMOJI.
    uint8_t value = (mode == DISPLAY_MODE_CLOCK) ? DISPLAY_MODE_CLOCK : DISPLAY_MODE_EMOJI;

    QByteArray data;
    data.append(static_cast<char>(value));
    return buildFrame(CMD_SET_DISPLAY_MODE, data);
}

bool FrameBuilder::parseDisplayModeData(const QByteArray &payload, uint8_t &mode)
{
    if (payload.size() < 1)
        return false;
    mode = static_cast<uint8_t>(payload[0]);
    return true;
}

// ============================================================
// Time synchronization (local time, year as little-endian uint16)
// ============================================================
QByteArray FrameBuilder::buildSetTime(const QDateTime &dateTime)
{
    const QDateTime dt = dateTime.isValid() ? dateTime : QDateTime::currentDateTime();
    const QDate date = dt.date();
    const QTime time = dt.time();
    const uint16_t year = static_cast<uint16_t>(date.year());

    QByteArray data;
    data.reserve(7);
    data.append(static_cast<char>(year & 0xFF));            // year low
    data.append(static_cast<char>((year >> 8) & 0xFF));     // year high
    data.append(static_cast<char>(static_cast<uint8_t>(date.month())));
    data.append(static_cast<char>(static_cast<uint8_t>(date.day())));
    data.append(static_cast<char>(static_cast<uint8_t>(time.hour())));
    data.append(static_cast<char>(static_cast<uint8_t>(time.minute())));
    data.append(static_cast<char>(static_cast<uint8_t>(time.second())));

    return buildFrame(CMD_SET_TIME, data);
}

// ============================================================
// Voice commands and per-command custom action
// ============================================================
static QByteArray serializeVoiceActionRecord(const KeyAction &action)
{
    QByteArray rec;

    switch (action.actionType) {
    case ACTION_COMBO: {
        rec.append(static_cast<char>(VOICE_ACTION_COMBO));
        rec.append(static_cast<char>(action.modifierMask));
        for (int i = 0; i < MAX_COMBO_KEYS; ++i) {
            const uint8_t code = (i < action.comboKeyCount)
                ? action.comboKeycodes[i] : static_cast<uint8_t>(HID_KEY_NONE);
            rec.append(static_cast<char>(code));
        }
        break;
    }
    case ACTION_MACRO: {
        rec.append(static_cast<char>(VOICE_ACTION_MACRO));
        const int count = qMin(action.macroSteps.size(), MAX_VOICE_MACRO_STEPS);
        rec.append(static_cast<char>(static_cast<uint8_t>(count)));
        for (int i = 0; i < count; ++i) {
            rec.append(static_cast<char>(static_cast<uint8_t>(action.macroSteps[i].type)));
            rec.append(static_cast<char>(action.macroSteps[i].keycode));
        }
        break;
    }
    case ACTION_MEDIA: {
        rec.append(static_cast<char>(VOICE_ACTION_MEDIA));
        // 32-bit CH9329 media code, little-endian.
        rec.append(static_cast<char>(action.mediaKeyCode & 0xFF));
        rec.append(static_cast<char>((action.mediaKeyCode >> 8) & 0xFF));
        rec.append(static_cast<char>((action.mediaKeyCode >> 16) & 0xFF));
        rec.append(static_cast<char>((action.mediaKeyCode >> 24) & 0xFF));
        break;
    }
    default:
        rec.append(static_cast<char>(VOICE_ACTION_DEFAULT));
        break;
    }
    return rec;
}

QByteArray FrameBuilder::buildGetVoiceCommandCount()
{
    return buildFrame(CMD_GET_VOICE_COMMAND_COUNT);
}

QByteArray FrameBuilder::buildGetVoiceCommand(uint8_t index)
{
    QByteArray data;
    data.append(static_cast<char>(index));
    return buildFrame(CMD_GET_VOICE_COMMAND, data);
}

QByteArray FrameBuilder::buildGetVoiceAction(uint8_t index)
{
    QByteArray data;
    data.append(static_cast<char>(index));
    return buildFrame(CMD_GET_VOICE_ACTION, data);
}

QByteArray FrameBuilder::buildVoiceActionRecord(const KeyAction &action)
{
    return serializeVoiceActionRecord(action);
}

QByteArray FrameBuilder::buildSetVoiceAction(uint8_t index, const KeyAction &action)
{
    const QByteArray record = serializeVoiceActionRecord(action);

    QByteArray data;
    data.append(static_cast<char>(index));
    data.append(static_cast<char>(static_cast<uint8_t>(record.size())));
    data.append(record);
    return buildFrame(CMD_SET_VOICE_ACTION, data);
}

QByteArray FrameBuilder::buildSetVoiceActionChunk(uint8_t index, uint16_t total,
                                                   uint16_t offset,
                                                   const QByteArray &chunk)
{
    QByteArray data;
    data.append(static_cast<char>(index));
    data.append(static_cast<char>(total & 0xFF));
    data.append(static_cast<char>((total >> 8) & 0xFF));
    data.append(static_cast<char>(offset & 0xFF));
    data.append(static_cast<char>((offset >> 8) & 0xFF));
    data.append(static_cast<char>(static_cast<uint8_t>(chunk.size())));
    data.append(chunk);
    return buildFrame(CMD_VOICE_ACTION_CHUNK, data);
}

QByteArray FrameBuilder::buildGetVoiceActionChunk(uint8_t index, uint16_t offset,
                                                   uint16_t length)
{
    QByteArray data;
    data.append(static_cast<char>(index));
    data.append(static_cast<char>(offset & 0xFF));
    data.append(static_cast<char>((offset >> 8) & 0xFF));
    data.append(static_cast<char>(length & 0xFF));
    data.append(static_cast<char>((length >> 8) & 0xFF));
    return buildFrame(CMD_GET_VOICE_ACTION_CHUNK, data);
}

QByteArray FrameBuilder::buildVoiceActionChunkData(uint8_t index, uint16_t total,
                                                    uint16_t offset,
                                                    const QByteArray &chunk)
{
    QByteArray data;
    data.append(static_cast<char>(index));
    data.append(static_cast<char>(total & 0xFF));
    data.append(static_cast<char>((total >> 8) & 0xFF));
    data.append(static_cast<char>(offset & 0xFF));
    data.append(static_cast<char>((offset >> 8) & 0xFF));
    data.append(static_cast<char>(static_cast<uint8_t>(chunk.size())));
    data.append(chunk);
    return buildFrame(CMD_VOICE_ACTION_CHUNK_DATA, data);
}

bool FrameBuilder::parseVoiceActionChunkData(const QByteArray &payload,
                                             uint8_t &index, uint16_t &total,
                                             uint16_t &offset,
                                             QByteArray &chunk)
{
    if (payload.size() < 6)
        return false;
    index = static_cast<uint8_t>(payload[0]);
    total = static_cast<uint16_t>(static_cast<uint8_t>(payload[1])) |
            (static_cast<uint16_t>(static_cast<uint8_t>(payload[2])) << 8);
    offset = static_cast<uint16_t>(static_cast<uint8_t>(payload[3])) |
             (static_cast<uint16_t>(static_cast<uint8_t>(payload[4])) << 8);
    const uint8_t len = static_cast<uint8_t>(payload[5]);
    if (6 + len > payload.size() || offset + len > total)
        return false;
    chunk = payload.mid(6, len);
    return true;
}

bool FrameBuilder::parseVoiceCommandCountData(const QByteArray &payload, uint8_t &total)
{
    if (payload.size() < 1)
        return false;
    total = static_cast<uint8_t>(payload[0]);
    return true;
}

bool FrameBuilder::parseVoiceCommandData(const QByteArray &payload, VoiceCommandInfo &info)
{
    // [index:1] [total:1] [action_type:1] [cmd_len:1] [cmd...] [asr_len:1] [asr...]
    if (payload.size() < 5)
        return false;

    int pos = 0;
    info.index = static_cast<uint8_t>(payload[pos++]);
    info.total = static_cast<uint8_t>(payload[pos++]);
    info.actionType = static_cast<uint8_t>(payload[pos++]);
    info.actionLoaded = false;
    info.action = KeyAction();
    info.action.actionType = ACTION_DISABLED;

    const uint8_t cmdLen = static_cast<uint8_t>(payload[pos++]);
    if (pos + cmdLen > payload.size())
        return false;
    info.cmd = QString::fromUtf8(payload.constData() + pos, cmdLen);
    pos += cmdLen;

    if (pos >= payload.size())
        return false;
    const uint8_t asrLen = static_cast<uint8_t>(payload[pos++]);
    if (pos + asrLen > payload.size())
        return false;
    info.asr = QString::fromUtf8(payload.constData() + pos, asrLen);
    return true;
}

bool FrameBuilder::parseVoiceActionData(const QByteArray &payload, uint8_t &index,
                                        KeyAction &action)
{
    // [index:1] [record_len:1] [record...]
    if (payload.size() < 3)
        return false;

    index = static_cast<uint8_t>(payload[0]);
    const uint8_t len = static_cast<uint8_t>(payload[1]);
    if (2 + len > payload.size())
        return false;

    const char *rec = payload.constData() + 2;
    const uint8_t type = static_cast<uint8_t>(rec[0]);

    action = KeyAction();
    action.actionType = ACTION_DISABLED;

    if (type == VOICE_ACTION_COMBO && len >= 8) {
        action.actionType = ACTION_COMBO;
        action.modifierMask = static_cast<uint8_t>(rec[1]);
        action.comboKeyCount = 0;
        for (int i = 0; i < MAX_COMBO_KEYS; ++i) {
            const uint8_t code = static_cast<uint8_t>(rec[2 + i]);
            action.comboKeycodes[i] = code;
            if (code != HID_KEY_NONE)
                action.comboKeyCount = i + 1;
        }
    } else if (type == VOICE_ACTION_MACRO && len >= 2) {
        action.actionType = ACTION_MACRO;
        const uint8_t count = static_cast<uint8_t>(rec[1]);
        if (2 + count * 2 > len)
            return false;
        for (int i = 0; i < count && i < MAX_VOICE_MACRO_STEPS; ++i) {
            MacroStep step;
            step.type = static_cast<MacroStepType>(static_cast<uint8_t>(rec[2 + i * 2]));
            step.keycode = static_cast<uint8_t>(rec[3 + i * 2]);
            action.macroSteps.append(step);
        }
    } else if (type == VOICE_ACTION_MEDIA && len >= 5) {
        action.actionType = ACTION_MEDIA;
        action.mediaKeyCode =
            static_cast<uint32_t>(static_cast<uint8_t>(rec[1])) |
            (static_cast<uint32_t>(static_cast<uint8_t>(rec[2])) << 8) |
            (static_cast<uint32_t>(static_cast<uint8_t>(rec[3])) << 16) |
            (static_cast<uint32_t>(static_cast<uint8_t>(rec[4])) << 24);
    }

    return true;
}

// ============================================================
// User-defined voice modes
// ============================================================
static uint64_t readVoiceMask(const char *data)
{
    uint64_t mask = 0;
    for (int i = 0; i < VOICE_MODE_MASK_BYTES; ++i) {
        mask |= static_cast<uint64_t>(static_cast<uint8_t>(data[i])) << (i * 8);
    }
    return mask;
}

static void appendVoiceMask(QByteArray &data, uint64_t mask)
{
    for (int i = 0; i < VOICE_MODE_MASK_BYTES; ++i) {
        data.append(static_cast<char>(
            static_cast<uint8_t>((mask >> (i * 8)) & 0xFF)));
    }
}

QByteArray FrameBuilder::buildGetVoiceModeCount()
{
    return buildFrame(CMD_GET_VOICE_MODE_COUNT);
}

QByteArray FrameBuilder::buildGetVoiceMode(uint8_t index)
{
    QByteArray data;
    data.append(static_cast<char>(index));
    return buildFrame(CMD_GET_VOICE_MODE, data);
}

QByteArray FrameBuilder::buildSetVoiceModeCount(uint8_t count)
{
    QByteArray data;
    data.append(static_cast<char>(count));
    return buildFrame(CMD_SET_VOICE_MODE_COUNT, data);
}

QByteArray FrameBuilder::buildSetVoiceMode(const VoiceModeInfo &mode)
{
    QByteArray data;
    data.append(static_cast<char>(mode.index));
    data.append(static_cast<char>(mode.triggerIndex));
    appendVoiceMask(data, mode.memberMask);
    return buildFrame(CMD_SET_VOICE_MODE, data);
}

QByteArray FrameBuilder::buildGetActiveVoiceMode()
{
    return buildFrame(CMD_GET_ACTIVE_VOICE_MODE);
}

QByteArray FrameBuilder::buildConfigSuccess()
{
    return buildFrame(CMD_CONFIG_SUCCESS);
}

bool FrameBuilder::parseVoiceModeCountData(const QByteArray &payload, uint8_t &count)
{
    if (payload.size() < 1)
        return false;
    count = static_cast<uint8_t>(payload[0]);
    return true;
}

bool FrameBuilder::parseVoiceModeData(const QByteArray &payload, VoiceModeInfo &mode)
{
    // [index][total][trigger][mask:8]
    if (payload.size() < 3 + VOICE_MODE_MASK_BYTES)
        return false;

    mode.index = static_cast<uint8_t>(payload[0]);
    mode.total = static_cast<uint8_t>(payload[1]);
    mode.triggerIndex = static_cast<uint8_t>(payload[2]);
    mode.memberMask = readVoiceMask(payload.constData() + 3);
    return true;
}

bool FrameBuilder::parseActiveVoiceModeData(const QByteArray &payload,
                                            uint8_t &active, uint8_t &count)
{
    if (payload.size() < 2)
        return false;
    active = static_cast<uint8_t>(payload[0]);
    count = static_cast<uint8_t>(payload[1]);
    return true;
}

// ============================================================
QByteArray ActionSerializer::serialize(const KeyAction actions[], int count)
{
    QByteArray data;
    data.append('V');
    data.append('C');
    data.append(static_cast<char>(0x02)); // v2
    data.append(static_cast<char>(static_cast<uint8_t>(count)));

    for (int i = 0; i < count && i < MAX_BUTTONS; ++i) {
        const auto &act = actions[i];
        data.append(static_cast<char>(act.buttonId));
        data.append(static_cast<char>(static_cast<uint8_t>(act.actionType)));
        uint8_t flags = act.enabled ? 0x01 : 0x00;
        data.append(static_cast<char>(flags));

        switch (act.actionType) {
        case ACTION_COMBO:
            data.append(static_cast<char>(act.modifierMask));
            // Always write 6 keycode bytes; 0x00 = unused
            for (int k = 0; k < MAX_COMBO_KEYS; ++k) {
                uint8_t code = (k < act.comboKeyCount) ? act.comboKeycodes[k] : 0x00;
                data.append(static_cast<char>(code));
            }
            break;
        case ACTION_MACRO: {
            int stepCount = qMin(act.macroSteps.size(), MAX_MACRO_STEPS);
            data.append(static_cast<char>(static_cast<uint8_t>(stepCount)));
            for (int s = 0; s < stepCount; ++s) {
                data.append(static_cast<char>(static_cast<uint8_t>(act.macroSteps[s].type)));
                data.append(static_cast<char>(act.macroSteps[s].keycode));
            }
            break;
        }
        case ACTION_AUTO_CLICK: {
            data.append(static_cast<char>(static_cast<uint8_t>(act.autoClickType)));
            data.append(static_cast<char>(act.autoClickCount));
            uint8_t interval10ms = static_cast<uint8_t>(
                qBound(0, act.autoClickIntervalMs / 10, 255));
            data.append(static_cast<char>(interval10ms));
            if (act.autoClickType == AUTO_CLICK_MOUSE) {
                // Serialize mouse position data
                data.append(static_cast<char>(act.autoClickMouseButton));
                data.append(static_cast<char>(static_cast<uint8_t>(act.autoClickTargetX & 0xFF)));
                data.append(static_cast<char>(static_cast<uint8_t>((act.autoClickTargetX >> 8) & 0xFF)));
                data.append(static_cast<char>(static_cast<uint8_t>(act.autoClickTargetY & 0xFF)));
                data.append(static_cast<char>(static_cast<uint8_t>((act.autoClickTargetY >> 8) & 0xFF)));
                data.append(static_cast<char>(act.autoClickScrollValue));
            } else {
                data.append(static_cast<char>(act.autoClickKeycode));
            }
            break;
        }
        case ACTION_DISABLED:
        default:
            break;
        }
    }
    return data;
}

bool ActionSerializer::deserialize(const QByteArray &data, KeyAction actions[], int maxCount, int &outCount)
{
    outCount = 0;
    if (data.size() < 4) return false;
    if (data[0] != 'V' || data[1] != 'C') return false;

    uint8_t fileVersion = static_cast<uint8_t>(data[2]);
    if (fileVersion != 0x01 && fileVersion != 0x02)
        return false;

    int count = static_cast<uint8_t>(data[3]);
    if (count <= 0 || count > maxCount) return false;

    int pos = 4;
    outCount = count;
    bool v2 = (fileVersion >= 0x02);

    for (int i = 0; i < count; ++i) {
        if (pos >= data.size()) break;

        KeyAction act;
        act.buttonId    = static_cast<uint8_t>(data[pos++]);
        act.actionType  = static_cast<ActionType>(static_cast<uint8_t>(data[pos++]));

        if (v2) {
            if (pos >= data.size()) break;
            uint8_t flags = static_cast<uint8_t>(data[pos++]);
            act.enabled = (flags & 0x01) != 0;
        } else {
            act.enabled = (act.actionType != ACTION_DISABLED);
        }

        switch (act.actionType) {
        case ACTION_COMBO: {
            if (pos >= data.size()) break;
            act.modifierMask = static_cast<uint8_t>(data[pos++]);
            // Read 6 keycode bytes; count non-zero entries
            act.comboKeyCount = 0;
            for (int k = 0; k < MAX_COMBO_KEYS && pos < data.size(); ++k) {
                uint8_t code = static_cast<uint8_t>(data[pos++]);
                act.comboKeycodes[k] = code;
                if (code != 0x00)
                    act.comboKeyCount = k + 1;
            }
            break;
        }
        case ACTION_MACRO: {
            if (pos >= data.size()) break;
            int stepCount = static_cast<uint8_t>(data[pos++]);
            for (int s = 0; s < stepCount && pos + 1 < data.size(); ++s) {
                MacroStep step;
                step.type    = static_cast<MacroStepType>(static_cast<uint8_t>(data[pos++]));
                step.keycode = static_cast<uint8_t>(data[pos++]);
                act.macroSteps.append(step);
            }
            break;
        }
        case ACTION_AUTO_CLICK: {
            if (pos + 1 >= data.size()) break;
            act.autoClickType = static_cast<AutoClickType>(static_cast<uint8_t>(data[pos++]));
            act.autoClickCount = static_cast<uint8_t>(data[pos++]);
            act.autoClickIntervalMs = static_cast<uint8_t>(data[pos++]) * 10;
            if (act.autoClickType == AUTO_CLICK_MOUSE && pos + 6 <= data.size()) {
                act.autoClickMouseButton = static_cast<uint8_t>(data[pos++]);
                uint8_t xl = static_cast<uint8_t>(data[pos++]);
                uint8_t xh = static_cast<uint8_t>(data[pos++]);
                uint8_t yl = static_cast<uint8_t>(data[pos++]);
                uint8_t yh = static_cast<uint8_t>(data[pos++]);
                act.autoClickTargetX = static_cast<uint16_t>(xl) | (static_cast<uint16_t>(xh) << 8);
                act.autoClickTargetY = static_cast<uint16_t>(yl) | (static_cast<uint16_t>(yh) << 8);
                act.autoClickScrollValue = static_cast<uint8_t>(data[pos++]);
            } else if (act.autoClickType == AUTO_CLICK_KEY && pos < data.size()) {
                act.autoClickKeycode = static_cast<uint8_t>(data[pos++]);
            }
            break;
        }
        case ACTION_DISABLED:
        default:
            break;
        }

        // Handle legacy ACTION_SINGLE_KEY from v1 files
        if (fileVersion == 0x01 && act.actionType == static_cast<ActionType>(0x01)) {
            if (pos >= data.size()) break;
            act.comboKeycodes[0] = static_cast<uint8_t>(data[pos++]);
            act.comboKeyCount = 1;
            act.actionType = ACTION_COMBO;
            act.modifierMask = 0;
            // Pad remaining keycodes to 0
            for (int k = 1; k < MAX_COMBO_KEYS; ++k)
                act.comboKeycodes[k] = 0x00;
        }

        if (i < maxCount)
            actions[i] = act;
    }
    return true;
}
