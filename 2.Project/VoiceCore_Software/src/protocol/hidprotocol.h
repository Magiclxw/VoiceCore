#ifndef HIDPROTOCOL_H
#define HIDPROTOCOL_H

#include <QByteArray>
#include <QDateTime>
#include <cstdint>

#include "src/core/keyaction.h"

// ============================================================
// VoiceCore HID Communication Protocol V3
// ============================================================
//
// Frame Format (simple, no header/footer):
//   [TYPE:1] [LEN:1] [DATA:LEN]
//
// V3 变更：移除了 0xA5 0x5A 帧头和 0x1F 0xF1 帧尾。
// HID 传输层已经提供了包完整性保证，帧头帧尾冗余。
//
// Command Types:
//   0x01  SET_COMBO      – Assign a modifier + 1–6 keycodes to a button
//   0x02  SET_MACRO      – Assign a macro sequence to a button
//   0x03  SAVE           – Persist current config to flash
//   0x04  RESET          – Reset all buttons to factory defaults
//   0x05  SET_AUTOCLICK  – Assign auto-click to a button
//   0x06  GET_CONFIG     – Request device to send current config
//   0x07  GET_STATUS     – Request device current mode/status
//   0x08  SET_MODE       – Set device mode and sub-states
//   0x10  ACK            – Command acknowledged (host ← device)
//   0x11  NACK           – Command rejected (host ← device)
//   0x12  CONFIG_DATA    – Device sends current config data (device → host)
//   0x14  STATUS_DATA    – Device sends current status (device → host)
//
// Data Formats:
//   SAVE:           no data
//   RESET:          no data
//   GET_STATUS:     no data
//   STATUS_DATA:    [mode:1] [env0:1] [env1:1] [env2:1] [env3:1] [game0:1] [game1:1] [game2:1] [game3:1]
//                  mode = DeviceMode enum value: 0x00=OFFICE, 0x01=GAMING, 0x02=SETTINGS, 0x03=KEEP_AWAKE, 0x04=AUTO_CLICK
//                  env = 32-bit work environment/auto-click profile bitmask
//                  game = 32-bit game environment bitmask
//   SET_MODE:       [mode:1] [env:4 LE]
//                  mode = DeviceMode enum value directly: 0x00=OFFICE, 0x01=GAMING, 0x02=SETTINGS, 0x03=KEEP_AWAKE, 0x04=AUTO_CLICK
//                  env  = repurposed per mode:
//                        OFFICE     → office environment bitmask
//                        GAMING     → game environment bitmask
//                        AUTO_CLICK → auto-click profile number
//                        others     → 0
//   SET_COMBO:      [button_id:1] [modifier_mask:1] [keycodes:6]
//   SET_MACRO:      [button_id:1] [step_count:1] [step_type:1] [data:1]  x step_count
//   SET_AUTOCLICK:  [button_id:1] [type:1] [click_count:1] [interval_10ms:1] [keycode:1]
//   GET_COMBO_CONFIG:   [index:1]
//   COMBO_CONFIG_DATA:  [index:1] [modifier:1] [keycodes:6]
//   GET_MACRO_CONFIG:   [index:1]
//   MACRO_CONFIG_DATA:  [index:1] [step_count:1] [steps...]
//   GET_AUTOCLICK_CONFIG:   [index:1]
//   AUTOCLICK_CONFIG_DATA:  [index:1] [type:1] [count:1] [interval:1] [button:1] [X:2] [Y:2] [scroll:1]
//   ACK:            [orig_type:1] [0x00]
//   NACK:           [orig_type:1] [error_code:1]
//
// ============================================================

// Command types
enum ProtocolCmd : uint8_t {
    // System commands
    CMD_SAVE            = 0x01,
    CMD_RESET           = 0x02,
    CMD_GET_STATUS      = 0x03,
    CMD_STATUS_DATA     = 0x04,
    CMD_SET_MODE        = 0x05,

    // SET config (host -> device)
    CMD_SET_COMBO       = 0x06,
    CMD_SET_MACRO       = 0x07,
    CMD_SET_AUTOCLICK   = 0x08,

