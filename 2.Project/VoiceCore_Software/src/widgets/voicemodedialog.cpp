#include "voicemodedialog.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QLabel>
#include <QComboBox>
#include <QListWidget>
#include <QPushButton>
#include <QDialogButtonBox>
#include <QMessageBox>
#include <QSignalBlocker>
#include <QSet>

static int popcount64(uint64_t value)
{
    int count = 0;
    while (value) {
        value &= (value - 1);
        ++count;
    }
    return count;
}

VoiceModeDialog::VoiceModeDialog(const QList<VoiceCommandInfo> &commands,
                                 const QList<VoiceModeInfo> &modes,
                                 QWidget *parent)
    : QDialog(parent), m_commands(commands), m_modes(modes)
{
    setWindowTitle(QStringLiteral("语音模式配置"));
    setMinimumSize(620, 640);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 8, 10, 8);
    layout->setSpacing(6);

    auto *hint = new QLabel(
        QStringLiteral("每个模式有一个触发语音指令；说出触发指令后，设备只响应该模式勾选的指令。"
                       "模式触发指令只切换模式，不执行其普通操作。系统在同一时间只处于一个模式。"),
        this);
    hint->setWordWrap(true);
    hint->setStyleSheet("color: #888; font-size: 11px;");
    layout->addWidget(hint);

    // === Mode list ===
    auto *modeGroup = new QGroupBox(QStringLiteral("模式列表"), this);
    auto *modeLayout = new QVBoxLayout(modeGroup);
    m_modeList = new QListWidget(modeGroup);
    m_modeList->setMinimumHeight(90);
    m_modeList->setMaximumHeight(130);
    m_modeList->setStyleSheet("QListWidget { font-size: 12px; }");
    modeLayout->addWidget(m_modeList);

    auto *modeBtnRow = new QHBoxLayout();
    m_addBtn = new QPushButton(QStringLiteral("＋ 添加模式"), modeGroup);
    m_removeBtn = new QPushButton(QStringLiteral("－ 删除模式"), modeGroup);
    modeBtnRow->addWidget(m_addBtn);
    modeBtnRow->addWidget(m_removeBtn);
    modeBtnRow->addStretch();
    modeLayout->addLayout(modeBtnRow);
    layout->addWidget(modeGroup);

    // === Mode editor ===
    auto *editGroup = new QGroupBox(QStringLiteral("模式设置"), this);
    auto *editLayout = new QVBoxLayout(editGroup);

    auto *triggerRow = new QHBoxLayout();
    triggerRow->addWidget(new QLabel(QStringLiteral("触发语音:"), editGroup));
    m_triggerCombo = new QComboBox(editGroup);
    for (const auto &command : m_commands) {
        if (isSystemCommand(command))
            continue;
        m_triggerCombo->addItem(commandText(command.index),
                                static_cast<int>(command.index));
    }
    triggerRow->addWidget(m_triggerCombo, 1);
    editLayout->addLayout(triggerRow);

    editLayout->addWidget(new QLabel(QStringLiteral("包含的语音指令:"), editGroup));
    m_memberList = new QListWidget(editGroup);
    m_memberList->setMinimumHeight(260);
    m_memberList->setStyleSheet("QListWidget { font-size: 12px; }");
    for (const auto &command : m_commands) {
        if (isSystemCommand(command))
            continue;
        auto *item = new QListWidgetItem(commandText(command.index), m_memberList);
        item->setData(Qt::UserRole, static_cast<int>(command.index));
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(Qt::Unchecked);
    }
    editLayout->addWidget(m_memberList, 1);

    auto *memberBtnRow = new QHBoxLayout();
    m_selectAllBtn = new QPushButton(QStringLiteral("全选"), editGroup);
    m_selectNoneBtn = new QPushButton(QStringLiteral("全不选"), editGroup);
    memberBtnRow->addWidget(m_selectAllBtn);
    memberBtnRow->addWidget(m_selectNoneBtn);
    memberBtnRow->addStretch();
    editLayout->addLayout(memberBtnRow);
    layout->addWidget(editGroup, 1);

    m_hint = new QLabel(this);
    m_hint->setStyleSheet("color: #888; font-size: 11px;");
    layout->addWidget(m_hint);

    auto *buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    if (auto *ok = buttons->button(QDialogButtonBox::Ok))
        ok->setText(QStringLiteral("保存"));
    if (auto *cancel = buttons->button(QDialogButtonBox::Cancel))
        cancel->setText(QStringLiteral("取消"));
    connect(buttons, &QDialogButtonBox::accepted,
            this, &VoiceModeDialog::onAccept);
    connect(buttons, &QDialogButtonBox::rejected,
            this, &QDialog::reject);
    layout->addWidget(buttons);

    connect(m_modeList, &QListWidget::currentRowChanged,
            this, &VoiceModeDialog::onModeSelected);
    connect(m_addBtn, &QPushButton::clicked,
            this, &VoiceModeDialog::onAddMode);
    connect(m_removeBtn, &QPushButton::clicked,
            this, &VoiceModeDialog::onRemoveMode);
    connect(m_triggerCombo, &QComboBox::currentIndexChanged,
            this, &VoiceModeDialog::onTriggerChanged);
    connect(m_memberList, &QListWidget::itemChanged,
            this, &VoiceModeDialog::onMemberItemChanged);
    connect(m_selectAllBtn, &QPushButton::clicked,
            this, &VoiceModeDialog::onSelectAll);
    connect(m_selectNoneBtn, &QPushButton::clicked,
            this, &VoiceModeDialog::onSelectNone);

    rebuildModeList(m_modes.isEmpty() ? -1 : 0);
    refreshEditorEnabled();
}

