#include "hidmanager.h"

#include <QDebug>
#include <QApplication>
#include <QDateTime>
#include <QSettings>
#include <QThread>
#include <algorithm>

// hidapi
#include "lib/hidapi.h"

HidManager::HidManager(QObject *parent)
    : QObject(parent)
{
    int ret = hid_init();
    if (ret != 0) {
        qWarning() << "HIDAPI init failed";
    }
}

HidManager::~HidManager()
{
    disconnect();
    stopAutoReconnect();
    hid_exit();
}

QList<DeviceEntry> HidManager::enumerateDevices(unsigned short vendorId, unsigned short productId)
{
    QList<DeviceEntry> entries;

    hid_device_info *devs = hid_enumerate(vendorId, productId);
    if (!devs)
        return entries;

    for (hid_device_info *cur = devs; cur; cur = cur->next) {
        DeviceEntry entry;
        if (cur->interface_number == 3)
        {
            entry.path = QString::fromLatin1(cur->path);
            entry.vendorId = cur->vendor_id;
            entry.productId = cur->product_id;
            if (cur->serial_number)
                entry.serialNumber = QString::fromWCharArray(cur->serial_number);
            if (cur->manufacturer_string)
                entry.manufacturer = QString::fromWCharArray(cur->manufacturer_string);
            if (cur->product_string)
                entry.product = QString::fromWCharArray(cur->product_string);
            entries.append(entry);
        }
    }

    hid_free_enumeration(devs);
    return entries;
}

bool HidManager::connectToDevice(const DeviceEntry &entry)
{
    stopAutoReconnect();

    if (m_state == Connected)
        disconnect();

    m_lastDevicePath = entry.path;

    m_dev = hid_open_path(entry.path.toLatin1().constData());
    if (!m_dev) {
        const wchar_t *err = hid_error(nullptr);
        QString errStr = err ? QString::fromWCharArray(err) : QStringLiteral("Unknown error");
        emit errorOccurred(QStringLiteral("Failed to open device: %1").arg(errStr));
        return false;
    }

    m_currentDevice = entry;
    m_state = Connected;
    m_reconnectAttempts = 0;
    m_configRequestIndex = -1;
    m_configRetryCount = 0;
    startReadLoop();

    emit deviceConnected(entry.displayName());
    return true;
}

void HidManager::disconnect()
{
    stopAutoReconnect();

    if (m_state != Connected || !m_dev)
        return;

    m_state = Disconnected;
    m_configRequestIndex = -1;
    m_configRetryCount = 0;
    if (m_configRequestTimer) {
        m_configRequestTimer->stop();
    }
    stopReadLoop();

    closeDevice();

    emit deviceDisconnected();
}

void HidManager::closeDevice()
{
    if (m_dev) {
        hid_close(m_dev);
        m_dev = nullptr;
    }
}

void HidManager::startAutoReconnect()
{
    if (m_reconnectTimer)
        return;

    m_reconnectAttempts = 0;
    m_reconnectTimer = new QTimer(this);
    m_reconnectTimer->setInterval(RECONNECT_INTERVAL_MS);
    connect(m_reconnectTimer, &QTimer::timeout, this, &HidManager::onTryReconnect);
    m_reconnectTimer->start();

    emit reconnectStarted();
}

void HidManager::stopAutoReconnect()
{
    if (m_reconnectTimer) {
        m_reconnectTimer->stop();
        delete m_reconnectTimer;
        m_reconnectTimer = nullptr;
    }
    m_reconnectAttempts = 0;
}

void HidManager::onTryReconnect()
{
    if (m_lastDevicePath.isEmpty()) {
        stopAutoReconnect();
        return;
    }

    m_reconnectAttempts++;
    emit reconnectProgress(m_reconnectAttempts, MAX_RECONNECT_ATTEMPTS);

    auto devices = enumerateDevices();
    bool found = false;
    DeviceEntry targetEntry;

    for (const auto &dev : devices) {
        if (dev.path == m_lastDevicePath) {
            found = true;
            targetEntry = dev;
            break;
        }
    }

    if (!found && !m_currentDevice.path.isEmpty()) {
        for (const auto &dev : devices) {
            if (dev.vendorId == m_currentDevice.vendorId &&
                dev.productId == m_currentDevice.productId) {
                found = true;
                targetEntry = dev;
                m_lastDevicePath = dev.path;
                break;
            }
        }
    }

    if (found && connectToDevice(targetEntry)) {
        stopAutoReconnect();
        return;
    }

    if (m_reconnectAttempts >= MAX_RECONNECT_ATTEMPTS) {
        emit reconnectFailed(QStringLiteral("重连失败，已尝试 %1 次").arg(MAX_RECONNECT_ATTEMPTS));
        stopAutoReconnect();
    }
}