    // GET config pairs (host -> device, device -> host)
    CMD_GET_COMBO_CONFIG        = 0x09,
    CMD_COMBO_CONFIG_DATA       = 0x0A,
    CMD_GET_MACRO_CONFIG        = 0x0B,
    CMD_MACRO_CONFIG_DATA       = 0x0C,
    CMD_GET_AUTOCLICK_CONFIG    = 0x0D,
    CMD_AUTOCLICK_CONFIG_DATA   = 0x0E,

    // Semantic tags
    CMD_GET_SUPPORTED_TAGS  = 0x0F,
    CMD_SUPPORTED_TAGS      = 0x10,

    // Version
    CMD_GET_VERSION     = 0x11,
    CMD_VERSION_DATA    = 0x12,

    // Sleep timeout (4-byte uint32_t, milliseconds)
    CMD_GET_SLEEP_TIMEOUT   = 0x15,
    CMD_SLEEP_TIMEOUT_DATA  = 0x16,
    CMD_SET_SLEEP_TIMEOUT   = 0x17,

    // Boot password (max 20 bytes UTF-8)
    CMD_SET_BOOT_PASSWORD   = 0x18,

    // Display mode (emoji / clock)
    CMD_GET_DISPLAY_MODE    = 0x1A,
    CMD_DISPLAY_MODE_DATA   = 0x1B,
    CMD_SET_DISPLAY_MODE    = 0x1C,

    // Time synchronization: [year:2 LE][month:1][day:1][hour:1][minute:1][second:1]
    CMD_SET_TIME            = 0x1D,

    // Voice command enumeration and per-command action mapping
    CMD_GET_VOICE_COMMAND_COUNT = 0x1E,
    CMD_VOICE_COMMAND_COUNT_DATA = 0x1F,
    CMD_GET_VOICE_COMMAND       = 0x20,
    CMD_VOICE_COMMAND_DATA      = 0x21,
    CMD_GET_VOICE_ACTION        = 0x22,
    CMD_VOICE_ACTION_DATA       = 0x23,
    CMD_SET_VOICE_ACTION        = 0x24,

    // User-defined voice modes
    CMD_GET_VOICE_MODE_COUNT    = 0x25,
    CMD_VOICE_MODE_COUNT_DATA   = 0x26,
    CMD_GET_VOICE_MODE          = 0x27,
    CMD_VOICE_MODE_DATA         = 0x28,
    CMD_SET_VOICE_MODE          = 0x29,
    CMD_SET_VOICE_MODE_COUNT    = 0x2A,
    CMD_GET_ACTIVE_VOICE_MODE   = 0x2B,
    CMD_ACTIVE_VOICE_MODE_DATA  = 0x2C,
    CMD_CONFIG_SUCCESS          = 0x2D,
    CMD_VOICE_ACTION_CHUNK      = 0x2E,
    CMD_VOICE_ACTION_CHUNK_DATA = 0x2F,
    CMD_GET_VOICE_ACTION_CHUNK  = 0x30,

    // ACK/NACK
    CMD_ACK             = 0x13,
    CMD_NACK            = 0x14,


    // Firmware update countdown (1–60 seconds)
    CMD_SET_UPDATE_COUNTDOWN = 0xF0,
};

// NACK error codes
enum NackError : uint8_t {
    NACK_INVALID_BUTTON = 0x01,
    NACK_INVALID_DATA   = 0x02,
    NACK_BUSY           = 0x03,
    NACK_UNKNOWN_CMD    = 0x04,
};

// Hardware version types
enum VersionType : uint8_t {
    VERSION_GENERAL   = 0,  // 通用版
    VERSION_EXPRESS   = 1,  // 极速版
};

// Device display mode
enum DisplayMode : uint8_t {
    DISPLAY_MODE_EMOJI = 0x00,  // 表情模式
    DISPLAY_MODE_CLOCK = 0x01,  // 时钟模式
};

// Per-voice-command custom action type
enum VoiceActionType : uint8_t {
    VOICE_ACTION_DEFAULT = 0x00,  // use the device's built-in operation
    VOICE_ACTION_COMBO   = 0x01,  // modifier + up to 6 keycodes
    VOICE_ACTION_MACRO   = 0x02,  // key/mouse macro sequence
    VOICE_ACTION_MEDIA   = 0x03,  // HID Consumer Control multimedia key
};