QString VoiceModeDialog::commandText(uint8_t index) const
{
    for (const auto &command : m_commands) {
        if (command.index == index)
            return command.asr;
    }
    return QStringLiteral("语音指令 #%1").arg(index + 1);
}

bool VoiceModeDialog::isSystemCommand(const VoiceCommandInfo &command) const
{
    return command.cmd == QStringLiteral("wakeup_uni") ||
           command.cmd == QStringLiteral("exitUni") ||
           command.cmd == QStringLiteral("toKeepAwake") ||
           command.cmd == QStringLiteral("toAutoClick") ||
           command.cmd == QStringLiteral("inputPassword");
}

void VoiceModeDialog::rebuildModeList(int selectRow)
{
    m_updating = true;
    {
        const QSignalBlocker blocker(m_modeList);
        m_modeList->clear();
        for (int i = 0; i < m_modes.size(); ++i) {
            auto *item = new QListWidgetItem(m_modeList);
            const QString trigger = commandText(m_modes[i].triggerIndex);
            const int count = popcount64(m_modes[i].memberMask);
            item->setText(QStringLiteral("模式 %1：%2（%3 条指令）")
                              .arg(i + 1).arg(trigger).arg(count));
        }
    }
    m_updating = false;

    if (selectRow >= 0 && selectRow < m_modes.size()) {
        m_modeList->setCurrentRow(selectRow);
        loadModeEditor(selectRow);
    } else if (m_modes.isEmpty()) {
        m_modeList->setCurrentRow(-1);
    }
    refreshEditorEnabled();
}

void VoiceModeDialog::loadModeEditor(int row)
{
    if (row < 0 || row >= m_modes.size()) {
        refreshEditorEnabled();
        return;
    }

    m_updating = true;
    const int triggerPos = m_triggerCombo->findData(
        static_cast<int>(m_modes[row].triggerIndex));
    if (triggerPos >= 0)
        m_triggerCombo->setCurrentIndex(triggerPos);

    const QSignalBlocker blocker(m_memberList);
    for (int i = 0; i < m_memberList->count(); ++i) {
        QListWidgetItem *item = m_memberList->item(i);
        const int commandIndex = item->data(Qt::UserRole).toInt();
        const bool checked = commandIndex >= 0 && commandIndex < 64 &&
            ((m_modes[row].memberMask >> commandIndex) & 1ULL);
        item->setCheckState(checked ? Qt::Checked : Qt::Unchecked);
    }
    m_updating = false;
    refreshEditorEnabled();
}

void VoiceModeDialog::onModeSelected(int row)
{
    if (m_updating)
        return;
    loadModeEditor(row);
    updateModeLabel(row);
}

void VoiceModeDialog::updateModeLabel(int row)
{
    if (row < 0 || row >= m_modes.size() || row >= m_modeList->count())
        return;
    auto *item = m_modeList->item(row);
    const QString trigger = commandText(m_modes[row].triggerIndex);
    const int count = popcount64(m_modes[row].memberMask);
    item->setText(QStringLiteral("模式 %1：%2（%3 条指令）")
                      .arg(row + 1).arg(trigger).arg(count));
}

void VoiceModeDialog::onAddMode()
{
    if (m_modes.size() >= VOICE_MODE_MAX) {
        QMessageBox::information(this, windowTitle(),
            QStringLiteral("最多支持 %1 个模式。").arg(VOICE_MODE_MAX));
        return;
    }

    QSet<int> usedTriggers;
    for (const auto &mode : m_modes)
        usedTriggers.insert(mode.triggerIndex);

    int candidate = -1;
    for (const auto &command : m_commands) {
        if (isSystemCommand(command))
            continue;
        if (!usedTriggers.contains(command.index)) {
            candidate = command.index;
            break;
        }
    }
    if (candidate < 0) {
        QMessageBox::information(this, windowTitle(),
            QStringLiteral("没有可用的触发语音指令。"));
        return;
    }

    VoiceModeInfo mode;
    mode.index = static_cast<uint8_t>(m_modes.size());
    mode.triggerIndex = static_cast<uint8_t>(candidate);
    mode.memberMask = 0;
    m_modes.append(mode);
    for (int i = 0; i < m_modes.size(); ++i) {
        m_modes[i].index = static_cast<uint8_t>(i);
        m_modes[i].total = static_cast<uint8_t>(m_modes.size());
    }
    rebuildModeList(m_modes.size() - 1);
}

