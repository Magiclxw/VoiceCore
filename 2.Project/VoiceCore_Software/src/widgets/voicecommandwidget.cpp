#include "voicecommandwidget.h"
#include "voiceactiondialog.h"
#include "voicemodedialog.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QTableWidgetItem>
#include <QFont>
#include <algorithm>

VoiceCommandWidget::VoiceCommandWidget(QWidget *parent)
    : QWidget(parent)
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(4, 4, 4, 4);
    mainLayout->setSpacing(4);

    // === Top bar ===
    auto *topBar = new QHBoxLayout();
    topBar->setSpacing(6);

    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setPlaceholderText(QStringLiteral("搜索语音指令"));
    m_searchEdit->setClearButtonEnabled(true);
    m_searchEdit->setMinimumHeight(28);
    m_searchEdit->setStyleSheet(
        "QLineEdit { padding: 2px 6px; border: 1px solid #ccc; "
        "border-radius: 3px; font-size: 12px; }");
    topBar->addWidget(m_searchEdit, 1);

    m_modeBtn = new QPushButton(QStringLiteral("模式"), this);
    m_modeBtn->setToolTip(QStringLiteral("配置语音模式及每个模式包含的指令"));
    m_modeBtn->setStyleSheet(
        "QPushButton { padding: 4px 8px; font-size: 11px; font-weight: bold; "
        "color: #6a1b9a; }");
    topBar->addWidget(m_modeBtn);

    m_autoClickBtn = new QPushButton(QStringLiteral("自动点击"), this);
    m_autoClickBtn->setToolTip(
        QStringLiteral("配置自动点击模式（仅对“自动点击模式”语音指令生效）"));
    m_autoClickBtn->setStyleSheet(
        "QPushButton { padding: 4px 6px; font-size: 11px; font-weight: bold; "
        "color: #ef6c00; }");
    topBar->addWidget(m_autoClickBtn);

    m_syncBtn = new QPushButton(QStringLiteral("同步"), this);
    m_syncBtn->setToolTip(QStringLiteral("从设备重新读取全部语音指令和自定义操作"));
    m_syncBtn->setStyleSheet(
        "QPushButton { padding: 4px 10px; font-size: 11px; font-weight: bold; "
        "color: #1565c0; }");
    topBar->addWidget(m_syncBtn);

    m_versionBtn = new QPushButton(QStringLiteral("版本"), this);
    m_versionBtn->setToolTip(QStringLiteral("获取设备固件版本信息"));
    m_versionBtn->setStyleSheet(
        "QPushButton { padding: 4px 10px; font-size: 11px; font-weight: bold; "
        "color: #2e7d32; }");
    topBar->addWidget(m_versionBtn);

    mainLayout->addLayout(topBar);

    // === Stats and file actions ===
    auto *statsRow = new QHBoxLayout();
    statsRow->setSpacing(4);
    m_statsLabel = new QLabel(this);
    m_statsLabel->setStyleSheet("color: #888; font-size: 11px; padding: 2px 4px;");
    statsRow->addWidget(m_statsLabel, 1);

    m_importConfigBtn = new QPushButton(QStringLiteral("导入配置"), this);
    m_importConfigBtn->setToolTip(
        QStringLiteral("从配置文件恢复匹配语音指令的操作"));
    m_importConfigBtn->setStyleSheet(
        "QPushButton { padding: 2px 6px; font-size: 10px; color: #00695c; }");
    statsRow->addWidget(m_importConfigBtn);

    m_exportConfigBtn = new QPushButton(QStringLiteral("导出配置"), this);
    m_exportConfigBtn->setToolTip(
        QStringLiteral("把设备中读取到的语音指令配置保存到文件"));
    m_exportConfigBtn->setStyleSheet(
        "QPushButton { padding: 2px 6px; font-size: 10px; color: #00695c; }");
    statsRow->addWidget(m_exportConfigBtn);

    mainLayout->addLayout(statsRow);

    // === Command table ===
    m_table = new QTableWidget(this);
    m_table->setColumnCount(3);
    m_table->setHorizontalHeaderLabels({QStringLiteral("语音指令"),
                                        QStringLiteral("执行操作"),
                                        QStringLiteral("编辑")});
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setAlternatingRowColors(true);
    m_table->setShowGrid(false);
    m_table->verticalHeader()->setVisible(false);
    m_table->verticalHeader()->setDefaultSectionSize(34);
    m_table->horizontalHeader()->setStretchLastSection(false);
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Fixed);
    m_table->horizontalHeader()->resizeSection(2, 48);
    m_table->setStyleSheet(
        "QTableWidget { border: 1px solid #ddd; background: #fff; color: #333; "
        "font-size: 12px; }"
        "QTableWidget::item { padding: 3px 4px; }"
        "QTableWidget::item:selected { background: #e3f2fd; color: #1565c0; }");
    m_table->setToolTip(
        QStringLiteral("点击“编辑”为该语音指令配置组合键或宏流程。"));
    mainLayout->addWidget(m_table, 1);

    // === Connections ===
    connect(m_searchEdit, &QLineEdit::textChanged,
            this, &VoiceCommandWidget::onSearchTextChanged);
    connect(m_syncBtn, &QPushButton::clicked,
            this, &VoiceCommandWidget::onSyncClicked);
    connect(m_modeBtn, &QPushButton::clicked,
            this, &VoiceCommandWidget::onModeConfigClicked);
    connect(m_autoClickBtn, &QPushButton::clicked,
            this, &VoiceCommandWidget::onAutoClickConfigClicked);
    connect(m_importConfigBtn, &QPushButton::clicked,
            this, &VoiceCommandWidget::onImportConfigClicked);
    connect(m_exportConfigBtn, &QPushButton::clicked,
            this, &VoiceCommandWidget::onExportConfigClicked);
    connect(m_versionBtn, &QPushButton::clicked,
            this, &VoiceCommandWidget::onVersionClicked);

    setConnected(false);
}