// ============================================================
// Send / Receive
// ============================================================

bool HidManager::sendFrame(const QByteArray &frame)
{
    if (m_state != Connected || !m_dev) {
        emit errorOccurred(QStringLiteral("Device not connected"));
        return false;
    }

    QByteArray writeBuf;
    writeBuf.append(static_cast<char>(0x00)); // report ID
    writeBuf.append(frame.length());
    writeBuf.append(frame);

    int ret = hid_write(m_dev,
                        reinterpret_cast<const unsigned char*>(writeBuf.constData()),
                        static_cast<size_t>(writeBuf.size()));
    if (ret < 0) {
        const wchar_t *err = hid_error(m_dev);
        QString errStr = err ? QString::fromWCharArray(err) : QStringLiteral("Write failed");
        emit errorOccurred(QStringLiteral("HID write error: %1").arg(errStr));
        return false;
    }

    qDebug() << "Sent" << frame.size() << "bytes:" << frame.toHex();
    return true;
}

bool HidManager::sendGetStatus()
{
    QByteArray frame = FrameBuilder::buildGetStatus();
    return sendFrame(frame);
}

bool HidManager::sendSetCombo(uint8_t buttonId, uint8_t modifierMask,
                                const uint8_t keycodes[], int keyCount)
{
    QByteArray frame = FrameBuilder::buildSetCombo(buttonId, modifierMask, keycodes, keyCount);
    return sendFrame(frame);
}

bool HidManager::sendSetMacro(uint8_t buttonId, const QList<MacroStep> &steps)
{
    QByteArray frame = FrameBuilder::buildSetMacro(buttonId, steps);
    return sendFrame(frame);
}

bool HidManager::sendSetAutoClick(uint8_t buttonId, uint8_t autoClickType,
                                    uint8_t clickCount, uint8_t interval10ms,
                                    uint8_t keycode,
                                    uint8_t mouseButton,
                                    uint16_t targetX, uint16_t targetY,
                                    uint8_t scrollValue)
{
    QByteArray frame = FrameBuilder::buildSetAutoClick(buttonId, autoClickType,
                                                       clickCount, interval10ms,
                                                       keycode, mouseButton,
                                                       targetX, targetY, scrollValue);
    return sendFrame(frame);
}

bool HidManager::sendGetSleepTimeout()
{
    QByteArray frame = FrameBuilder::buildGetSleepTimeout();
    return sendFrame(frame);
}

bool HidManager::sendSetSleepTimeout(uint32_t timeoutMs)
{
    QByteArray frame = FrameBuilder::buildSetSleepTimeout(timeoutMs);
    return sendFrame(frame);
}

bool HidManager::sendSetBootPassword(const QString &password)
{
    QByteArray frame = FrameBuilder::buildSetBootPassword(password);
    return sendFrame(frame);
}

bool HidManager::sendSetUpdateCountdown(uint8_t seconds)
{
    QByteArray frame = FrameBuilder::buildSetUpdateCountdown(seconds);
    return sendFrame(frame);
}

bool HidManager::sendGetDisplayMode()
{
    QByteArray frame = FrameBuilder::buildGetDisplayMode();
    return sendFrame(frame);
}

bool HidManager::sendSetDisplayMode(uint8_t mode)
{
    QByteArray frame = FrameBuilder::buildSetDisplayMode(mode);
    return sendFrame(frame);
}

bool HidManager::sendSetCurrentTime()
{
    QByteArray frame = FrameBuilder::buildSetTime(QDateTime::currentDateTime());
    return sendFrame(frame);
}

bool HidManager::sendGetVoiceCommandCount()
{
    return sendFrame(FrameBuilder::buildGetVoiceCommandCount());
}