void VoiceModeDialog::onRemoveMode()
{
    const int row = m_modeList->currentRow();
    if (row < 0 || row >= m_modes.size())
        return;
    m_modes.removeAt(row);
    for (int i = 0; i < m_modes.size(); ++i) {
        m_modes[i].index = static_cast<uint8_t>(i);
        m_modes[i].total = static_cast<uint8_t>(m_modes.size());
    }
    rebuildModeList(qMin(row, m_modes.size() - 1));
}

void VoiceModeDialog::onTriggerChanged(int)
{
    if (m_updating)
        return;
    const int row = m_modeList->currentRow();
    if (row < 0 || row >= m_modes.size())
        return;
    m_modes[row].triggerIndex = static_cast<uint8_t>(
        m_triggerCombo->currentData().toInt());
    updateModeLabel(row);
}

void VoiceModeDialog::onMemberItemChanged(QListWidgetItem *item)
{
    if (m_updating || !item)
        return;
    const int row = m_modeList->currentRow();
    if (row < 0 || row >= m_modes.size())
        return;

    const int commandIndex = item->data(Qt::UserRole).toInt();
    if (commandIndex < 0 || commandIndex >= 64)
        return;
    if (item->checkState() == Qt::Checked)
        m_modes[row].memberMask |= (1ULL << commandIndex);
    else
        m_modes[row].memberMask &= ~(1ULL << commandIndex);
    updateModeLabel(row);
}

void VoiceModeDialog::onSelectAll()
{
    const int row = m_modeList->currentRow();
    if (row < 0 || row >= m_modes.size())
        return;

    m_updating = true;
    const QSignalBlocker blocker(m_memberList);
    uint64_t mask = 0;
    for (int i = 0; i < m_memberList->count(); ++i) {
        QListWidgetItem *item = m_memberList->item(i);
        item->setCheckState(Qt::Checked);
        const int commandIndex = item->data(Qt::UserRole).toInt();
        if (commandIndex >= 0 && commandIndex < 64)
            mask |= (1ULL << commandIndex);
    }
    m_updating = false;
    m_modes[row].memberMask = mask;
    updateModeLabel(row);
}

void VoiceModeDialog::onSelectNone()
{
    const int row = m_modeList->currentRow();
    if (row < 0 || row >= m_modes.size())
        return;

    m_updating = true;
    const QSignalBlocker blocker(m_memberList);
    for (int i = 0; i < m_memberList->count(); ++i)
        m_memberList->item(i)->setCheckState(Qt::Unchecked);
    m_updating = false;
    m_modes[row].memberMask = 0;
    updateModeLabel(row);
}

void VoiceModeDialog::refreshEditorEnabled()
{
    const int row = m_modeList->currentRow();
    const bool hasMode = row >= 0 && row < m_modes.size();
    m_triggerCombo->setEnabled(hasMode);
    m_memberList->setEnabled(hasMode);
    m_selectAllBtn->setEnabled(hasMode);
    m_selectNoneBtn->setEnabled(hasMode);
    m_removeBtn->setEnabled(hasMode);
    m_addBtn->setEnabled(m_modes.size() < VOICE_MODE_MAX);

    if (hasMode) {
        m_hint->setText(
            QStringLiteral("模式 %1：说出触发语音后，设备只执行勾选的指令。")
                .arg(row + 1));
    } else {
        m_hint->setText(QStringLiteral("尚未配置模式，所有语音指令都会生效。"));
    }
}

void VoiceModeDialog::onAccept()
{
    QSet<int> triggers;
    for (int i = 0; i < m_modes.size(); ++i) {
        const int trigger = m_modes[i].triggerIndex;
        if (trigger < 0 || trigger == 0xFF) {
            QMessageBox::warning(this, windowTitle(),
                QStringLiteral("模式 %1 没有有效的触发语音。").arg(i + 1));
            return;
        }
        if (triggers.contains(trigger)) {
            QMessageBox::warning(this, windowTitle(),
                QStringLiteral("多个模式使用了同一个触发语音，请修改。"));
            return;
        }
        triggers.insert(trigger);
        m_modes[i].index = static_cast<uint8_t>(i);
        m_modes[i].total = static_cast<uint8_t>(m_modes.size());
    }

    if (m_modes.isEmpty()) {
        const auto reply = QMessageBox::question(this, windowTitle(),
            QStringLiteral("没有配置任何模式，所有语音指令都会生效。是否保存？"),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (reply != QMessageBox::Yes)
            return;
    }

    accept();
}
