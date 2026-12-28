#ifndef HIDMANAGER_H
#define HIDMANAGER_H

#include <QObject>
#include <QThread>
#include <QMutex>
#include <QList>
#include <QTimer>
#include <QAtomicInt>
#include <cstdint>

#include "src/core/keyaction.h"
#include "src/protocol/hidprotocol.h"

// Forward declare hidapi types
struct hid_device_;
typedef struct hid_device_ hid_device;
struct hid_device_info;

// ============================================================
// HIDDeviceInfo – simplified device info for UI
// ============================================================
struct DeviceEntry {
    QString path;
    unsigned short vendorId;
    unsigned short productId;
    QString serialNumber;
    QString manufacturer;
    QString product;
    QString displayName() const {
        if (!product.isEmpty())
            return QString("%1 (VID:%2 PID:%3)")
                .arg(product)
                .arg(vendorId, 4, 16, QChar('0'))
                .arg(productId, 4, 16, QChar('0'));
        return QString("VID:%1 PID:%2")
            .arg(vendorId, 4, 16, QChar('0'))
            .arg(productId, 4, 16, QChar('0'));
    }
};

Q_DECLARE_METATYPE(DeviceEntry)

// ============================================================
// HidManager – enumerates, connects, sends/receives HID data
// Runs HID read loop in a background thread.
// ============================================================
class HidManager : public QObject
{
    Q_OBJECT

public:
    enum State {
        Disconnected,
        Connected,
    };
    Q_ENUM(State)

    explicit HidManager(QObject *parent = nullptr);
    ~HidManager() override;

    // Enumeration (synchronous)
    QList<DeviceEntry> enumerateDevices(unsigned short vendorId = 0,
                                        unsigned short productId = 0);

    // Connection
    bool connectToDevice(const DeviceEntry &entry);
    void disconnect();

    // State
    State state() const { return m_state; }
    DeviceEntry currentDevice() const { return m_currentDevice; }

    // Send a pre-built frame
    bool sendFrame(const QByteArray &frame);

    // High-level send operations
    bool sendSetCombo(uint8_t buttonId, uint8_t modifierMask,
                      const uint8_t keycodes[], int keyCount);
    bool sendSetMacro(uint8_t buttonId, const QList<MacroStep> &steps);
    bool sendSetAutoClick(uint8_t buttonId, uint8_t autoClickType,
                          uint8_t clickCount, uint8_t interval10ms,
                          uint8_t keycode = 0,
                          uint8_t mouseButton = 0,
                          uint16_t targetX = 0, uint16_t targetY = 0,
                          uint8_t scrollValue = 0);
    bool sendSave();
    bool sendReset();
    bool sendGetStatus();
    bool sendSetMode(const DeviceStatus &status);

    // Sleep timeout
    bool sendGetSleepTimeout();
    bool sendSetSleepTimeout(uint32_t timeoutMs);

    // Boot password
    bool sendSetBootPassword(const QString &password);

    // Firmware update countdown (1–60 seconds)
    bool sendSetUpdateCountdown(uint8_t seconds);

    // Display mode (emoji / clock)
    bool sendGetDisplayMode();
    bool sendSetDisplayMode(uint8_t mode);

    // Send current local time to the device (year/month/day/hour/minute/second)
    bool sendSetCurrentTime();

    // Voice command enumeration and per-command action mapping
    bool sendGetVoiceCommandCount();
    bool sendGetVoiceCommand(uint8_t index);
    bool sendGetVoiceAction(uint8_t index);
    bool sendGetVoiceActionChunk(uint8_t index, uint16_t offset, uint16_t length);
    bool sendSetVoiceAction(uint8_t index, const KeyAction &action);

    // User-defined voice modes
    bool sendGetVoiceModeCount();
    bool sendGetVoiceMode(uint8_t index);
    bool sendSetVoiceModeCount(uint8_t count);
    bool sendSetVoiceMode(const VoiceModeInfo &mode);
    bool sendGetActiveVoiceMode();
    bool sendConfigSuccess();

    // Send full configuration
    bool sendConfiguration(const KeyAction actions[], int count);

    // Request all configs from device.
    // perCategory = 10 for general devices, 1 for express (VERSION_EXPRESS) devices.
    void requestAllConfigs(int perCategory = BUTTONS_PER_CATEGORY);
    void cancelConfigRequests();

    // Auto-connect: save / load last device path
    void saveLastDevicePath(const QString &path);
    QString loadLastDevicePath() const;

signals:
    void deviceConnected(const QString &info);
    void deviceDisconnected();
    void frameReceived(const ParsedFrame &frame);
    void configActionReceived(const KeyAction &action);
    void statusDataReceived(const DeviceStatus &status);
    void sleepTimeoutReceived(uint32_t timeoutMs);
    void displayModeReceived(uint8_t mode);
    void errorOccurred(const QString &message);
    void sendProgress(int current, int total);
    void reconnectStarted();
    void reconnectProgress(int attempt, int maxAttempts);
    void reconnectFailed(const QString &msg);

    // One button's config received in response to requestAllConfigs sequence
    void singleConfigReceived(uint8_t buttonId);
    void allConfigsReceived();

private slots:
    void onTryReconnect();
    void onSingleConfigTimeout();

private:
    void startReadLoop();
    void stopReadLoop();
    void closeDevice();
    void startAutoReconnect();
    void stopAutoReconnect();
    void requestNextConfig();
    bool sendConfigRequest(int requestIndex);
    void advanceConfigRequest(uint8_t globalButtonId);

    hid_device *m_dev = nullptr;
    State m_state = Disconnected;
    DeviceEntry m_currentDevice;

    QThread *m_readThread = nullptr;
    QAtomicInt m_running{0};

    QTimer *m_reconnectTimer = nullptr;
    int m_reconnectAttempts = 0;
    QString m_lastDevicePath;

    // Sequential config request state
    int m_configRequestIndex = -1;
    int m_configsPerCategory = BUTTONS_PER_CATEGORY;
    int m_configRetryCount = 0;
    QTimer *m_configRequestTimer = nullptr;
    static constexpr int CONFIG_REQUEST_TIMEOUT_MS = 2000;
    static constexpr int CONFIG_REQUEST_MAX_RETRIES = 1;

    static constexpr int MAX_RECONNECT_ATTEMPTS = 30;
    static constexpr int RECONNECT_INTERVAL_MS = 2000;
};

#endif // HIDMANAGER_H