struct DeviceVersionInfo {
    uint8_t type = VERSION_GENERAL;       // 硬件类型
    uint8_t major  = 0;                   // 主版本号
    uint8_t minor  = 0;                   // 次版本号
    uint8_t patch  = 0;                   // 修订号
    uint8_t build  = 0;                   // 构建号

    QString typeName() const;
    QString versionString() const;
};

// One voice command reported by the device, with its current custom action.
struct VoiceCommandInfo {
    uint8_t index = 0;                    // NLU command index
    uint8_t total = 0;                    // total command count
    uint8_t actionType = VOICE_ACTION_DEFAULT;  // VoiceActionType
    bool actionLoaded = false;            // full action record already fetched
    KeyAction action;                     // filled when actionType != DEFAULT
    QString cmd;                          // device command id (e.g. "copy")
    QString asr;                          // recognized phrase (e.g. "复制")
};

// A user-defined voice mode: one trigger command + a set of member commands.
struct VoiceModeInfo {
    uint8_t index = 0;                    // 0-based mode index
    uint8_t total = 0;                    // total mode count
    uint8_t triggerIndex = 0xFF;          // NLU index of the trigger command
    uint64_t memberMask = 0;              // bit N = command N belongs to this mode
};

constexpr int VOICE_MODE_MAX = 8;
constexpr int VOICE_MODE_MASK_BYTES = 8;

// Maximum configured buttons
constexpr int MAX_BUTTONS = 50;

// Maximum frame payload (LEN field is uint8_t = max 255)
constexpr int MAX_FRAME_DATA = 255;

// Maximum HID report payload after report_id + data_len bytes
constexpr int HID_PAYLOAD_MAX = 62;

// Maximum macro steps per button
constexpr int MAX_MACRO_STEPS = 25;
// Voice-command macros support longer sequences via chunked transfer.
constexpr int MAX_VOICE_MACRO_STEPS = 50;
constexpr int VOICE_ACTION_CHUNK_MAX = 48;
constexpr int VOICE_ACTION_SINGLE_MAX = 52;

// Firmware update countdown range (seconds)
constexpr int UPDATE_COUNTDOWN_MIN = 1;
constexpr int UPDATE_COUNTDOWN_MAX = 60;

// ============================================================
// Frame Builder
// ============================================================
class FrameBuilder {
public:
    static QByteArray buildSetCombo(uint8_t buttonId, uint8_t modifierMask,
                                    const uint8_t keycodes[], int keyCount);
    static QByteArray buildSetMacro(uint8_t buttonId, const QList<MacroStep> &steps);
    static QByteArray buildSetAutoClick(uint8_t buttonId, uint8_t autoClickType,
                                        uint8_t clickCount, uint8_t interval10ms,
                                        uint8_t keycode = 0,
                                        uint8_t mouseButton = 0,
                                        uint16_t targetX = 0, uint16_t targetY = 0,
                                        uint8_t scrollValue = 0);
    static QByteArray buildSave();
    static QByteArray buildReset();
    static QByteArray buildGetConfig();
    static QByteArray buildGetConfigByType(uint8_t type, uint8_t index);
    static QByteArray buildGetStatus();
    static QByteArray buildSetMode(const DeviceStatus &status);
    static QByteArray buildGetSupportedTags();
    static QByteArray buildGetVersion();
    static QByteArray buildGetComboConfig(uint8_t index);
    static QByteArray buildGetMacroConfig(uint8_t index);
    static QByteArray buildGetAutoClickConfig(uint8_t index);

    // Parse SUPPORTED_TAGS response: list of 16-bit tag IDs
    static QList<uint16_t> parseSupportedTags(const QByteArray &payload);

    // Parse VERSION_DATA response: [type:1] [major:1] [minor:1] [patch:1] [build:1]
    static DeviceVersionInfo parseVersionData(const QByteArray &payload);

    // Parse batch CONFIG_DATA: [type:1] [count:1] [index0:1] [data0...] ...
    // Returns list of parsed actions; empty on error

    // Parse CONFIG_DATA payload
    static bool parseConfigData(const QByteArray &payload, KeyAction actions[], int maxCount, int &outCount);
    static bool parseSingleButtonConfig(const QByteArray &payload, KeyAction &action);
    static bool parseStatusData(const QByteArray &payload, DeviceStatus &status);