void VoiceCommandWidget::setConnected(bool connected)
{
    m_connected = connected;
    m_syncBtn->setEnabled(connected);
    m_versionBtn->setEnabled(connected);
    m_modeBtn->setEnabled(connected);
    m_autoClickBtn->setEnabled(connected);
    m_importConfigBtn->setEnabled(connected);
    m_exportConfigBtn->setEnabled(connected);

    for (int row = 0; row < m_table->rowCount(); ++row) {
        if (auto *btn = qobject_cast<QPushButton*>(m_table->cellWidget(row, 2)))
            btn->setEnabled(connected);
    }
    updateStats();
}

void VoiceCommandWidget::setDeviceCommands(const QList<VoiceCommandInfo> &commands)
{
    m_commands = commands;
    std::sort(m_commands.begin(), m_commands.end(),
              [](const VoiceCommandInfo &a, const VoiceCommandInfo &b) {
                  return a.index < b.index;
              });
    rebuildTable();
}

void VoiceCommandWidget::setVoiceModes(const QList<VoiceModeInfo> &modes)
{
    m_voiceModes = modes;
}

void VoiceCommandWidget::clearDeviceCommands()
{
    m_commands.clear();
    m_table->setRowCount(0);
    updateStats();
}

bool VoiceCommandWidget::isSystemCommand(const VoiceCommandInfo &command) const
{
    return command.cmd == QStringLiteral("wakeup_uni") ||
           command.cmd == QStringLiteral("exitUni") ||
           command.cmd == QStringLiteral("toKeepAwake") ||
           command.cmd == QStringLiteral("toAutoClick") ||
           command.cmd == QStringLiteral("inputPassword");
}

QString VoiceCommandWidget::actionDescription(const VoiceCommandInfo &command) const
{
    if (command.cmd == QStringLiteral("wakeup_uni") ||
        command.cmd == QStringLiteral("exitUni")) {
        return QStringLiteral("系统指令（不可配置）");
    }
    if (command.cmd == QStringLiteral("toKeepAwake"))
        return QStringLiteral("固定操作：保持唤醒");
    if (command.cmd == QStringLiteral("toAutoClick"))
        return QStringLiteral("固定操作：自动点击");
    if (command.cmd == QStringLiteral("inputPassword"))
        return QStringLiteral("固定操作：解锁电脑");

    if (command.actionType == VOICE_ACTION_DEFAULT)
        return QStringLiteral("设备默认");

    if (!command.actionLoaded)
        return QStringLiteral("自定义（读取中…）");

    if (command.action.actionType == ACTION_COMBO)
        return QStringLiteral("组合键：%1").arg(command.action.description());
    if (command.action.actionType == ACTION_MACRO)
        return QStringLiteral("宏：%1").arg(command.action.description());
    if (command.action.actionType == ACTION_MEDIA)
        return QStringLiteral("多媒体：%1").arg(command.action.description());

    return QStringLiteral("设备默认");
}

void VoiceCommandWidget::rebuildTable()
{
    m_table->setRowCount(0);

    for (const auto &command : m_commands) {
        const int row = m_table->rowCount();
        m_table->insertRow(row);

        auto *voiceItem = new QTableWidgetItem(command.asr);
        voiceItem->setData(Qt::UserRole, static_cast<int>(command.index));
        voiceItem->setToolTip(QStringLiteral("语音指令：%1").arg(command.asr));
        m_table->setItem(row, 0, voiceItem);

        auto *actionItem = new QTableWidgetItem(actionDescription(command));
        actionItem->setToolTip(actionItem->text());
        m_table->setItem(row, 1, actionItem);

        auto *editBtn = new QPushButton(QStringLiteral("编辑"), m_table);
        editBtn->setStyleSheet(
            "QPushButton { padding: 3px 6px; font-size: 11px; }");
        const bool systemCommand = isSystemCommand(command);
        editBtn->setEnabled(m_connected && !systemCommand);
        editBtn->setToolTip(
            systemCommand
                ? QStringLiteral("“%1”为系统固定指令，不可配置").arg(command.asr)
                : QStringLiteral("编辑该语音指令的操作"));
        const uint8_t index = command.index;
        connect(editBtn, &QPushButton::clicked, this, [this, index]() {
            editAction(index);
        });
        m_table->setCellWidget(row, 2, editBtn);
    }

    applyFilter();
    updateStats();
}

