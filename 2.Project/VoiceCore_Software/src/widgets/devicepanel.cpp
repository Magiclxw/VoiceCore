#include "devicepanel.h"

#include <QHBoxLayout>
#include <QTimer>
#include <QVBoxLayout>
#include <QGroupBox>
#include <QFileDialog>
#include <QMessageBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QValidator>
#include <QSettings>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QSignalBlocker>

DevicePanel::DevicePanel(HidManager *manager, QWidget *parent)
    : QWidget(parent), m_manager(manager)
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(4, 4, 4, 4);

    // === Device Connection (two rows: selector above, actions below) ===
    auto *deviceRowLayout = new QVBoxLayout();
    deviceRowLayout->setSpacing(4);

    // Row 1: device combo
    auto *comboRow = new QHBoxLayout();
    comboRow->addWidget(new QLabel(QStringLiteral("设备:"), this));
    m_deviceCombo = new QComboBox(this);
    m_deviceCombo->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    comboRow->addWidget(m_deviceCombo, 1);
    deviceRowLayout->addLayout(comboRow);

    // Row 2: action buttons
    auto *btnRow = new QHBoxLayout();
    btnRow->setSpacing(6);
    m_refreshBtn = new QPushButton(QStringLiteral("↻ 扫描"), this);
    m_refreshBtn->setToolTip(QStringLiteral("扫描 HID 设备"));
    m_refreshBtn->setMinimumWidth(80);
    btnRow->addWidget(m_refreshBtn);

    m_connectBtn = new QPushButton(QStringLiteral("连接"), this);
    m_connectBtn->setMinimumWidth(90);
    m_connectBtn->setStyleSheet(
        "QPushButton { font-weight: bold; color: #333; }"
        "QPushButton:checked { background-color: #4CAF50; color: white; }");
    m_connectBtn->setCheckable(true);
    btnRow->addWidget(m_connectBtn);
    btnRow->addStretch();
    deviceRowLayout->addLayout(btnRow);

    mainLayout->addLayout(deviceRowLayout);

    // === Status ===
    m_statusLabel = new QLabel(QStringLiteral("未连接"), this);
    m_statusLabel->setStyleSheet("color: #888; padding: 2px 4px;");
    mainLayout->addWidget(m_statusLabel);

    // === Progress ===
    m_progressBar = new QProgressBar(this);
    m_progressBar->setVisible(false);
    m_progressBar->setMaximumHeight(18);
    mainLayout->addWidget(m_progressBar);

    // === Action Buttons ===
    // Row 1: device maintenance actions + firmware update countdown
    auto *actionLayout = new QHBoxLayout();
    actionLayout->setSpacing(4);

    m_resetBtn = new QPushButton(QStringLiteral("↺ 重置设备"), this);
    m_resetBtn->setToolTip(QStringLiteral("恢复设备出厂设置"));
    m_resetBtn->setStyleSheet("QPushButton { padding: 6px 8px; }");
    actionLayout->addWidget(m_resetBtn);

    m_firmwareUpdateBtn = new QPushButton(QStringLiteral("⚡ 固件更新"), this);
    m_firmwareUpdateBtn->setToolTip(QStringLiteral("根据设备类型启动对应的固件更新工具"));
    m_firmwareUpdateBtn->setStyleSheet(
        "QPushButton { padding: 6px 8px; font-weight: bold; "
        "background: #ff9800; color: white; border: none; border-radius: 3px; }"
        "QPushButton:hover { background: #f57c00; }");
    actionLayout->addWidget(m_firmwareUpdateBtn);

    auto *countdownLabel = new QLabel(QStringLiteral("更新倒计时:"), this);
    countdownLabel->setToolTip(QStringLiteral("点击固件更新时发送给设备的倒计时时间"));
    actionLayout->addWidget(countdownLabel);

    m_updateCountdownSpin = new QSpinBox(this);
    m_updateCountdownSpin->setRange(UPDATE_COUNTDOWN_MIN, UPDATE_COUNTDOWN_MAX);
    m_updateCountdownSpin->setValue(10);
    m_updateCountdownSpin->setSuffix(QStringLiteral(" 秒"));
    m_updateCountdownSpin->setToolTip(
        QStringLiteral("固件更新倒计时（%1~%2 秒），点击固件更新后发送给设备")
            .arg(UPDATE_COUNTDOWN_MIN).arg(UPDATE_COUNTDOWN_MAX));
    m_updateCountdownSpin->setMinimumWidth(72);
    actionLayout->addWidget(m_updateCountdownSpin);

    actionLayout->addStretch();
    mainLayout->addLayout(actionLayout);

    // Row 2: configuration import/export and application settings
    auto *fileLayout = new QHBoxLayout();
    fileLayout->setSpacing(6);

    m_autoStartCheck = new QCheckBox(QStringLiteral("开机自启"), this);
    m_autoStartCheck->setToolTip(
        QStringLiteral("登录 Windows 后自动启动 VoiceCore 上位机"));
    fileLayout->addWidget(m_autoStartCheck);
    fileLayout->addStretch();

    m_cloudBuildBtn = new QPushButton(QStringLiteral("☁ 云端构建"), this);
    m_cloudBuildBtn->setToolTip(
        QStringLiteral("上传 include / tools 到构建服务器，编译后直接下载固件"));
    m_cloudBuildBtn->setStyleSheet(
        "QPushButton { padding: 6px 8px; font-weight: bold; "
        "background: #1976d2; color: white; border: none; border-radius: 3px; }"
        "QPushButton:hover { background: #1565c0; }");
    fileLayout->addWidget(m_cloudBuildBtn);

    m_importBtn = new QPushButton(QStringLiteral("📂 导入"), this);
    m_importBtn->setToolTip(QStringLiteral("从文件加载配置"));
    fileLayout->addWidget(m_importBtn);

    m_exportBtn = new QPushButton(QStringLiteral("📁 导出"), this);
    m_exportBtn->setToolTip(QStringLiteral("保存配置到文件"));
    fileLayout->addWidget(m_exportBtn);

    mainLayout->addLayout(fileLayout);

    // === Sleep Timeout Group ===
    m_sleepGroup = new QGroupBox(QStringLiteral("睡眠超时"), this);
    m_sleepGroup->setEnabled(false);
    auto *sleepLayout = new QVBoxLayout(m_sleepGroup);

    auto *sleepForm = new QFormLayout();
    m_sleepTimeoutSpin = new QSpinBox(m_sleepGroup);
    m_sleepTimeoutSpin->setRange(0, 65535);
    m_sleepTimeoutSpin->setValue(0);
    m_sleepTimeoutSpin->setSuffix(QStringLiteral(" 秒"));
    m_sleepTimeoutSpin->setSpecialValueText(QStringLiteral("从不睡眠"));
    m_sleepTimeoutSpin->setToolTip(QStringLiteral("0 = 从不睡眠，1~65535 = 空闲后进入睡眠的秒数"));
    sleepForm->addRow(QStringLiteral("超时时间:"), m_sleepTimeoutSpin);
    sleepLayout->addLayout(sleepForm);

    auto *sleepBtnRow = new QHBoxLayout();
    m_sleepGetBtn = new QPushButton(QStringLiteral("读取"), m_sleepGroup);
    m_sleepGetBtn->setStyleSheet(
        "QPushButton { padding: 4px 12px; }");
    sleepBtnRow->addWidget(m_sleepGetBtn);

    m_sleepSetBtn = new QPushButton(QStringLiteral("设置"), m_sleepGroup);
    m_sleepSetBtn->setStyleSheet(
        "QPushButton { padding: 4px 12px; font-weight: bold; "
        "background: #1976d2; color: white; border: none; border-radius: 3px; }"
        "QPushButton:hover { background: #1565c0; }");
    sleepBtnRow->addWidget(m_sleepSetBtn);

    m_sleepStatus = new QLabel(m_sleepGroup);
    m_sleepStatus->setStyleSheet("color: #888; font-size: 11px;");
    sleepBtnRow->addWidget(m_sleepStatus);
    sleepBtnRow->addStretch();
    sleepLayout->addLayout(sleepBtnRow);

    mainLayout->addWidget(m_sleepGroup);

    // === Display Mode Group ===
    m_displayModeGroup = new QGroupBox(QStringLiteral("显示模式"), this);
    m_displayModeGroup->setEnabled(false);
    auto *displayLayout = new QVBoxLayout(m_displayModeGroup);

    auto *displayForm = new QFormLayout();
    m_displayModeCombo = new QComboBox(m_displayModeGroup);
    m_displayModeCombo->addItem(QStringLiteral("表情模式"),
                                static_cast<int>(DISPLAY_MODE_EMOJI));
    m_displayModeCombo->addItem(QStringLiteral("时钟模式"),
                                static_cast<int>(DISPLAY_MODE_CLOCK));
    m_displayModeCombo->setToolTip(QStringLiteral("设置设备屏幕显示表情动画或时钟"));
    displayForm->addRow(QStringLiteral("模式:"), m_displayModeCombo);
    displayLayout->addLayout(displayForm);

    auto *displayBtnRow = new QHBoxLayout();
    m_displayModeGetBtn = new QPushButton(QStringLiteral("读取"), m_displayModeGroup);
    m_displayModeGetBtn->setStyleSheet("QPushButton { padding: 4px 12px; }");
    displayBtnRow->addWidget(m_displayModeGetBtn);

    m_displayModeSetBtn = new QPushButton(QStringLiteral("设置"), m_displayModeGroup);
    m_displayModeSetBtn->setStyleSheet(
        "QPushButton { padding: 4px 12px; font-weight: bold; "
        "background: #1976d2; color: white; border: none; border-radius: 3px; }"
        "QPushButton:hover { background: #1565c0; }");
    displayBtnRow->addWidget(m_displayModeSetBtn);

    m_displayModeStatus = new QLabel(m_displayModeGroup);
    m_displayModeStatus->setStyleSheet("color: #888; font-size: 11px;");
    displayBtnRow->addWidget(m_displayModeStatus);
    displayBtnRow->addStretch();
    displayLayout->addLayout(displayBtnRow);

    mainLayout->addWidget(m_displayModeGroup);

    // === Boot Password Group ===
    m_bootPwdGroup = new QGroupBox(QStringLiteral("开机密码"), this);
    m_bootPwdGroup->setEnabled(false);
    auto *pwdLayout = new QVBoxLayout(m_bootPwdGroup);

    auto *pwdForm = new QFormLayout();
    m_bootPwdEdit = new QLineEdit(m_bootPwdGroup);
    m_bootPwdEdit->setPlaceholderText(QStringLiteral("输入开机密码"));
    m_bootPwdEdit->setEchoMode(QLineEdit::Password);
    m_bootPwdEdit->setMaxLength(20);
    pwdForm->addRow(QStringLiteral("密码:"), m_bootPwdEdit);

    m_bootPwdConfirmEdit = new QLineEdit(m_bootPwdGroup);
    m_bootPwdConfirmEdit->setPlaceholderText(QStringLiteral("再次输入密码"));
    m_bootPwdConfirmEdit->setEchoMode(QLineEdit::Password);
    m_bootPwdConfirmEdit->setMaxLength(20);
    pwdForm->addRow(QStringLiteral("确认:"), m_bootPwdConfirmEdit);
    pwdLayout->addLayout(pwdForm);

    auto *pwdBtnRow = new QHBoxLayout();
    m_bootPwdSetBtn = new QPushButton(QStringLiteral("设置密码"), m_bootPwdGroup);
    m_bootPwdSetBtn->setStyleSheet(
        "QPushButton { padding: 6px 16px; font-weight: bold; "
        "background: #1976d2; color: white; border: none; border-radius: 3px; }"
        "QPushButton:hover { background: #1565c0; }");
    pwdBtnRow->addWidget(m_bootPwdSetBtn);

    m_bootPwdStatus = new QLabel(m_bootPwdGroup);
    m_bootPwdStatus->setStyleSheet("color: #888; font-size: 11px;");
    pwdBtnRow->addWidget(m_bootPwdStatus);
    pwdBtnRow->addStretch();
    pwdLayout->addLayout(pwdBtnRow);

    mainLayout->addWidget(m_bootPwdGroup);
    mainLayout->addStretch();

    // Connections
    connect(m_refreshBtn, &QPushButton::clicked, this, &DevicePanel::onRefreshClicked);
    connect(m_connectBtn, &QPushButton::clicked, this, &DevicePanel::onConnectClicked);
    connect(m_resetBtn, &QPushButton::clicked, this, &DevicePanel::resetRequested);
    connect(m_firmwareUpdateBtn, &QPushButton::clicked, this, [this]() {
        emit firmwareUpdateRequested(m_updateCountdownSpin->value());
    });
    connect(m_importBtn, &QPushButton::clicked, this, &DevicePanel::importRequested);
    connect(m_exportBtn, &QPushButton::clicked, this, &DevicePanel::exportRequested);
    connect(m_cloudBuildBtn, &QPushButton::clicked, this, &DevicePanel::cloudBuildRequested);

    // Sleep timeout connections
    connect(m_sleepGetBtn, &QPushButton::clicked, this, &DevicePanel::onGetSleepTimeout);
    connect(m_sleepSetBtn, &QPushButton::clicked, this, &DevicePanel::onSendSleepTimeout);
    connect(m_manager, &HidManager::sleepTimeoutReceived,
            this, &DevicePanel::onSleepTimeoutReceived);

    // Display mode connections
    connect(m_displayModeGetBtn, &QPushButton::clicked, this, &DevicePanel::onGetDisplayMode);
    connect(m_displayModeSetBtn, &QPushButton::clicked, this, &DevicePanel::onSendDisplayMode);
    connect(m_manager, &HidManager::displayModeReceived,
            this, &DevicePanel::onDisplayModeReceived);

    // Boot password connections
    connect(m_bootPwdSetBtn, &QPushButton::clicked, this, &DevicePanel::onSendBootPassword);

    // Application settings
    connect(m_autoStartCheck, &QCheckBox::toggled,
            this, &DevicePanel::onAutoStartToggled);
    updateAutoStartCheck();

    // Initial state
    setConnected(false);
    refreshDeviceList();
}