bool HidManager::sendGetVoiceCommand(uint8_t index)
{
    return sendFrame(FrameBuilder::buildGetVoiceCommand(index));
}

bool HidManager::sendGetVoiceAction(uint8_t index)
{
    return sendFrame(FrameBuilder::buildGetVoiceAction(index));
}

bool HidManager::sendGetVoiceActionChunk(uint8_t index, uint16_t offset,
                                         uint16_t length)
{
    return sendFrame(FrameBuilder::buildGetVoiceActionChunk(index, offset, length));
}

bool HidManager::sendSetVoiceAction(uint8_t index, const KeyAction &action)
{
    const QByteArray record = FrameBuilder::buildVoiceActionRecord(action);
    if (record.size() <= VOICE_ACTION_SINGLE_MAX)
        return sendFrame(FrameBuilder::buildSetVoiceAction(index, action));

    const uint16_t total = static_cast<uint16_t>(record.size());
    for (uint16_t offset = 0; offset < total; offset += VOICE_ACTION_CHUNK_MAX) {
        const QByteArray chunk = record.mid(offset, VOICE_ACTION_CHUNK_MAX);
        if (!sendFrame(FrameBuilder::buildSetVoiceActionChunk(
                index, total, offset, chunk))) {
            return false;
        }
        if (offset + chunk.size() < total)
            QThread::msleep(120);  // let the device consume the previous chunk
    }
    return true;
}

bool HidManager::sendGetVoiceModeCount()
{
    return sendFrame(FrameBuilder::buildGetVoiceModeCount());
}

bool HidManager::sendGetVoiceMode(uint8_t index)
{
    return sendFrame(FrameBuilder::buildGetVoiceMode(index));
}

bool HidManager::sendSetVoiceModeCount(uint8_t count)
{
    return sendFrame(FrameBuilder::buildSetVoiceModeCount(count));
}

bool HidManager::sendSetVoiceMode(const VoiceModeInfo &mode)
{
    return sendFrame(FrameBuilder::buildSetVoiceMode(mode));
}

bool HidManager::sendGetActiveVoiceMode()
{
    return sendFrame(FrameBuilder::buildGetActiveVoiceMode());
}

bool HidManager::sendConfigSuccess()
{
    return sendFrame(FrameBuilder::buildConfigSuccess());
}

bool HidManager::sendSave()
{
    QByteArray frame = FrameBuilder::buildSave();
    return sendFrame(frame);
}

bool HidManager::sendReset()
{
    QByteArray frame = FrameBuilder::buildReset();
    return sendFrame(frame);
}

bool HidManager::sendSetMode(const DeviceStatus &status)
{
    QByteArray frame = FrameBuilder::buildSetMode(status);
    return sendFrame(frame);
}

// ============================================================
// Read loop
// ============================================================

