#include "devicestatuswidget.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QFrame>
#include <QSignalBlocker>
#include <QAbstractItemView>

DeviceStatusWidget::DeviceStatusWidget(QWidget *parent)
    : QWidget(parent)
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(8);
    mainLayout->setContentsMargins(8, 8, 8, 8);

    // === Current voice mode ===
    m_voiceModeLabel = new QLabel(QStringLiteral("语音模式: --"), this);
    m_voiceModeLabel->setStyleSheet(
        "font-size: 12px; color: #6a1b9a; background: #f3e5f5; "
        "padding: 6px 8px; border-radius: 4px;");
    mainLayout->addWidget(m_voiceModeLabel);

    // === Work mode (from the actual voice mode configuration) ===
    auto *modeGroup = new QGroupBox(QStringLiteral("工作模式"), this);
    auto *modeLayout = new QVBoxLayout(modeGroup);
    modeLayout->setSpacing(4);

    modeLayout->addWidget(new QLabel(QStringLiteral("当前激活模式:"), modeGroup));
    m_modeCombo = new QComboBox(modeGroup);
    m_modeCombo->setEnabled(false);
    m_modeCombo->setStyleSheet(
        "QComboBox { font-size: 12px; padding: 3px 6px; color: #333; "
        "background: #f5f5f5; border: 1px solid #ccc; border-radius: 3px; }"
        "QComboBox:disabled { color: #333; background: #f5f5f5; }");
    modeLayout->addWidget(m_modeCombo);

    m_modeSummary = new QLabel(modeGroup);
    m_modeSummary->setWordWrap(true);
    m_modeSummary->setStyleSheet("color: #888; font-size: 11px;");
    modeLayout->addWidget(m_modeSummary);
    mainLayout->addWidget(modeGroup);

    // === Work environment = commands of the active mode ===
    auto *envGroup = new QGroupBox(QStringLiteral("工作环境"), this);
    auto *envLayout = new QVBoxLayout(envGroup);
    envLayout->setSpacing(4);

    auto *envHint = new QLabel(
        QStringLiteral("当前模式允许执行的语音指令"
                       "（保持唤醒、自动点击为固定操作，始终可用）："), envGroup);
    envHint->setStyleSheet("color: #888; font-size: 11px;");
    envLayout->addWidget(envHint);

    m_commandList = new QListWidget(envGroup);
    m_commandList->setSelectionMode(QAbstractItemView::NoSelection);
    m_commandList->setFocusPolicy(Qt::NoFocus);
    m_commandList->setStyleSheet("QListWidget { font-size: 12px; }");
    envLayout->addWidget(m_commandList, 1);
    mainLayout->addWidget(envGroup, 1);

    // === Version ===
    mainLayout->addWidget(new QFrame(this));
    m_versionLabel = new QLabel(this);
    m_versionLabel->setStyleSheet(
        "font-size: 11px; color: #888; padding: 4px 6px; "
        "border: 1px solid #eee; border-radius: 3px;");
    m_versionLabel->setText(QStringLiteral("固件版本: 未获取"));
    mainLayout->addWidget(m_versionLabel);

    setVoiceConfiguration({}, {});
}

void DeviceStatusWidget::setDeviceVersion(const DeviceVersionInfo &version)
{
    m_versionLabel->setText(
        QStringLiteral("固件版本: %1  v%2")
            .arg(version.typeName(), version.versionString()));
}

void DeviceStatusWidget::setVoiceConfiguration(
    const QList<VoiceCommandInfo> &commands,
    const QList<VoiceModeInfo> &modes)
{
    m_commands = commands;
    m_modes = modes;
    if (m_activeMode < 0 || m_activeMode >= m_modes.size())
        m_activeMode = 0;
    refreshModeList();
    refreshEnvironment();
}

void DeviceStatusWidget::setActiveVoiceMode(int index)
{
    if (m_modes.isEmpty())
        m_activeMode = 0;
    else if (index < 0 || index >= m_modes.size())
        m_activeMode = 0;
    else
        m_activeMode = index;

    refreshModeList();
    refreshEnvironment();
}

void DeviceStatusWidget::setVoiceModeName(const QString &name)
{
    if (name.isEmpty())
        m_voiceModeLabel->setText(QStringLiteral("语音模式: --"));
    else
        m_voiceModeLabel->setText(QStringLiteral("语音模式: %1").arg(name));
}

QString DeviceStatusWidget::commandName(uint8_t index) const
{
    for (const auto &command : m_commands) {
        if (command.index == index)
            return command.asr;
    }
    return QStringLiteral("语音指令 %1").arg(index + 1);
}

void DeviceStatusWidget::refreshModeList()
{
    const QSignalBlocker blocker(m_modeCombo);
    m_modeCombo->clear();

    if (m_modes.isEmpty()) {
        m_modeCombo->addItem(QStringLiteral("全部指令（未配置工作模式）"));
        m_modeCombo->setCurrentIndex(0);
        m_modeSummary->setText(
            QStringLiteral("未配置工作模式，下面列出全部语音指令。"));
        setVoiceModeName(QStringLiteral("未配置（全部指令生效）"));
        return;
    }

    for (int i = 0; i < m_modes.size(); ++i) {
        const QString name = commandName(m_modes[i].triggerIndex);
        m_modeCombo->addItem(QStringLiteral("%1. %2").arg(i + 1).arg(name));
    }
    if (m_activeMode < 0 || m_activeMode >= m_modes.size())
        m_activeMode = 0;
    m_modeCombo->setCurrentIndex(m_activeMode);

    const QString activeName = commandName(m_modes[m_activeMode].triggerIndex);
    m_modeSummary->setText(
        QStringLiteral("已配置 %1 个工作模式；当前：%2")
            .arg(m_modes.size()).arg(activeName));
    setVoiceModeName(activeName);
}

void DeviceStatusWidget::refreshEnvironment()
{
    m_commandList->clear();

    if (m_modes.isEmpty()) {
        for (const auto &command : m_commands)
            m_commandList->addItem(command.asr);
        if (m_commands.isEmpty())
            m_commandList->addItem(QStringLiteral("尚未读取语音指令"));
        return;
    }

    if (m_activeMode < 0 || m_activeMode >= m_modes.size())
        m_activeMode = 0;

    const uint64_t mask = m_modes[m_activeMode].memberMask;
    int count = 0;
    for (const auto &command : m_commands) {
        if (command.index < 64 && ((mask >> command.index) & 1ULL)) {
            m_commandList->addItem(command.asr);
            ++count;
        }
    }
    if (count == 0)
        m_commandList->addItem(QStringLiteral("当前模式未配置任何指令"));
}