void DevicePanel::refreshDeviceList()
{
    m_deviceCombo->clear();
    auto devices = m_manager->enumerateDevices();
    if (devices.isEmpty()) {
        m_deviceCombo->addItem(QStringLiteral("未找到 HID 设备"), QVariant::fromValue(DeviceEntry()));
        m_connectBtn->setEnabled(false);
    } else {
        for (const auto &dev : devices)
            m_deviceCombo->addItem(dev.displayName(), QVariant::fromValue(dev));
        m_connectBtn->setEnabled(true);
    }
}

void DevicePanel::setConnected(bool connected)
{
    m_connectBtn->setChecked(connected);
    m_connectBtn->setText(connected ? QStringLiteral("断开") : QStringLiteral("连接"));
    m_connectBtn->setStyleSheet(connected ?
        "QPushButton { font-weight: bold; background-color: #e74c3c; color: white; }" :
        "QPushButton { font-weight: bold; color: #333; }");
    m_deviceCombo->setEnabled(!connected);
    m_refreshBtn->setEnabled(!connected);
    m_resetBtn->setEnabled(connected);
    m_sleepGroup->setEnabled(connected);
    m_displayModeGroup->setEnabled(connected);
    m_bootPwdGroup->setEnabled(connected);
}

void DevicePanel::setProgress(int current, int total)
{
    m_progressBar->setVisible(true);
    m_progressBar->setMaximum(total);
    m_progressBar->setValue(current);
    if (current >= total) {
        // Auto-hide after short delay
        QTimer::singleShot(2000, this, [this]() {
            m_progressBar->setVisible(false);
        });
    }
}