void VoiceCommandWidget::editAction(uint8_t commandIndex)
{
    int row = -1;
    for (int i = 0; i < m_commands.size(); ++i) {
        if (m_commands[i].index == commandIndex) {
            row = i;
            break;
        }
    }
    if (row < 0)
        return;
    if (isSystemCommand(m_commands[row]))
        return;
    if (m_actionDialog) {
        m_actionDialog->raise();
        m_actionDialog->activateWindow();
        return;
    }

    KeyAction initial;
    if (m_commands[row].actionType != VOICE_ACTION_DEFAULT &&
        m_commands[row].actionLoaded) {
        initial = m_commands[row].action;
    } else {
        initial.actionType = ACTION_COMBO;
    }

    VoiceActionDialog *dialog =
        new VoiceActionDialog(m_commands[row].asr, initial, this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    m_actionDialog = dialog;
    connect(dialog, &QObject::destroyed, this, [this]() {
        m_actionDialog = nullptr;
    });

    connect(dialog, &QDialog::accepted, this,
            [this, dialog, commandIndex]() {
                int editRow = -1;
                for (int i = 0; i < m_commands.size(); ++i) {
                    if (m_commands[i].index == commandIndex) {
                        editRow = i;
                        break;
                    }
                }
                if (editRow < 0)
                    return;

                const KeyAction action = dialog->action();
                m_commands[editRow].action = action;
                m_commands[editRow].actionLoaded = true;
                if (action.actionType == ACTION_MACRO)
                    m_commands[editRow].actionType = VOICE_ACTION_MACRO;
                else if (action.actionType == ACTION_MEDIA)
                    m_commands[editRow].actionType = VOICE_ACTION_MEDIA;
                else if (action.actionType == ACTION_COMBO)
                    m_commands[editRow].actionType = VOICE_ACTION_COMBO;
                else
                    m_commands[editRow].actionType = VOICE_ACTION_DEFAULT;

                if (editRow < m_table->rowCount()) {
                    if (auto *item = m_table->item(editRow, 1)) {
                        item->setText(actionDescription(m_commands[editRow]));
                        item->setToolTip(item->text());
                    }
                }

                updateStats();
                emit voiceActionChanged(commandIndex, action);
            });

    dialog->show();
    dialog->raise();
    dialog->activateWindow();
}

void VoiceCommandWidget::onSearchTextChanged(const QString &)
{
    applyFilter();
}

void VoiceCommandWidget::applyFilter()
{
    const QString filter = m_searchEdit->text().trimmed().toLower();
    int visible = 0;

    for (int row = 0; row < m_table->rowCount() && row < m_commands.size(); ++row) {
        const auto &command = m_commands[row];
        const bool match = filter.isEmpty()
            || command.asr.toLower().contains(filter)
            || command.cmd.toLower().contains(filter);
        m_table->setRowHidden(row, !match);
        if (match)
            ++visible;
    }

    if (filter.isEmpty()) {
        updateStats();
    } else {
        m_statsLabel->setText(
            QStringLiteral("搜索 \"%1\" - 找到 %2 条指令").arg(filter).arg(visible));
    }
}

void VoiceCommandWidget::updateStats()
{
    if (!m_connected) {
        m_statsLabel->setText(QStringLiteral("未连接设备"));
        return;
    }
    if (m_commands.isEmpty()) {
        m_statsLabel->setText(QStringLiteral("已连接，正在等待设备语音指令…"));
        return;
    }

    int customized = 0;
    for (const auto &command : m_commands) {
        if (command.actionType != VOICE_ACTION_DEFAULT)
            ++customized;
    }

    m_statsLabel->setText(
        QStringLiteral("设备语音指令: %1 条 | 已自定义操作: %2 条")
            .arg(m_commands.size()).arg(customized));
}

void VoiceCommandWidget::onModeConfigClicked()
{
    VoiceModeDialog dialog(m_commands, m_voiceModes, this);
    if (dialog.exec() != QDialog::Accepted)
        return;

    m_voiceModes = dialog.modes();
    emit voiceModesChanged(m_voiceModes);
}

void VoiceCommandWidget::onAutoClickConfigClicked()
{
    emit autoClickConfigRequested();
}

void VoiceCommandWidget::onExportConfigClicked()
{
    emit voiceConfigExportRequested();
}

void VoiceCommandWidget::onImportConfigClicked()
{
    emit voiceConfigImportRequested();
}

void VoiceCommandWidget::onSyncClicked()
{
    emit syncRequested();
}

void VoiceCommandWidget::onVersionClicked()
{
    emit versionRequested();
}