    // Sleep timeout
    static QByteArray buildGetSleepTimeout();
    static QByteArray buildSetSleepTimeout(uint32_t timeoutMs);
    static uint32_t parseSleepTimeoutData(const QByteArray &payload);

    // Boot password (max 20 chars)
    static QByteArray buildSetBootPassword(const QString &password);
    static constexpr int MAX_BOOT_PASSWORD_LEN = 20;

    // Firmware update countdown: [seconds:1] (clamped to 1–60)
    static QByteArray buildSetUpdateCountdown(uint8_t seconds);

    // Display mode: GET has no data; SET/DATA carry [mode:1] (DisplayMode)
    static QByteArray buildGetDisplayMode();
    static QByteArray buildSetDisplayMode(uint8_t mode);
    static bool parseDisplayModeData(const QByteArray &payload, uint8_t &mode);

    // Time synchronization: 7-byte payload (year is little-endian uint16)
    static QByteArray buildSetTime(const QDateTime &dateTime);

    // Voice commands and per-command custom action
    static QByteArray buildGetVoiceCommandCount();
    static QByteArray buildGetVoiceCommand(uint8_t index);
    static QByteArray buildGetVoiceAction(uint8_t index);
    static QByteArray buildSetVoiceAction(uint8_t index, const KeyAction &action);
    static QByteArray buildVoiceActionRecord(const KeyAction &action);
    static QByteArray buildSetVoiceActionChunk(uint8_t index, uint16_t total,
                                               uint16_t offset,
                                               const QByteArray &chunk);
    static QByteArray buildGetVoiceActionChunk(uint8_t index, uint16_t offset,
                                               uint16_t length);
    static QByteArray buildVoiceActionChunkData(uint8_t index, uint16_t total,
                                                uint16_t offset,
                                                const QByteArray &chunk);
    static bool parseVoiceActionChunkData(const QByteArray &payload,
                                          uint8_t &index, uint16_t &total,
                                          uint16_t &offset,
                                          QByteArray &chunk);
    static bool parseVoiceCommandCountData(const QByteArray &payload, uint8_t &total);
    static bool parseVoiceCommandData(const QByteArray &payload, VoiceCommandInfo &info);
    static bool parseVoiceActionData(const QByteArray &payload, uint8_t &index,
                                     KeyAction &action);

    // User-defined voice modes
    static QByteArray buildGetVoiceModeCount();
    static QByteArray buildGetVoiceMode(uint8_t index);
    static QByteArray buildSetVoiceModeCount(uint8_t count);
    static QByteArray buildSetVoiceMode(const VoiceModeInfo &mode);
    static QByteArray buildGetActiveVoiceMode();
    static QByteArray buildConfigSuccess();
    static bool parseVoiceModeCountData(const QByteArray &payload, uint8_t &count);
    static bool parseVoiceModeData(const QByteArray &payload, VoiceModeInfo &mode);
    static bool parseActiveVoiceModeData(const QByteArray &payload,
                                         uint8_t &active, uint8_t &count);

    // Type-specific config parsers (responses to 0x0D/0x0E/0x0F)
    static bool parseComboConfigData(const QByteArray &payload, KeyAction &action);
    static bool parseMacroConfigData(const QByteArray &payload, KeyAction &action);
    static bool parseAutoClickConfigData(const QByteArray &payload, KeyAction &action);

    // Build a raw V3 frame: [TYPE:1] [LEN:1] [DATA:LEN]
    static QByteArray buildFrame(uint8_t type, const QByteArray &data = QByteArray());
};

// ============================================================
// Frame Parser (V3: no header/footer, just type + len + data)
// ============================================================
struct ParsedFrame {
    bool valid = false;
    uint8_t type = 0;
    QByteArray data;
};

class FrameParser {
public:
    ParsedFrame parse(const QByteArray &bytes);
    void reset();

private:
    QByteArray m_buffer;
};

// ============================================================
// Configuration serializer (for import/export to JSON/file)
// ============================================================
class ActionSerializer {
public:
    static QByteArray serialize(const KeyAction actions[], int count);
    static bool deserialize(const QByteArray &data, KeyAction actions[], int maxCount, int &outCount);
};

#endif // HIDPROTOCOL_H