void DevicePanel::setStatusMessage(const QString &msg)
{
    m_statusLabel->setText(msg);
}

void DevicePanel::onRefreshClicked()
{
    refreshDeviceList();
}

void DevicePanel::onSleepTimeoutReceived(uint32_t timeoutMs)
{
    // Convert ms to seconds for display
    uint32_t seconds = timeoutMs / 1000;
    m_sleepTimeoutSpin->setValue(static_cast<int>(seconds));
    m_sleepStatus->setText(QStringLiteral("✓ 当前: %1").arg(
        seconds == 0
            ? QStringLiteral("从不睡眠")
            : QStringLiteral("%1 秒").arg(seconds)));
    m_sleepStatus->setStyleSheet("color: #4caf50; font-size: 11px;");
}

void DevicePanel::onSendSleepTimeout()
{
    if (m_manager->state() != HidManager::Connected) {
        m_sleepStatus->setText(QStringLiteral("未连接设备"));
        m_sleepStatus->setStyleSheet("color: #e53935; font-size: 11px;");
        return;
    }
    int seconds = m_sleepTimeoutSpin->value();
    uint32_t timeoutMs = static_cast<uint32_t>(seconds) * 1000;
    bool ok = m_manager->sendSetSleepTimeout(timeoutMs);
    if (ok) {
        m_manager->sendConfigSuccess();
        m_sleepStatus->setText(QStringLiteral("✓ 已发送"));
        m_sleepStatus->setStyleSheet("color: #4caf50; font-size: 11px;");
    } else {
        m_sleepStatus->setText(QStringLiteral("✗ 发送失败"));
        m_sleepStatus->setStyleSheet("color: #e53935; font-size: 11px;");
    }
    QTimer::singleShot(3000, this, [this]() {
        if (m_sleepStatus->text().contains(QStringLiteral("已发送")))
            m_sleepStatus->clear();
    });
}