void HidManager::startReadLoop()
{
    if (m_readThread)
        return;

    constexpr int HID_REPORT_SIZE = 64;

    m_running.storeRelaxed(1);
    m_readThread = QThread::create([this]() {
        unsigned char buf[HID_REPORT_SIZE];
        FrameParser parser;

        while (m_running.loadRelaxed()) {
            int ret = hid_read_timeout(m_dev, buf, sizeof(buf), 100);
            if (ret < 0) {
                QMetaObject::invokeMethod(this, [this]() {
                    m_state = Disconnected;
                    stopReadLoop();
                    closeDevice();
                    emit deviceDisconnected();
                    startAutoReconnect();
                }, Qt::QueuedConnection);
                break;
            }
            if (ret == 0)
                continue;

            uint8_t dataLen = buf[0];
            if (dataLen == 0 || dataLen > HID_REPORT_SIZE - 1)
                continue;

            QByteArray frameData(reinterpret_cast<char*>(buf + 1), dataLen);
            ParsedFrame frame = parser.parse(frameData);

            if (frame.valid) {
                QMetaObject::invokeMethod(this, [this, frame]() {
                    emit frameReceived(frame);

                    if (frame.type == CMD_COMBO_CONFIG_DATA) {
                        KeyAction act;
                        if (FrameBuilder::parseComboConfigData(frame.data, act)) {
                            emit configActionReceived(act);
                            emit singleConfigReceived(act.buttonId);
                            advanceConfigRequest(act.buttonId);
                        }
                    } else if (frame.type == CMD_MACRO_CONFIG_DATA) {
                        KeyAction act;
                        if (FrameBuilder::parseMacroConfigData(frame.data, act)) {
                            emit configActionReceived(act);
                            emit singleConfigReceived(act.buttonId);
                            advanceConfigRequest(act.buttonId);
                        }
                    } else if (frame.type == CMD_AUTOCLICK_CONFIG_DATA) {
                        KeyAction act;
                        if (FrameBuilder::parseAutoClickConfigData(frame.data, act)) {
                            emit configActionReceived(act);
                            emit singleConfigReceived(act.buttonId);
                            advanceConfigRequest(act.buttonId);
                        }
                    } else if ((frame.type == CMD_ACK || frame.type == CMD_NACK) &&
                        frame.data.size() >= 1 &&
                        m_configRequestIndex >= 0) {
                        uint8_t origCmd = static_cast<uint8_t>(frame.data[0]);
                        if (origCmd == CMD_GET_COMBO_CONFIG ||
                            origCmd == CMD_GET_MACRO_CONFIG ||
                            origCmd == CMD_GET_AUTOCLICK_CONFIG) {
                            if (m_configRequestTimer)
                                m_configRequestTimer->stop();
                            m_configRequestIndex++;
                            requestNextConfig();
                        }
                    }

                    if (frame.type == CMD_SLEEP_TIMEOUT_DATA) {
                        uint32_t timeoutMs = FrameBuilder::parseSleepTimeoutData(frame.data);
                        emit sleepTimeoutReceived(timeoutMs);
                    }

                    if (frame.type == CMD_DISPLAY_MODE_DATA) {
                        uint8_t mode = DISPLAY_MODE_EMOJI;
                        if (FrameBuilder::parseDisplayModeData(frame.data, mode))
                            emit displayModeReceived(mode);
                    }

                    if (frame.type == CMD_STATUS_DATA) {
                        DeviceStatus status;
                        if (FrameBuilder::parseStatusData(frame.data, status))
                            emit statusDataReceived(status);
                    }
                }, Qt::QueuedConnection);
            }
        }
    });
    m_readThread->start();
}

void HidManager::stopReadLoop()
{
    if (!m_readThread)
        return;

    m_running.storeRelaxed(0);
    m_readThread->wait(2000);
    if (m_readThread->isRunning()) {
        m_readThread->terminate();
        m_readThread->wait();
    }
    delete m_readThread;
    m_readThread = nullptr;
}

// ============================================================
// Sequential config request (1 or 10 per type, using type-specific CMDs)
// ============================================================

void HidManager::requestAllConfigs(int perCategory)
{
    if (m_state != Connected)
        return;

    // General devices expose 10 configs per category; express devices only 1.
    m_configsPerCategory = qBound(1, perCategory, BUTTONS_PER_CATEGORY);

    m_configRequestIndex = 0;

    if (!m_configRequestTimer) {
        m_configRequestTimer = new QTimer(this);
        m_configRequestTimer->setSingleShot(true);
        connect(m_configRequestTimer, &QTimer::timeout,
                this, &HidManager::onSingleConfigTimeout);
    }

    requestNextConfig();
}

void HidManager::requestNextConfig()
{
    const int total = m_configsPerCategory * CATEGORY_COUNT;
    if (m_configRequestIndex < 0 || m_configRequestIndex >= total) {
        m_configRequestIndex = -1;
        m_configRetryCount = 0;
        if (m_configRequestTimer)
            m_configRequestTimer->stop();
        emit allConfigsReceived();
        return;
    }

    m_configRetryCount = 0;
    if (!sendConfigRequest(m_configRequestIndex)) {
        m_configRequestIndex = -1;
        m_configRetryCount = 0;
        if (m_configRequestTimer)
            m_configRequestTimer->stop();
    }
}

void HidManager::cancelConfigRequests()
{
    m_configRequestIndex = -1;
    m_configRetryCount = 0;
    if (m_configRequestTimer)
        m_configRequestTimer->stop();
}