void DevicePanel::onGetSleepTimeout()
{
    if (m_manager->state() != HidManager::Connected) {
        m_sleepStatus->setText(QStringLiteral("未连接设备"));
        m_sleepStatus->setStyleSheet("color: #e53935; font-size: 11px;");
        return;
    }
    m_sleepStatus->setText(QStringLiteral("正在获取…"));
    m_sleepStatus->setStyleSheet("color: #888; font-size: 11px;");
    m_manager->sendGetSleepTimeout();
}

// ============================================================
// Display Mode
// ============================================================

void DevicePanel::onDisplayModeReceived(uint8_t mode)
{
    int index = m_displayModeCombo->findData(static_cast<int>(mode));
    if (index < 0) {
        m_displayModeStatus->setText(
            QStringLiteral("未知模式: %1").arg(static_cast<int>(mode)));
        m_displayModeStatus->setStyleSheet("color: #e53935; font-size: 11px;");
        return;
    }

    m_displayModeCombo->setCurrentIndex(index);
    m_displayModeStatus->setText(
        QStringLiteral("✓ 当前: %1").arg(m_displayModeCombo->itemText(index)));
    m_displayModeStatus->setStyleSheet("color: #4caf50; font-size: 11px;");
}

void DevicePanel::onSendDisplayMode()
{
    if (m_manager->state() != HidManager::Connected) {
        m_displayModeStatus->setText(QStringLiteral("未连接设备"));
        m_displayModeStatus->setStyleSheet("color: #e53935; font-size: 11px;");
        return;
    }

    uint8_t mode = static_cast<uint8_t>(m_displayModeCombo->currentData().toInt());
    bool ok = m_manager->sendSetDisplayMode(mode);
    if (ok) {
        m_manager->sendConfigSuccess();
        m_displayModeStatus->setText(QStringLiteral("✓ 已设置"));
        m_displayModeStatus->setStyleSheet("color: #4caf50; font-size: 11px;");
    } else {
        m_displayModeStatus->setText(QStringLiteral("✗ 发送失败"));
        m_displayModeStatus->setStyleSheet("color: #e53935; font-size: 11px;");
    }

    QTimer::singleShot(3000, this, [this]() {
        if (m_displayModeStatus->text().contains(QStringLiteral("已设置")))
            m_displayModeStatus->clear();
    });
}

void DevicePanel::onGetDisplayMode()
{
    if (m_manager->state() != HidManager::Connected) {
        m_displayModeStatus->setText(QStringLiteral("未连接设备"));
        m_displayModeStatus->setStyleSheet("color: #e53935; font-size: 11px;");
        return;
    }
    m_displayModeStatus->setText(QStringLiteral("正在获取…"));
    m_displayModeStatus->setStyleSheet("color: #888; font-size: 11px;");
    m_manager->sendGetDisplayMode();
}

// ============================================================
// Boot Password
// ============================================================

void DevicePanel::onSendBootPassword()
{
    if (m_manager->state() != HidManager::Connected) {
        m_bootPwdStatus->setText(QStringLiteral("未连接设备"));
        m_bootPwdStatus->setStyleSheet("color: #e53935; font-size: 11px;");
        return;
    }

    QString pwd = m_bootPwdEdit->text();
    QString confirm = m_bootPwdConfirmEdit->text();

    if (pwd != confirm) {
        m_bootPwdStatus->setText(QStringLiteral("✗ 两次密码不一致"));
        m_bootPwdStatus->setStyleSheet("color: #e53935; font-size: 11px;");
        return;
    }

    if (!pwd.isEmpty() && pwd.length() < 4) {
        m_bootPwdStatus->setText(QStringLiteral("✗ 密码至少 4 个字符"));
        m_bootPwdStatus->setStyleSheet("color: #e53935; font-size: 11px;");
        return;
    }

    bool ok = m_manager->sendSetBootPassword(pwd);
    if (ok) {
        m_manager->sendConfigSuccess();
        m_bootPwdStatus->setText(
            pwd.isEmpty()
                ? QStringLiteral("✓ 密码已清除")
                : QStringLiteral("✓ 密码已设置"));
        m_bootPwdStatus->setStyleSheet("color: #4caf50; font-size: 11px;");
        if (pwd.isEmpty()) {
            m_bootPwdEdit->clear();
            m_bootPwdConfirmEdit->clear();
        }
    } else {
        m_bootPwdStatus->setText(QStringLiteral("✗ 发送失败"));
        m_bootPwdStatus->setStyleSheet("color: #e53935; font-size: 11px;");
    }

    QTimer::singleShot(3000, this, [this]() {
        if (m_bootPwdStatus->text().contains(QStringLiteral("已设")))
            m_bootPwdStatus->clear();
    });
}