bool HidManager::sendConfigRequest(int requestIndex)
{
    const int total = m_configsPerCategory * CATEGORY_COUNT;
    if (requestIndex < 0 || requestIndex >= total)
        return false;

    const uint8_t type  = static_cast<uint8_t>(
        requestIndex / m_configsPerCategory);
    const uint8_t index = static_cast<uint8_t>(
        requestIndex % m_configsPerCategory);

    bool ok = false;
    switch (type) {
    case 0: ok = sendFrame(FrameBuilder::buildGetComboConfig(index)); break;
    case 1: ok = sendFrame(FrameBuilder::buildGetMacroConfig(index)); break;
    case 2: ok = sendFrame(FrameBuilder::buildGetAutoClickConfig(index)); break;
    }

    if (ok && m_configRequestTimer)
        m_configRequestTimer->start(CONFIG_REQUEST_TIMEOUT_MS);
    return ok;
}

void HidManager::advanceConfigRequest(uint8_t globalButtonId)
{
    if (m_configRequestIndex < 0)
        return;

    const uint8_t expectedType = static_cast<uint8_t>(
        m_configRequestIndex / m_configsPerCategory);
    const uint8_t expectedLocal = static_cast<uint8_t>(
        m_configRequestIndex % m_configsPerCategory);
    const uint8_t expectedGlobal = static_cast<uint8_t>(
        expectedType * BUTTONS_PER_CATEGORY + expectedLocal);

    if (globalButtonId != expectedGlobal)
        return;  // late response for an earlier request; do not skip ahead

    m_configRetryCount = 0;
    if (m_configRequestTimer)
        m_configRequestTimer->stop();
    ++m_configRequestIndex;
    requestNextConfig();
}

void HidManager::onSingleConfigTimeout()
{
    if (m_configRequestIndex < 0)
        return;

    if (m_configRetryCount < CONFIG_REQUEST_MAX_RETRIES) {
        ++m_configRetryCount;
        if (sendConfigRequest(m_configRequestIndex))
            return;
    }

    qWarning() << "Config request timed out for button:" << m_configRequestIndex;
    m_configRetryCount = 0;
    const int total = m_configsPerCategory * CATEGORY_COUNT;
    if (m_configRequestIndex >= 0 && m_configRequestIndex < total) {
        m_configRequestIndex++;
        requestNextConfig();
    } else {
        m_configRequestIndex = -1;
    m_configRetryCount = 0;
    }
}

// ============================================================
// Send full configuration
// ============================================================

bool HidManager::sendConfiguration(const KeyAction actions[], int count)
{
    int sent = 0;
    int total = count;

    for (int i = 0; i < count; ++i) {
        const auto &act = actions[i];

        if (!act.enabled)
            continue;

        uint8_t localId = static_cast<uint8_t>(localIndexForId(act.buttonId));

        bool ok = false;
        switch (act.actionType) {
        case ACTION_COMBO:
            ok = sendSetCombo(localId, act.modifierMask,
                              act.comboKeycodes, act.comboKeyCount);
            break;
        case ACTION_MACRO:
            ok = sendSetMacro(localId, act.macroSteps);
            break;
        case ACTION_AUTO_CLICK: {
            uint8_t interval10ms = static_cast<uint8_t>(
                qBound(0, act.autoClickIntervalMs / 10, 255));
            ok = sendSetAutoClick(localId,
                                  static_cast<uint8_t>(act.autoClickType),
                                  act.autoClickCount, interval10ms,
                                  act.autoClickKeycode,
                                  act.autoClickMouseButton,
                                  act.autoClickTargetX,
                                  act.autoClickTargetY,
                                  act.autoClickScrollValue);
            break;
        }
        case ACTION_DISABLED:
            break;
        }

        if (ok) {
            ++sent;
            emit sendProgress(sent, total);
        }

        QThread::msleep(10);
    }

    return sent > 0;
}

void HidManager::saveLastDevicePath(const QString &path)
{
    QSettings settings("VoiceCore", "VoiceCore");
    settings.setValue("LastDevice/Path", path);
}

QString HidManager::loadLastDevicePath() const
{
    QSettings settings("VoiceCore", "VoiceCore");
    return settings.value("LastDevice/Path", "").toString();
}