void DevicePanel::onConnectClicked()
{
    if (m_connectBtn->isChecked()) {
        // Connecting
        int idx = m_deviceCombo->currentIndex();
        if (idx < 0) return;

        DeviceEntry entry = m_deviceCombo->currentData().value<DeviceEntry>();
        if (entry.path.isEmpty()) return;

        bool ok = m_manager->connectToDevice(entry);
        if (!ok) {
            setConnected(false);
            return;
        }
        setConnected(true);
        m_statusLabel->setText(QStringLiteral("已连接到 %1").arg(entry.displayName()));
        m_statusLabel->setStyleSheet("color: #27ae60; padding: 2px 4px;");
        // Auto-request sleep timeout after connecting
        QTimer::singleShot(500, this, &DevicePanel::onGetSleepTimeout);
    } else {
        m_manager->disconnect();
        setConnected(false);
        m_statusLabel->setText(QStringLiteral("未连接"));
        m_statusLabel->setStyleSheet("color: #888; padding: 2px 4px;");
    }
}

void DevicePanel::updateAutoStartCheck()
{
#ifdef Q_OS_WIN
    QSettings settings(
        QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run"),
        QSettings::NativeFormat);

    QString value = settings.value(QStringLiteral("VoiceCore")).toString().trimmed();
    if (value.startsWith(QLatin1Char('"')) && value.endsWith(QLatin1Char('"')))
        value = value.mid(1, value.size() - 2);

    const QString currentExe = QFileInfo(
        QCoreApplication::applicationFilePath()).absoluteFilePath();
    const bool enabled = !value.isEmpty() &&
        QFileInfo(value).absoluteFilePath().compare(
            currentExe, Qt::CaseInsensitive) == 0;

    const QSignalBlocker blocker(m_autoStartCheck);
    m_autoStartCheck->setChecked(enabled);
    m_autoStartCheck->setToolTip(
        enabled
            ? QStringLiteral("已随 Windows 登录自动启动")
            : QStringLiteral("登录 Windows 后自动启动 VoiceCore 上位机"));
#else
    m_autoStartCheck->setEnabled(false);
    m_autoStartCheck->setToolTip(QStringLiteral("当前系统不支持开机自启动配置"));
#endif
}

void DevicePanel::onAutoStartToggled(bool enabled)
{
#ifdef Q_OS_WIN
    QSettings settings(
        QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run"),
        QSettings::NativeFormat);

    if (enabled) {
        const QString exePath = QDir::toNativeSeparators(
            QCoreApplication::applicationFilePath());
        settings.setValue(QStringLiteral("VoiceCore"),
                          QStringLiteral("\"%1\"").arg(exePath));
    } else {
        settings.remove(QStringLiteral("VoiceCore"));
    }
    settings.sync();

    if (settings.status() != QSettings::NoError) {
        QMessageBox::warning(this, QStringLiteral("开机自启动"),
            QStringLiteral("无法更新开机自启动设置，请检查当前用户注册表权限。"));
    }
    updateAutoStartCheck();
#else
    Q_UNUSED(enabled);
    const QSignalBlocker blocker(m_autoStartCheck);
    m_autoStartCheck->setChecked(false);
#endif
}
