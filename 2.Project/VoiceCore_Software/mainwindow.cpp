#include "mainwindow.h"
#include "src/widgets/autoclickdialog.h"
#include "src/widgets/cloudbuilddialog.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QButtonGroup>
#include <QMessageBox>
#include <QFileDialog>
#include <QFile>
#include <QApplication>
#include <QStatusBar>
#include <QTimer>
#include <QFont>
#include <QFrame>
#include <QScrollArea>
#include <QFileInfo>
#include <QCoreApplication>
#include <QIcon>
#include <QPixmap>
#include <QProcess>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

static bool isFixedVoiceCommand(const QString &cmd)
{
    return cmd == QStringLiteral("wakeup_uni") ||
           cmd == QStringLiteral("exitUni") ||
           cmd == QStringLiteral("toKeepAwake") ||
           cmd == QStringLiteral("toAutoClick") ||
           cmd == QStringLiteral("inputPassword");
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), m_currentCategory(0)
{
    setWindowTitle(QStringLiteral("VoiceCore"));
    setFixedSize(380, 620);
    // setMinimumSize(400, 480);
    setWindowIcon(QIcon(":/res/icon.png"));

    qRegisterMetaType<DeviceEntry>("DeviceEntry");
    m_hidManager = new HidManager(this);

    m_startupTimeout = new QTimer(this);
    m_startupTimeout->setSingleShot(true);

    m_voiceCommandTimer = new QTimer(this);
    m_voiceCommandTimer->setSingleShot(true);
    connect(m_voiceCommandTimer, &QTimer::timeout,
            this, &MainWindow::onVoiceCommandTimeout);
    connect(m_startupTimeout, &QTimer::timeout, this, [this]() {
        if (!m_startupFinished &&
            (m_voiceCommandSyncActive || !m_configReadDone)) {
            if (m_startupTimeoutExtensions < 2) {
                ++m_startupTimeoutExtensions;
                m_startupTimeout->start(12000);
                return;
            }
            // Do not leave the loading screen up forever, but stop any
            // voice-command enumeration that is still trickling in.
            m_voiceCommandSyncActive = false;
            m_voiceCommandSyncAborted = true;
        }
        finishStartup(QStringLiteral("部分设备信息读取超时"));
    });

    setupStyle();
    setupUI();
    setupConnections();

    for (int i = 0; i < TOTAL_BUTTONS; ++i) {
        m_actions[i].buttonId = static_cast<uint8_t>(i);
        m_actions[i].actionType = fixedTypeForId(i);
        m_actions[i].enabled = false;
    }
    m_configsPending = 0;

    applyActionsToWidgets();
    rebuildItemCombo();

    statusBar()->showMessage(QStringLiteral("就绪"), 3000);
    QTimer::singleShot(200, this, &MainWindow::tryAutoConnect);

    // Voice commands are provided by the device after connecting.
    m_voiceCmdWidget->setConnected(false);
}

MainWindow::~MainWindow() = default;

// ============================================================
// Helpers
// ============================================================
int MainWindow::currentItemLocalIndex() const
{
    return m_itemCombo->currentData().toInt();
}

int MainWindow::currentItemGlobalId() const
{
    return m_currentCategory * BUTTONS_PER_CATEGORY + currentItemLocalIndex();
}

// ============================================================
// Style
// ============================================================
void MainWindow::setupStyle()
{
    setStyleSheet(R"(
        QMainWindow { background-color: #f5f5f5; }
        QTabWidget::pane {
            border: 1px solid #ddd;
            border-top: none;
            background: #fff;
            color: #333;
        }
        QTabBar::tab {
            padding: 5px 12px;
            margin-right: 2px;
            border: 1px solid #ddd;
            border-bottom: none;
            border-radius: 4px 4px 0 0;
            background: #eee;
            color: #333;
            font-size: 12px;
        }
        QTabBar::tab:selected {
            background: #fff;
            color: #111;
            font-weight: bold;
        }
        QPushButton {
            padding: 4px 8px;
            border: 1px solid #ccc;
            border-radius: 3px;
            background: #fafafa;
            color: #333;
            font-size: 12px;
        }
        QPushButton:hover { background: #e8e8e8; border-color: #aaa; }
        QPushButton:pressed { background: #ddd; }
        QComboBox {
            padding: 3px 6px;
            border: 1px solid #ccc;
            border-radius: 3px;
            background: #fff;
            color: #333;
            font-size: 12px;
            min-height: 22px;
        }
        QComboBox::drop-down {
            width: 20px;
        }
        QComboBox QAbstractItemView {
            background: #fff;
            color: #333;
            selection-background-color: #1976d2;
            selection-color: white;
            border: 1px solid #ccc;
            outline: none;
        }

        QSpinBox {
            padding: 2px 4px;
            border: 1px solid #ccc;
            border-radius: 3px;
            background: #fff;
            color: #333;
            font-size: 12px;
            min-height: 22px;
        }
        /* Explicitly stack the spin buttons vertically. Without this the
           Windows 11 style lays them out side by side, and the internal
           QLineEdit covers the up-button, making clicks on it ineffective. */
        QSpinBox::up-button {
            subcontrol-origin: border;
            subcontrol-position: top right;
        }
        QSpinBox::down-button {
            subcontrol-origin: border;
            subcontrol-position: bottom right;
        }

        QCheckBox { font-size: 12px; color: #333; spacing: 4px; }
        QRadioButton { font-size: 12px; color: #333; spacing: 4px; }
        QLabel { font-size: 12px; color: #333; }
        QGroupBox {
            font-weight: bold;
            color: #333;
            background: #fff;
            border: 1px solid #ddd;
            border-radius: 4px;
            margin-top: 6px;
            padding-top: 14px;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            left: 10px;
            padding: 0 4px;
            color: #333;
        }
        QStatusBar { font-size: 11px; color: #666; }
        QScrollBar:vertical {
            width: 8px; background: #f5f5f5;
        }
        QScrollBar::handle:vertical {
            background: #ccc; border-radius: 4px; min-height: 24px;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
    )");
}

// ============================================================
// UI
// ============================================================
void MainWindow::setupUI()
{
    auto *central = new QWidget(this);
    setCentralWidget(central);
    auto *rootLayout = new QVBoxLayout(central);
    rootLayout->setSpacing(3);
    rootLayout->setContentsMargins(4, 4, 4, 4);

    m_tabWidget = new QTabWidget(this);

    // ===== Tab 1: 设备状态 =====
    auto *statusTab = new QWidget();
    auto *stl = new QVBoxLayout(statusTab);
    stl->setContentsMargins(4, 4, 4, 4);
    m_statusWidget = new DeviceStatusWidget(statusTab);
    stl->addWidget(m_statusWidget);
    m_tabWidget->addTab(statusTab, QStringLiteral("设备状态"));

    // ===== Hidden key configuration backend (no UI tab) =====
    auto *configTab = new QWidget(central);
    configTab->hide();
    auto *cl = new QVBoxLayout(configTab);
    cl->setSpacing(6);
    cl->setContentsMargins(8, 8, 8, 8);

    // --- Category row ---
    auto *catRow = new QHBoxLayout();
    catRow->setSpacing(4);
    QStringList catNames = { "组合键", "宏", "自动点击" };
    for (int i = 0; i < CATEGORY_TAB_COUNT; ++i) {
        m_catButtons[i] = new QPushButton(catNames[i], configTab);
        m_catButtons[i]->setCheckable(true);
        m_catButtons[i]->setMinimumHeight(30);
        m_catButtons[i]->setStyleSheet(
            "QPushButton { padding: 5px 0; font-weight: bold; font-size: 12px; "
            "color: #333; "
            "border: 1px solid #ccc; border-radius: 4px; background: #eee; }"
            "QPushButton:checked { background: #1976d2; color: white; "
            "border-color: #1565c0; }");
        catRow->addWidget(m_catButtons[i]);
    }
    m_catButtons[0]->setChecked(true);
    cl->addLayout(catRow);

    // --- Category summary ---
    m_catSummary = new QLabel(configTab);
    m_catSummary->setStyleSheet("color: #888; font-size: 11px; padding-left: 2px;");
    cl->addWidget(m_catSummary);

    // --- Item combo ---
    m_itemCombo = new QComboBox(configTab);
    m_itemCombo->setMinimumHeight(28);
    cl->addWidget(m_itemCombo);

    // --- Separator ---
    auto *sep = new QFrame(configTab);
    sep->setFrameShape(QFrame::HLine);
    sep->setFrameShadow(QFrame::Sunken);
    cl->addWidget(sep);

    // --- Config pages ---
    m_configStack = new QStackedWidget(configTab);
    for (int i = 0; i < TOTAL_BUTTONS; ++i) {
        m_configWidgets[i] = new KeyConfigWidget(static_cast<uint8_t>(i), configTab);
        m_configStack->addWidget(m_configWidgets[i]);
    }
    cl->addWidget(m_configStack, 1);

    // ===== Tab 2: 语音指令 =====
    auto *voiceTab = new QWidget();
    auto *vl = new QVBoxLayout(voiceTab);
    vl->setContentsMargins(4, 4, 4, 4);
    m_voiceCmdWidget = new VoiceCommandWidget(voiceTab);
    vl->addWidget(m_voiceCmdWidget);
    m_tabWidget->addTab(voiceTab, QStringLiteral("语音指令"));

    // ===== Tab 3: 设置 =====
    auto *settingsTab = new QWidget();
    auto *sl = new QVBoxLayout(settingsTab);
    sl->setContentsMargins(6, 6, 6, 6);
    m_devicePanel = new DevicePanel(m_hidManager, settingsTab);
    sl->addWidget(m_devicePanel);
    sl->addStretch();
    m_tabWidget->addTab(settingsTab, QStringLiteral("设置"));

    // ===== Tab 4: 关于 =====
    auto *aboutTab = new QWidget();
    auto *aboutLayout = new QVBoxLayout(aboutTab);
    aboutLayout->setSpacing(10);
    aboutLayout->setContentsMargins(24, 20, 24, 20);

    auto *aboutTitle = new QLabel(QStringLiteral("VoiceCore"), aboutTab);
    QFont aboutTitleFont = aboutTitle->font();
    aboutTitleFont.setPointSize(22);
    aboutTitleFont.setBold(true);
    aboutTitle->setFont(aboutTitleFont);
    aboutTitle->setAlignment(Qt::AlignCenter);
    aboutTitle->setStyleSheet("color: #1976d2;");
    aboutLayout->addWidget(aboutTitle);

    auto *aboutSub = new QLabel(
        QStringLiteral("VoiceCore是一个语音键鼠外设，用户通过语音说出控制指令后，\n设备会做出相应的操作，如输入快捷键、自动点击、宏操作等。"), aboutTab);
    aboutSub->setAlignment(Qt::AlignCenter);
    aboutSub->setStyleSheet("color: #666; font-size: 11px;");
    aboutLayout->addWidget(aboutSub);

    auto *aboutSep = new QFrame(aboutTab);
    aboutSep->setFrameShape(QFrame::HLine);
    aboutSep->setFrameShadow(QFrame::Sunken);
    aboutSep->setStyleSheet("color: #ddd;");
    aboutLayout->addWidget(aboutSep);

    auto makeAboutRow = [aboutTab](const QString &label, const QString &value) {
        auto *row = new QWidget(aboutTab);
        auto *hl = new QHBoxLayout(row);
        hl->setContentsMargins(0, 0, 0, 0);
        auto *lb = new QLabel(label, row);
        lb->setFixedWidth(70);
        lb->setStyleSheet("color: #888; font-size: 12px;");
        hl->addWidget(lb);
        auto *vb = new QLabel(value, row);
        vb->setWordWrap(true);
        vb->setOpenExternalLinks(true);
        vb->setStyleSheet("color: #333; font-size: 12px;");
        hl->addWidget(vb, 1);
        return row;
    };

    aboutLayout->addWidget(makeAboutRow(
        QStringLiteral("开发者："), QStringLiteral("Magic")));
    aboutLayout->addWidget(makeAboutRow(
        QStringLiteral("GitHub："),
        QStringLiteral("<a href=\"https://github.com/Magiclxw/VoiceCore\" "
                       "style=\"color:#1976d2;text-decoration:none;\">"
                       "github.com/Magiclxw/VoiceCore</a>")));
    aboutLayout->addWidget(makeAboutRow(
        QStringLiteral("OSHWHub："),
        QStringLiteral("<a href=\"https://oshwhub.com/magiclx/project_xlrplkhx\" "
                       "style=\"color:#1976d2;text-decoration:none;\">"
                       "oshwhub.com/magiclx/project_xlrplkhx</a>")));
    aboutLayout->addWidget(makeAboutRow(
        QStringLiteral("邮箱："),
        QStringLiteral("<a href=\"mailto:magic_Linxi@163.com\" "
                       "style=\"color:#1976d2;text-decoration:none;\">"
                       "magic_Linxi@163.com</a>")));

    // --- Bilibili QR code ---
    auto *biliLabel = new QLabel(aboutTab);
    QPixmap biliPix(QStringLiteral(":/res/bilibili.jpg"));
    if (!biliPix.isNull()) {
        biliLabel->setPixmap(biliPix.scaled(340, 400, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    } else {
        biliLabel->setText(QStringLiteral("[二维码未找到]"));
    }
    biliLabel->setAlignment(Qt::AlignCenter);
    biliLabel->setToolTip(QStringLiteral("Bilibili 扫码关注"));
    aboutLayout->addWidget(biliLabel);

    aboutLayout->addStretch();
    m_tabWidget->addTab(aboutTab, QStringLiteral("关于"));

    rootLayout->addWidget(m_tabWidget, 1);
}

// ============================================================
// Connections
// ============================================================
void MainWindow::setupConnections()
{
    // Category buttons — connect each individually with stored index
    for (int i = 0; i < CATEGORY_TAB_COUNT; ++i) {
        connect(m_catButtons[i], &QPushButton::clicked, this, [this, i]() {
            // Uncheck others
            for (int j = 0; j < CATEGORY_TAB_COUNT; ++j)
                if (j != i) m_catButtons[j]->setChecked(false);
            m_catButtons[i]->setChecked(true);
            onCategoryClicked(i);
        });
    }

    // Item combo — Qt 6.11 only has the int overload, no QOverload needed
    connect(m_itemCombo, &QComboBox::currentIndexChanged,
            this, &MainWindow::onItemSelected);

    // Config changes
    for (int i = 0; i < TOTAL_BUTTONS; ++i) {
        connect(m_configWidgets[i], &KeyConfigWidget::changed,
                this, &MainWindow::onConfigChanged);

        connect(m_configWidgets[i], &KeyConfigWidget::saveToDeviceRequested,
                this, [this](uint8_t id) {
                    if (m_hidManager->state() != HidManager::Connected) {
                        statusBar()->showMessage(QStringLiteral("未连接设备"), 3000);
                        m_configWidgets[id]->showSavedFeedback(false);
                        return;
                    }
                    KeyAction singleAction = m_configWidgets[id]->action();
                    singleAction.buttonId = id;
                    singleAction.actionType = fixedTypeForId(id);
                    // 转换为每个类型内部从 0 开始的本地 ID
                    uint8_t localId = static_cast<uint8_t>(localIndexForId(id));
                    bool sent = false;
                    switch (singleAction.actionType) {
                    case ACTION_COMBO:
                        sent = m_hidManager->sendSetCombo(localId, singleAction.modifierMask,
                                                           singleAction.comboKeycodes,
                                                           singleAction.comboKeyCount);
                        break;
                    case ACTION_MACRO:
                        sent = m_hidManager->sendSetMacro(localId, singleAction.macroSteps);
                        break;
                    case ACTION_AUTO_CLICK: {
                        uint8_t interval = static_cast<uint8_t>(
                            qBound(0, singleAction.autoClickIntervalMs / 10, 255));
                        sent = m_hidManager->sendSetAutoClick(
                            localId, static_cast<uint8_t>(singleAction.autoClickType),
                            singleAction.autoClickCount, interval,
                            singleAction.autoClickKeycode,
                            singleAction.autoClickMouseButton,
                            singleAction.autoClickTargetX,
                            singleAction.autoClickTargetY,
                            singleAction.autoClickScrollValue);
                        break;
                    }
                    default: break;
                    }
                    m_configWidgets[id]->showSavedFeedback(sent);
                    if (sent) {
                        m_hidManager->sendConfigSuccess();
                        statusBar()->showMessage(
                            QStringLiteral("已发送按键 #%1").arg(id + 1), 2000);
                    }
                });
    }

    // Device panel global actions
    connect(m_devicePanel, &DevicePanel::resetRequested,
            this, &MainWindow::onResetRequested);
    connect(m_devicePanel, &DevicePanel::importRequested,
            this, &MainWindow::onImportRequested);
    connect(m_devicePanel, &DevicePanel::exportRequested,
            this, &MainWindow::onExportRequested);
    connect(m_devicePanel, &DevicePanel::firmwareUpdateRequested,
            this, &MainWindow::onFirmwareUpdateRequested);
    connect(m_devicePanel, &DevicePanel::cloudBuildRequested,
            this, &MainWindow::onCloudBuildRequested);

    // HID
    connect(m_hidManager, &HidManager::frameReceived,
            this, &MainWindow::onFrameReceived);
    connect(m_hidManager, &HidManager::errorOccurred,
            this, &MainWindow::onDeviceError);
    connect(m_hidManager, &HidManager::sendProgress,
            m_devicePanel, &DevicePanel::setProgress);
    connect(m_hidManager, &HidManager::configActionReceived,
            this, [this](const KeyAction &act) {
                uint8_t id = act.buttonId;
                if (id < TOTAL_BUTTONS) {
                    m_actions[id] = act;
                    m_actions[id].actionType = fixedTypeForId(id);
                    m_configsPending--;
                    m_configsPending = qMax(0, m_configsPending);
                }
            });
    connect(m_hidManager, &HidManager::allConfigsReceived,
            this, &MainWindow::onAllConfigsReceived);
    connect(m_hidManager, &HidManager::statusDataReceived, this,
            [this](const DeviceStatus &) {
                markStartupStage(STAGE_STATUS,
                                 QStringLiteral("正在读取设备状态…"));
            });
    connect(m_hidManager, &HidManager::displayModeReceived, this,
            [this](uint8_t) {
                markStartupStage(STAGE_DISPLAY_MODE,
                                 QStringLiteral("正在读取显示模式…"));
            });
    connect(m_hidManager, &HidManager::sleepTimeoutReceived, this,
            [this](uint32_t) {
                markStartupStage(STAGE_SLEEP_TIMEOUT,
                                 QStringLiteral("正在读取休眠设置…"));
            });
    connect(m_voiceCmdWidget, &VoiceCommandWidget::syncRequested,
            this, &MainWindow::onVoiceCommandsRequested);
    connect(m_voiceCmdWidget, &VoiceCommandWidget::voiceActionChanged,
            this, &MainWindow::onVoiceActionChanged);
    connect(m_voiceCmdWidget, &VoiceCommandWidget::voiceModesChanged,
            this, &MainWindow::onVoiceModesChanged);
    connect(m_voiceCmdWidget, &VoiceCommandWidget::autoClickConfigRequested,
            this, &MainWindow::onAutoClickConfigRequested);
    connect(m_voiceCmdWidget, &VoiceCommandWidget::voiceConfigExportRequested,
            this, &MainWindow::onVoiceConfigExportRequested);
    connect(m_voiceCmdWidget, &VoiceCommandWidget::voiceConfigImportRequested,
            this, &MainWindow::onVoiceConfigImportRequested);
    connect(m_voiceCmdWidget, &VoiceCommandWidget::versionRequested,
            this, &MainWindow::onVersionRequested);

    connect(m_hidManager, &HidManager::deviceConnected,
            this, [this](const QString &info) {
                statusBar()->showMessage(QStringLiteral("已连接: %1").arg(info), 5000);
                auto dev = m_hidManager->currentDevice();
                if (!dev.path.isEmpty()) {
                    m_hidManager->saveLastDevicePath(dev.path);
                    m_devicePanel->setStatusMessage(
                        QStringLiteral("已连接 %1").arg(dev.product));
                }
                m_configSyncStarted = false;
                m_configsPerCategory = BUTTONS_PER_CATEGORY;
                m_configsPending = 0;
                m_deviceVersion = DeviceVersionInfo();
                m_versionReceived = false;
                m_configReadDone = false;

                if (!m_startupFinished) {
                    m_startupConnected = true;
                    m_startupStages = 0;
                    m_startupTimeoutExtensions = 0;
                    m_startupElapsed.start();
                    m_startupTimeout->start(9000);
                    emit startupProgress(
                        QStringLiteral("正在读取设备信息…"), 8);
                }

                m_voiceCommands.clear();
                m_voiceCommandTotal = 0;
                m_voiceCommandNext = -1;
                m_voiceActionNext = -1;
                m_voiceCommandSyncActive = false;
                m_voiceCommandSyncAborted = false;
                m_voiceActionChunk.clear();
                m_voiceActionChunkIndex = -1;
                m_voiceActionChunkTotal = 0;
                ++m_voiceImportGeneration;
                m_voiceImportQueue.clear();
                m_voiceImportIndex = 0;
                m_voiceModes.clear();
                m_voiceModeCount = 0;
                m_voiceModeNext = -1;
                m_activeVoiceMode = 0;
                ++m_modeSaveGeneration;
                m_modeSaveQueue.clear();
                m_modeSaveIndex = 0;
                m_voiceCmdWidget->setConnected(true);
                m_voiceCmdWidget->clearDeviceCommands();
                m_voiceCmdWidget->setVoiceModes({});
                m_statusWidget->setVoiceConfiguration({}, {});
                m_statusWidget->setVoiceModeName(QStringLiteral("读取中…"));

                const int generation = ++m_connectionGeneration;

                m_hidManager->sendGetSleepTimeout();
                // Ask for the version first: express devices only support one
                // config per category, so the config sync must wait for it.
                QTimer::singleShot(50, this, &MainWindow::onVersionRequested);
                // Synchronize the device clock with the host's local time.
                QTimer::singleShot(100, m_hidManager, &HidManager::sendSetCurrentTime);
                QTimer::singleShot(300, m_hidManager, &HidManager::sendGetStatus);
                QTimer::singleShot(500, m_hidManager, &HidManager::sendGetDisplayMode);
                QTimer::singleShot(700, this, &MainWindow::requestVoiceCommands);
                // Voice modes and active mode are requested after the command
                // list/action records complete, so startup traffic is serialized.
                // Fallback in case the device never answers GET_VERSION.
                QTimer::singleShot(1500, this, [this, generation]() {
                    if (generation == m_connectionGeneration)
                        startConfigSync();
                });
            });

    connect(m_hidManager, &HidManager::deviceDisconnected,
            this, [this]() {
                ++m_connectionGeneration;  // invalidate pending connect timers
                m_configSyncStarted = false;
                m_configsPending = 0;
                m_versionReceived = false;
                m_configReadDone = false;
                m_voiceCommands.clear();
                m_voiceCommandTotal = 0;
                m_voiceCommandNext = -1;
                m_voiceActionNext = -1;
                m_voiceCommandSyncActive = false;
                m_voiceCommandSyncAborted = false;
                m_voiceActionChunk.clear();
                m_voiceActionChunkIndex = -1;
                m_voiceActionChunkTotal = 0;
                ++m_voiceImportGeneration;
                m_voiceImportQueue.clear();
                m_voiceImportIndex = 0;
                m_voiceModes.clear();
                m_voiceModeCount = 0;
                m_voiceModeNext = -1;
                m_activeVoiceMode = 0;
                ++m_modeSaveGeneration;
                m_modeSaveQueue.clear();
                m_modeSaveIndex = 0;
                m_voiceCmdWidget->setConnected(false);
                m_voiceCmdWidget->clearDeviceCommands();
                m_voiceCmdWidget->setVoiceModes({});
                m_statusWidget->setVoiceConfiguration({}, {});
                m_statusWidget->setVoiceModeName(QString());
                m_devicePanel->setConnected(false);
                m_devicePanel->setStatusMessage(QStringLiteral("正在重连…"));
                statusBar()->showMessage(QStringLiteral("设备已断开，正在自动重连…"));
                if (!m_startupFinished)
                    finishStartup(QStringLiteral("设备连接已断开"));
            });

    connect(m_hidManager, &HidManager::reconnectStarted,
            this, [this]() {
                m_devicePanel->setConnected(false);
                m_devicePanel->setStatusMessage(QStringLiteral("正在重连…"));
                statusBar()->showMessage(QStringLiteral("正在自动重连…"));
            });

    connect(m_hidManager, &HidManager::reconnectProgress,
            this, [this](int attempt, int maxAttempts) {
                statusBar()->showMessage(
                    QStringLiteral("正在重连… (%1/%2)").arg(attempt).arg(maxAttempts));
            });

    connect(m_hidManager, &HidManager::reconnectFailed,
            this, [this](const QString &msg) {
                m_devicePanel->setStatusMessage(QStringLiteral("未连接"));
                statusBar()->showMessage(msg, 5000);
            });
}

int MainWindow::startupStageProgress() const
{
    int done = 0;
    for (quint32 bit = 1u; bit != 0; bit <<= 1) {
        if (m_startupStages & bit)
            ++done;
    }
    return 10 + (80 * done) / 8;
}

void MainWindow::markStartupStage(quint32 stage, const QString &message)
{
    if (m_startupFinished || !m_startupConnected)
        return;

    m_startupStages |= stage;

    int done = 0;
    for (quint32 bit = 1u; bit != 0; bit <<= 1) {
        if (m_startupStages & bit)
            ++done;
    }
    const int value = 10 + (80 * done) / 8;
    emit startupProgress(message, value);
    checkStartupComplete();
}

void MainWindow::checkStartupComplete()
{
    if (m_voiceCommandSyncActive || !m_configReadDone)
        return;
    if ((m_startupStages & STARTUP_ALL_STAGES) == STARTUP_ALL_STAGES)
        finishStartup(QStringLiteral("加载完成"));
}

void MainWindow::finishStartup(const QString &message)
{
    if (m_startupFinished)
        return;

    m_startupFinished = true;
    if (m_startupTimeout)
        m_startupTimeout->stop();
    if (!m_configReadDone)
        m_hidManager->cancelConfigRequests();
    const bool completed = message.contains(QStringLiteral("完成"));
    emit startupProgress(message, completed ? 100 : 99);
    // Keep the final status visible briefly, then switch to the main window.
    const bool connected = m_startupConnected;
    QTimer::singleShot(completed ? 600 : 350, this, [this, connected]() {
        emit startupFinished(connected);
    });
}

// ============================================================
// Auto-connect
// ============================================================
void MainWindow::tryAutoConnect()
{
    emit startupProgress(QStringLiteral("正在查找设备…"), 5);

    const QString lastPath = m_hidManager->loadLastDevicePath();
    if (lastPath.isEmpty()) {
        QTimer::singleShot(600, this, [this]() {
            finishStartup(QStringLiteral("未连接设备"));
        });
        return;
    }

    const auto devices = m_hidManager->enumerateDevices();
    bool found = false;
    for (const auto &dev : devices) {
        if (dev.path != lastPath)
            continue;
        found = true;
        if (m_hidManager->connectToDevice(dev)) {
            m_devicePanel->setConnected(true);
            m_devicePanel->setStatusMessage(
                QStringLiteral("已自动连接 %1").arg(dev.product));
            statusBar()->showMessage(QStringLiteral("已自动连接"), 3000);
            m_startupTimeout->start(9000);
        } else {
            QTimer::singleShot(400, this, [this]() {
                finishStartup(QStringLiteral("设备连接失败"));
            });
        }
        break;
    }

    if (!found) {
        QTimer::singleShot(600, this, [this]() {
            finishStartup(QStringLiteral("未找到上次连接的设备"));
        });
    }
}

// ============================================================
// Version-dependent config count
// ============================================================
int MainWindow::configsPerCategory() const
{
    // Express devices only expose one combo / macro / auto-click config each.
    return (m_deviceVersion.type == VERSION_EXPRESS) ? 1 : BUTTONS_PER_CATEGORY;
}

void MainWindow::startConfigSync()
{
    if (m_configSyncStarted)
        return;
    if (m_hidManager->state() != HidManager::Connected)
        return;

    m_configSyncStarted = true;
    m_configsPerCategory = configsPerCategory();
    m_configsPending = m_configsPerCategory * CATEGORY_COUNT;
    m_configReadDone = false;

    // Collapse each category to a single item on express devices.
    rebuildItemCombo();

    m_hidManager->requestAllConfigs(m_configsPerCategory);

    statusBar()->showMessage(
        m_configsPerCategory == 1
            ? QStringLiteral("极速版：每类仅同步 1 个配置")
            : QStringLiteral("正在同步 %1 个配置…").arg(m_configsPending), 3000);
}

// ============================================================
// Category & Item switching
// ============================================================
void MainWindow::onCategoryClicked(int catIndex)
{
    if (catIndex < 0 || catIndex >= CATEGORY_TAB_COUNT) return;
    m_currentCategory = catIndex;
    rebuildItemCombo();
    // Select first item in this category
    onItemSelected(0);
}

void MainWindow::onItemSelected(int itemIndex)
{
    if (itemIndex < 0) return;
    int globalId = currentItemGlobalId();
    if (globalId >= 0 && globalId < TOTAL_BUTTONS) {
        loadActionsFromWidgets();
        m_configStack->setCurrentIndex(globalId);
    }
}

void MainWindow::rebuildItemCombo()
{
    const int perCategory = configsPerCategory();

    m_itemCombo->blockSignals(true);
    m_itemCombo->clear();

    int startId = m_currentCategory * BUTTONS_PER_CATEGORY;

    QStringList catNames = { "组合键", "宏", "自动点击" };
    m_catSummary->setText(
        m_deviceVersion.type == VERSION_EXPRESS
            ? QStringLiteral("%1（极速版：仅 1 个配置）").arg(catNames[m_currentCategory])
            : catNames[m_currentCategory]);

    for (int j = 0; j < perCategory; ++j) {
        int id = startId + j;
        QString label = QStringLiteral("#%1  %2")
            .arg(j + 1)
            .arg(m_actions[id].description());
        m_itemCombo->addItem(label, j);
    }

    m_itemCombo->blockSignals(false);

    // Set to first item (or maintain selection if within range)
    int prevLocal = currentItemLocalIndex();
    if (prevLocal >= 0 && prevLocal < m_itemCombo->count())
        m_itemCombo->setCurrentIndex(prevLocal);
    else if (m_itemCombo->count() > 0)
        m_itemCombo->setCurrentIndex(0);
}

// ============================================================
// Slots
// ============================================================
void MainWindow::onConfigChanged()
{
    loadActionsFromWidgets();
    rebuildItemCombo();
}

void MainWindow::onResetRequested()
{
    auto reply = QMessageBox::question(this, QStringLiteral("确认"),
        QStringLiteral("将所有按键恢复出厂设置？"),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (reply == QMessageBox::Yes) {
        m_hidManager->sendReset();
        statusBar()->showMessage(QStringLiteral("重置命令已发送"), 3000);
    }
}

void MainWindow::onImportRequested()
{
    QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("导入配置"), QString(),
        QStringLiteral("VoiceCore 配置 (*.vcc);;所有文件 (*)"));
    if (path.isEmpty()) return;

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, QString(), QStringLiteral("无法打开文件"));
        return;
    }
    QByteArray data = file.readAll();
    file.close();

    int count = 0;
    if (!ActionSerializer::deserialize(data, m_actions, TOTAL_BUTTONS, count)) {
        QMessageBox::warning(this, QString(), QStringLiteral("无效的配置文件。"));
        return;
    }
    applyActionsToWidgets();
    rebuildItemCombo();
    statusBar()->showMessage(QStringLiteral("已导入 %1 个按键").arg(count), 3000);
}

void MainWindow::onExportRequested()
{
    loadActionsFromWidgets();
    QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出配置"), "voicecore_config.vcc",
        QStringLiteral("VoiceCore 配置 (*.vcc);;所有文件 (*)"));
    if (path.isEmpty()) return;

    QByteArray data = ActionSerializer::serialize(m_actions, TOTAL_BUTTONS);
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        QMessageBox::warning(this, QString(), QStringLiteral("无法写入文件"));
        return;
    }
    file.write(data);
    file.close();
    statusBar()->showMessage(QStringLiteral("已导出"), 3000);
}

void MainWindow::onAllConfigsReceived()
{
    applyActionsToWidgets();
    rebuildItemCombo();
    m_configReadDone = true;
    if (m_versionReceived) {
        markStartupStage(STAGE_CONFIGS,
                         QStringLiteral("正在读取语音指令…"));
    }
    statusBar()->showMessage(
        QStringLiteral("已从设备读取按键配置"), 4000);
}

void MainWindow::onFrameReceived(const ParsedFrame &frame)
{
    QString info;
    if (frame.type == CMD_ACK) {
        info = QStringLiteral("ACK: 0x%1").arg(
            frame.data.size() > 0
                ? QString::number(static_cast<uint8_t>(frame.data[0]), 16)
                : "?");
        statusBar()->showMessage(info, 1500);
    } else if (frame.type == CMD_NACK) {
        uint8_t orig = frame.data.size() > 0 ? static_cast<uint8_t>(frame.data[0]) : 0;
        info = QStringLiteral("NACK: cmd 0x%1").arg(orig, 2, 16, QChar('0'));
        statusBar()->showMessage(info, 3000);
    } else if (frame.type == CMD_VERSION_DATA) {
        m_deviceVersion = FrameBuilder::parseVersionData(frame.data);
        m_statusWidget->setDeviceVersion(m_deviceVersion);
        markStartupStage(STAGE_VERSION, QStringLiteral("正在读取按键配置…"));
        statusBar()->showMessage(
            QStringLiteral("固件: %1  v%2").arg(m_deviceVersion.typeName(), m_deviceVersion.versionString()), 5000);

        // General devices expose 10 configs per category, express devices 1.
        m_versionReceived = true;
        if (!m_configSyncStarted) {
            startConfigSync();
        } else if (m_configsPerCategory != configsPerCategory()) {
            // Version arrived after the fallback sync had already started;
            // restart and keep the loading screen open for the new sequence.
            m_configReadDone = false;
            if (!m_startupFinished) {
                m_startupStages &= ~STAGE_CONFIGS;
                emit startupProgress(
                    QStringLiteral("正在按设备版本读取按键配置…"), 20);
            }
            m_configSyncStarted = false;
            startConfigSync();
        } else if (m_configReadDone) {
            markStartupStage(STAGE_CONFIGS,
                             QStringLiteral("正在读取语音指令…"));
        }
    } else if (frame.type == CMD_VOICE_COMMAND_COUNT_DATA) {
        if (m_voiceCommandSyncAborted)
            return;
        uint8_t total = 0;
        if (FrameBuilder::parseVoiceCommandCountData(frame.data, total)) {
            if (m_voiceCommandTimer)
                m_voiceCommandTimer->stop();
            m_voiceCommandRetryCount = 0;
            m_voiceCommandTotal = total;
            m_voiceCommands.clear();
            m_voiceCommandNext = 0;
            m_voiceActionNext = -1;
            m_voiceCmdWidget->clearDeviceCommands();

            if (total == 0) {
                m_voiceCommandNext = -1;
                m_voiceCmdWidget->setDeviceCommands(m_voiceCommands);
                updateVoiceModeStatus(m_activeVoiceMode);
                m_voiceCommandSyncActive = false;
                markStartupStage(STAGE_VOICE_COMMANDS,
                                 QStringLiteral("正在读取语音模式…"));
                requestVoiceModes();
                statusBar()->showMessage(
                    QStringLiteral("设备未提供语音指令"), 3000);
            } else {
                emit startupProgress(
                    QStringLiteral("正在读取语音指令 0/%1…").arg(total),
                    startupStageProgress());
                scheduleVoiceCommandRequest(20);
            }
        }
    } else if (frame.type == CMD_VOICE_COMMAND_DATA) {
        if (m_voiceCommandSyncAborted)
            return;
        VoiceCommandInfo command;
        if (FrameBuilder::parseVoiceCommandData(frame.data, command)) {
            if (m_voiceCommandTimer)
                m_voiceCommandTimer->stop();
            m_voiceCommandRetryCount = 0;
            if (command.total > 0)
                m_voiceCommandTotal = command.total;

            if (command.index >= m_voiceCommands.size())
                m_voiceCommands.resize(command.index + 1);
            m_voiceCommands[command.index] = command;
            m_voiceCommandNext = command.index;

            const int fetched = command.index + 1;
            const int total = qMax(1, m_voiceCommandTotal);
            const int progress = qMin(99, startupStageProgress() +
                                          (10 * fetched) / total);
            emit startupProgress(
                QStringLiteral("正在读取语音指令 %1/%2…")
                    .arg(fetched).arg(total), progress);

            if (m_voiceCommandNext < m_voiceCommandTotal - 1) {
                ++m_voiceCommandNext;
                scheduleVoiceCommandRequest(20);
            } else {
                m_voiceCommandNext = -1;
                // Fetch full combo/macro records for customized commands.
                m_voiceActionNext = -1;
                m_voiceActionChunk.clear();
                m_voiceActionChunkIndex = -1;
                m_voiceActionChunkTotal = 0;
                requestNextVoiceAction();
            }
        }
    } else if (frame.type == CMD_VOICE_ACTION_DATA) {
        if (m_voiceCommandSyncAborted || m_voiceActionNext < 0)
            return;  // late response from a previous sync
        if (m_voiceCommandTimer)
            m_voiceCommandTimer->stop();
        m_voiceCommandRetryCount = 0;
        uint8_t index = 0;
        KeyAction action;
        if (FrameBuilder::parseVoiceActionData(frame.data, index, action)) {
            applyVoiceAction(index, action);
        } else if (m_voiceActionNext >= 0 &&
                   m_voiceActionNext < m_voiceCommands.size()) {
            // Avoid getting stuck on a malformed action response.
            m_voiceCommands[m_voiceActionNext].actionLoaded = true;
        }
        m_voiceActionChunk.clear();
        m_voiceActionChunkIndex = -1;
        m_voiceActionChunkTotal = 0;
        requestNextVoiceAction();
    } else if (frame.type == CMD_VOICE_ACTION_CHUNK_DATA) {
        if (m_voiceCommandSyncAborted || m_voiceActionNext < 0)
            return;  // late response from a previous sync
        if (m_voiceCommandTimer)
            m_voiceCommandTimer->stop();
        m_voiceCommandRetryCount = 0;
        uint8_t index = 0;
        uint16_t total = 0;
        uint16_t offset = 0;
        QByteArray chunk;
        if (FrameBuilder::parseVoiceActionChunkData(
                frame.data, index, total, offset, chunk)) {
            const int maxRecord = 2 + 2 * MAX_VOICE_MACRO_STEPS;
            if (total < 1 || total > maxRecord) {
                m_voiceActionChunk.clear();
                m_voiceActionChunkIndex = -1;
                m_voiceActionChunkTotal = 0;
                if (m_voiceActionNext >= 0 &&
                    m_voiceActionNext < m_voiceCommands.size()) {
                    m_voiceCommands[m_voiceActionNext].actionLoaded = true;
                }
                requestNextVoiceAction();
                return;
            }

            if (offset == 0 || index != m_voiceActionChunkIndex ||
                offset != m_voiceActionChunk.size()) {
                m_voiceActionChunk = chunk;
                m_voiceActionChunkIndex = index;
                m_voiceActionChunkTotal = total;
            } else {
                m_voiceActionChunk.append(chunk);
            }

            if (m_voiceActionChunk.size() < total) {
                m_hidManager->sendGetVoiceActionChunk(
                    index, static_cast<uint16_t>(m_voiceActionChunk.size()),
                    VOICE_ACTION_CHUNK_MAX);
                m_voiceCommandRetryCount = 0;
                if (m_voiceCommandTimer)
                    m_voiceCommandTimer->start(1200);
                return;
            }

            QByteArray payload;
            payload.append(static_cast<char>(0));
            payload.append(static_cast<char>(
                static_cast<uint8_t>(m_voiceActionChunk.size())));
            payload.append(m_voiceActionChunk);
            uint8_t parsedIndex = 0;
            KeyAction action;
            if (FrameBuilder::parseVoiceActionData(payload, parsedIndex, action))
                applyVoiceAction(index, action);
            else if (index < m_voiceCommands.size())
                m_voiceCommands[index].actionLoaded = true;

            m_voiceActionChunk.clear();
            m_voiceActionChunkIndex = -1;
            m_voiceActionChunkTotal = 0;
            requestNextVoiceAction();
        }
    } else if (frame.type == CMD_VOICE_MODE_COUNT_DATA) {
        uint8_t count = 0;
        if (FrameBuilder::parseVoiceModeCountData(frame.data, count)) {
            m_voiceModeCount = qMin(static_cast<int>(count), VOICE_MODE_MAX);
            m_voiceModes.clear();
            m_voiceModes.resize(m_voiceModeCount);
            m_voiceModeNext = 0;
            if (m_voiceModeCount == 0) {
                m_voiceModeNext = -1;
                m_voiceCmdWidget->setVoiceModes({});
                updateVoiceModeStatus(m_activeVoiceMode);
                markStartupStage(STAGE_VOICE_MODES,
                                 QStringLiteral("正在读取当前模式…"));
                emit startupProgress(QStringLiteral("正在读取当前模式…"),
                                     qMin(99, startupStageProgress() + 8));
                m_hidManager->sendGetActiveVoiceMode();
            } else {
                emit startupProgress(
                    QStringLiteral("正在读取语音模式 0/%1…").arg(m_voiceModeCount),
                    startupStageProgress());
                m_hidManager->sendGetVoiceMode(0);
            }
        }
    } else if (frame.type == CMD_VOICE_MODE_DATA) {
        VoiceModeInfo mode;
        if (FrameBuilder::parseVoiceModeData(frame.data, mode)) {
            if (mode.total > 0)
                m_voiceModeCount = qMin(static_cast<int>(mode.total), VOICE_MODE_MAX);
            if (m_voiceModes.size() < m_voiceModeCount)
                m_voiceModes.resize(m_voiceModeCount);
            if (mode.index < m_voiceModes.size())
                m_voiceModes[mode.index] = mode;

            emit startupProgress(
                QStringLiteral("正在读取语音模式 %1/%2…")
                    .arg(mode.index + 1).arg(qMax(1, m_voiceModeCount)),
                qMin(99, startupStageProgress() +
                              (10 * (mode.index + 1)) / qMax(1, m_voiceModeCount)));

            if (m_voiceModeNext < m_voiceModeCount - 1) {
                ++m_voiceModeNext;
                m_hidManager->sendGetVoiceMode(
                    static_cast<uint8_t>(m_voiceModeNext));
            } else {
                m_voiceModeNext = -1;
                m_voiceCmdWidget->setVoiceModes(m_voiceModes);
                updateVoiceModeStatus(m_activeVoiceMode);
                markStartupStage(STAGE_VOICE_MODES,
                                 QStringLiteral("正在读取当前模式…"));
                emit startupProgress(QStringLiteral("正在读取当前模式…"),
                                     qMin(99, startupStageProgress() + 8));
                m_hidManager->sendGetActiveVoiceMode();
            }
        }
    } else if (frame.type == CMD_ACTIVE_VOICE_MODE_DATA) {
        uint8_t active = 0;
        uint8_t count = 0;
        if (FrameBuilder::parseActiveVoiceModeData(frame.data, active, count)) {
            m_activeVoiceMode = active;
            if (count != m_voiceModeCount) {
                m_voiceModeCount = qMin(static_cast<int>(count), VOICE_MODE_MAX);
                if (m_voiceModes.size() < m_voiceModeCount)
                    m_voiceModes.resize(m_voiceModeCount);
            }
            updateVoiceModeStatus(active);
            markStartupStage(STAGE_ACTIVE_MODE,
                             QStringLiteral("正在读取当前模式…"));
        }
    }
}

void MainWindow::applyVoiceAction(uint8_t index, const KeyAction &action)
{
    if (index >= m_voiceCommands.size())
        return;

    VoiceCommandInfo &command = m_voiceCommands[index];
    command.action = action;
    command.actionLoaded = true;
    if (action.actionType == ACTION_MACRO)
        command.actionType = VOICE_ACTION_MACRO;
    else if (action.actionType == ACTION_MEDIA)
        command.actionType = VOICE_ACTION_MEDIA;
    else if (action.actionType == ACTION_COMBO)
        command.actionType = VOICE_ACTION_COMBO;
    else
        command.actionType = VOICE_ACTION_DEFAULT;
}

void MainWindow::requestVoiceCommands()
{
    if (m_hidManager->state() != HidManager::Connected)
        return;

    if (m_voiceCommandTimer)
        m_voiceCommandTimer->stop();
    m_voiceCommandRetryCount = 0;
    m_voiceCommands.clear();
    m_voiceCommandTotal = 0;
    m_voiceCommandNext = -1;
    m_voiceActionNext = -1;
    m_voiceCommandSyncActive = true;
    m_voiceCommandSyncAborted = false;
    m_voiceCmdWidget->clearDeviceCommands();
    statusBar()->showMessage(QStringLiteral("正在获取设备语音指令…"), 0);
    m_hidManager->sendGetVoiceCommandCount();
    if (m_voiceCommandTimer)
        m_voiceCommandTimer->start(1200);
}

void MainWindow::sendVoiceCommandRequest()
{
    if (!m_voiceCommandSyncActive || m_voiceCommandSyncAborted ||
        m_voiceCommandNext < 0 ||
        m_hidManager->state() != HidManager::Connected) {
        return;
    }
    m_hidManager->sendGetVoiceCommand(
        static_cast<uint8_t>(m_voiceCommandNext));
    if (m_voiceCommandTimer)
        m_voiceCommandTimer->start(1200);
}

void MainWindow::scheduleVoiceCommandRequest(int delayMs)
{
    /* Leave a small gap after each response so the device HID queue can drain
     * before the next request is written. */
    QTimer::singleShot(qMax(0, delayMs), this, [this]() {
        if (m_voiceCommandSyncActive && !m_voiceCommandSyncAborted)
            sendVoiceCommandRequest();
    });
}

void MainWindow::onVoiceCommandTimeout()
{
    if (!m_voiceCommandSyncActive || m_voiceCommandSyncAborted ||
        m_hidManager->state() != HidManager::Connected) {
        return;
    }

    if (++m_voiceCommandRetryCount > 3) {
        m_voiceCommandSyncActive = false;
        m_voiceCommandSyncAborted = true;
        m_voiceCommandNext = -1;
        statusBar()->showMessage(
            QStringLiteral("读取语音指令超时，已保留已读取数据"), 5000);
        return;
    }

    statusBar()->showMessage(
        QStringLiteral("语音指令通信重试 %1/3…").arg(m_voiceCommandRetryCount), 0);
    emit startupProgress(
        QStringLiteral("语音指令通信重试 %1/3…").arg(m_voiceCommandRetryCount),
        qMin(99, startupStageProgress() + 3));
    if (m_voiceActionNext >= 0 &&
        m_voiceActionNext < m_voiceCommands.size()) {
        if (m_voiceActionChunkTotal > 0 &&
            m_voiceActionChunk.size() < m_voiceActionChunkTotal) {
            m_hidManager->sendGetVoiceActionChunk(
                static_cast<uint8_t>(m_voiceCommands[m_voiceActionNext].index),
                static_cast<uint16_t>(m_voiceActionChunk.size()),
                VOICE_ACTION_CHUNK_MAX);
        } else {
            m_hidManager->sendGetVoiceAction(
                m_voiceCommands[m_voiceActionNext].index);
        }
        if (m_voiceCommandTimer)
            m_voiceCommandTimer->start(1200);
    } else if (m_voiceCommandNext < 0) {
        m_hidManager->sendGetVoiceCommandCount();
        if (m_voiceCommandTimer)
            m_voiceCommandTimer->start(1200);
    } else {
        sendVoiceCommandRequest();
    }
}

void MainWindow::requestNextVoiceAction()
{
    if (m_voiceCommandSyncAborted)
        return;
    if (m_hidManager->state() != HidManager::Connected)
        return;

    const int start = (m_voiceActionNext < 0) ? 0 : m_voiceActionNext;
    for (int i = start; i < m_voiceCommands.size(); ++i) {
        VoiceCommandInfo &command = m_voiceCommands[i];
        if (command.cmd == QStringLiteral("wakeup_uni") ||
            command.cmd == QStringLiteral("exitUni") ||
            command.cmd == QStringLiteral("toKeepAwake") ||
            command.cmd == QStringLiteral("toAutoClick") ||
            command.cmd == QStringLiteral("inputPassword")) {
            command.actionType = VOICE_ACTION_DEFAULT;
            continue;
        }
        if (command.actionType != VOICE_ACTION_DEFAULT && !command.actionLoaded) {
            m_voiceActionNext = i;
            m_voiceActionChunk.clear();
            m_voiceActionChunkIndex = -1;
            m_voiceActionChunkTotal = 0;
            emit startupProgress(
                QStringLiteral("正在读取自定义动作 %1/%2…")
                    .arg(i + 1).arg(m_voiceCommands.size()),
                qMin(99, startupStageProgress() + 8));
            m_hidManager->sendGetVoiceAction(command.index);
            m_voiceCommandRetryCount = 0;
            if (m_voiceCommandTimer)
                m_voiceCommandTimer->start(1200);
            return;
        }
    }

    m_voiceActionNext = -1;
    m_voiceCmdWidget->setDeviceCommands(m_voiceCommands);
    updateVoiceModeStatus(m_activeVoiceMode);
    const bool wasSyncActive = m_voiceCommandSyncActive;
    m_voiceCommandSyncActive = false;
    if (m_voiceCommandTimer)
        m_voiceCommandTimer->stop();
    if (wasSyncActive) {
        markStartupStage(STAGE_VOICE_COMMANDS,
                         QStringLiteral("正在读取语音模式…"));
        requestVoiceModes();
    }
    statusBar()->showMessage(
        QStringLiteral("已获取 %1 条设备语音指令")
            .arg(m_voiceCommands.size()), 4000);
}

void MainWindow::onVoiceCommandsRequested()
{
    if (m_hidManager->state() != HidManager::Connected) {
        statusBar()->showMessage(QStringLiteral("未连接设备"), 3000);
        return;
    }
    requestVoiceCommands();
}

void MainWindow::onVoiceActionChanged(uint8_t commandIndex, const KeyAction &action)
{
    if (m_hidManager->state() != HidManager::Connected) {
        statusBar()->showMessage(QStringLiteral("未连接设备"), 3000);
        return;
    }

    for (const auto &command : m_voiceCommands) {
        if (command.index == commandIndex &&
            (command.cmd == QStringLiteral("wakeup_uni") ||
             command.cmd == QStringLiteral("exitUni") ||
             command.cmd == QStringLiteral("toKeepAwake") ||
             command.cmd == QStringLiteral("toAutoClick") ||
             command.cmd == QStringLiteral("inputPassword"))) {
            statusBar()->showMessage(
                QStringLiteral("系统固定指令不可配置"), 3000);
            return;
        }
    }

    bool ok = m_hidManager->sendSetVoiceAction(commandIndex, action);
    if (ok) {
        m_hidManager->sendConfigSuccess();
        for (auto &command : m_voiceCommands) {
            if (command.index != commandIndex)
                continue;
            command.action = action;
            command.actionLoaded = true;
            if (action.actionType == ACTION_MACRO)
                command.actionType = VOICE_ACTION_MACRO;
            else if (action.actionType == ACTION_MEDIA)
                command.actionType = VOICE_ACTION_MEDIA;
            else if (action.actionType == ACTION_COMBO)
                command.actionType = VOICE_ACTION_COMBO;
            else
                command.actionType = VOICE_ACTION_DEFAULT;
            break;
        }
        statusBar()->showMessage(
            QStringLiteral("已保存语音指令 #%1 的操作").arg(commandIndex + 1), 2500);
    } else {
        statusBar()->showMessage(QStringLiteral("保存语音指令操作失败"), 3000);
        QTimer::singleShot(300, this, &MainWindow::requestVoiceCommands);
    }
}

void MainWindow::requestVoiceModes()
{
    if (m_hidManager->state() != HidManager::Connected)
        return;

    m_voiceModes.clear();
    m_voiceModeCount = 0;
    m_voiceModeNext = -1;
    m_voiceCmdWidget->setVoiceModes({});
    statusBar()->showMessage(QStringLiteral("正在读取语音模式…"), 0);
    m_hidManager->sendGetVoiceModeCount();
}

void MainWindow::requestNextVoiceMode()
{
    if (m_hidManager->state() != HidManager::Connected)
        return;

    if (m_voiceModeNext < 0)
        m_voiceModeNext = 0;
    if (m_voiceModeNext < m_voiceModeCount) {
        m_hidManager->sendGetVoiceMode(
            static_cast<uint8_t>(m_voiceModeNext));
        return;
    }

    m_voiceModeNext = -1;
    m_voiceCmdWidget->setVoiceModes(m_voiceModes);
    updateVoiceModeStatus(m_activeVoiceMode);
}

void MainWindow::updateVoiceModeStatus(uint8_t active)
{
    int index = 0;
    if (m_voiceModeCount > 0) {
        index = active;
        if (index < 0 || index >= m_voiceModeCount)
            index = 0;
    }

    m_activeVoiceMode = index;
    m_statusWidget->setVoiceConfiguration(m_voiceCommands, m_voiceModes);
    m_statusWidget->setActiveVoiceMode(index);
}

void MainWindow::onVoiceModesChanged(const QList<VoiceModeInfo> &modes)
{
    if (m_hidManager->state() != HidManager::Connected) {
        statusBar()->showMessage(QStringLiteral("未连接设备"), 3000);
        return;
    }

    m_voiceModes = modes;
    m_voiceModeCount = m_voiceModes.size();
    m_activeVoiceMode = 0;
    for (int i = 0; i < m_voiceModes.size(); ++i) {
        m_voiceModes[i].index = static_cast<uint8_t>(i);
        m_voiceModes[i].total = static_cast<uint8_t>(m_voiceModes.size());
    }

    m_hidManager->sendSetVoiceModeCount(
        static_cast<uint8_t>(m_voiceModes.size()));

    m_modeSaveQueue = m_voiceModes;
    m_modeSaveIndex = 0;
    const int generation = ++m_modeSaveGeneration;
    statusBar()->showMessage(QStringLiteral("正在保存语音模式…"), 0);
    QTimer::singleShot(150, this, [this, generation]() {
        sendNextVoiceMode(generation);
    });

    updateVoiceModeStatus(0);
}

void MainWindow::sendNextVoiceMode(int generation)
{
    if (generation != m_modeSaveGeneration)
        return;
    if (m_hidManager->state() != HidManager::Connected)
        return;

    if (m_modeSaveIndex >= m_modeSaveQueue.size()) {
        m_hidManager->sendConfigSuccess();
        statusBar()->showMessage(
            QStringLiteral("已保存 %1 个语音模式").arg(m_voiceModeCount), 3000);
        return;
    }

    m_hidManager->sendSetVoiceMode(m_modeSaveQueue[m_modeSaveIndex]);
    ++m_modeSaveIndex;
    QTimer::singleShot(120, this, [this, generation]() {
        sendNextVoiceMode(generation);
    });
}

void MainWindow::onAutoClickConfigRequested()
{
    if (m_hidManager->state() != HidManager::Connected) {
        statusBar()->showMessage(QStringLiteral("未连接设备"), 3000);
        return;
    }

    KeyAction initial = m_actions[20];
    if (initial.actionType != ACTION_AUTO_CLICK) {
        initial = KeyAction();
        initial.actionType = ACTION_AUTO_CLICK;
    }

    AutoClickDialog dialog(initial, this);
    if (dialog.exec() != QDialog::Accepted)
        return;

    KeyAction action = dialog.action();
    action.actionType = ACTION_AUTO_CLICK;
    action.buttonId = 20;

    const uint8_t interval10 = static_cast<uint8_t>(
        qBound(0, action.autoClickIntervalMs / 10, 255));
    const bool ok = m_hidManager->sendSetAutoClick(
        0, static_cast<uint8_t>(action.autoClickType),
        action.autoClickCount, interval10, action.autoClickKeycode,
        action.autoClickMouseButton, action.autoClickTargetX,
        action.autoClickTargetY, action.autoClickScrollValue);

    if (ok) {
        m_actions[20] = action;
        m_configWidgets[20]->setAction(action);
        m_hidManager->sendConfigSuccess();
        statusBar()->showMessage(
            QStringLiteral("自动点击模式配置已保存"), 3000);
    } else {
        statusBar()->showMessage(
            QStringLiteral("自动点击模式配置保存失败"), 3000);
    }
}

void MainWindow::onVoiceConfigExportRequested()
{
    if (m_voiceCommands.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("导出语音配置"),
            QStringLiteral("尚未从设备读取语音指令，请先同步设备。"));
        return;
    }

    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出语音配置"), QStringLiteral("voicecore_voice.vcv"),
        QStringLiteral("VoiceCore 语音配置 (*.vcv);;JSON 文件 (*.json);;所有文件 (*)"));
    if (path.isEmpty())
        return;

    QJsonArray commands;
    for (const VoiceCommandInfo &command : m_voiceCommands) {
        if (isFixedVoiceCommand(command.cmd))
            continue;

        QJsonObject obj;
        obj.insert(QStringLiteral("cmd"), command.cmd);
        obj.insert(QStringLiteral("asr"), command.asr);

        if (command.actionType == VOICE_ACTION_COMBO && command.actionLoaded) {
            obj.insert(QStringLiteral("action"), QStringLiteral("combo"));
            obj.insert(QStringLiteral("modifier"),
                       static_cast<int>(command.action.modifierMask));
            QJsonArray keys;
            for (int i = 0; i < command.action.comboKeyCount; ++i)
                keys.append(static_cast<int>(command.action.comboKeycodes[i]));
            obj.insert(QStringLiteral("keys"), keys);
        } else if (command.actionType == VOICE_ACTION_MACRO && command.actionLoaded) {
            obj.insert(QStringLiteral("action"), QStringLiteral("macro"));
            QJsonArray steps;
            for (const MacroStep &step : command.action.macroSteps) {
                QJsonObject stepObj;
                stepObj.insert(QStringLiteral("type"), static_cast<int>(step.type));
                stepObj.insert(QStringLiteral("data"), static_cast<int>(step.keycode));
                steps.append(stepObj);
            }
            obj.insert(QStringLiteral("steps"), steps);
        } else if (command.actionType == VOICE_ACTION_MEDIA && command.actionLoaded) {
            obj.insert(QStringLiteral("action"), QStringLiteral("media"));
            obj.insert(QStringLiteral("media"),
                       static_cast<qint64>(command.action.mediaKeyCode));
            obj.insert(QStringLiteral("media_name"),
                       multimediaKeyName(command.action.mediaKeyCode));
        } else {
            obj.insert(QStringLiteral("action"), QStringLiteral("default"));
        }
        commands.append(obj);
    }

    QJsonObject root;
    root.insert(QStringLiteral("type"), QStringLiteral("VoiceCoreVoiceConfig"));
    root.insert(QStringLiteral("version"), 1);
    root.insert(QStringLiteral("commands"), commands);

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        QMessageBox::warning(this, QStringLiteral("导出语音配置"),
            QStringLiteral("无法写入文件。"));
        return;
    }
    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    file.close();

    statusBar()->showMessage(
        QStringLiteral("已导出 %1 条语音指令配置").arg(commands.size()), 3000);
}

void MainWindow::onVoiceConfigImportRequested()
{
    if (m_hidManager->state() != HidManager::Connected) {
        statusBar()->showMessage(QStringLiteral("未连接设备"), 3000);
        return;
    }
    if (m_voiceCommands.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("导入语音配置"),
            QStringLiteral("尚未从设备读取语音指令，请先同步设备。"));
        return;
    }

    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("导入语音配置"), QString(),
        QStringLiteral("VoiceCore 语音配置 (*.vcv);;JSON 文件 (*.json);;所有文件 (*)"));
    if (path.isEmpty())
        return;

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, QStringLiteral("导入语音配置"),
            QStringLiteral("无法打开文件。"));
        return;
    }
    const QByteArray data = file.readAll();
    file.close();

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(data, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        QMessageBox::warning(this, QStringLiteral("导入语音配置"),
            QStringLiteral("无效的配置文件。"));
        return;
    }

    const QJsonObject root = doc.object();
    const QJsonArray commands = root.value(QStringLiteral("commands")).toArray();
    if (commands.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("导入语音配置"),
            QStringLiteral("配置文件不包含语音指令。"));
        return;
    }

    QList<QPair<uint8_t, KeyAction>> queue;
    int unmatched = 0;
    int invalid = 0;

    for (const QJsonValue &value : commands) {
        if (!value.isObject())
            continue;
        const QJsonObject obj = value.toObject();
        const QString cmd = obj.value(QStringLiteral("cmd")).toString();
        const QString asr = obj.value(QStringLiteral("asr")).toString();

        VoiceCommandInfo *target = nullptr;
        if (!cmd.isEmpty()) {
            for (VoiceCommandInfo &command : m_voiceCommands) {
                if (!isFixedVoiceCommand(command.cmd) && command.cmd == cmd) {
                    target = &command;
                    break;
                }
            }
        }
        if (!target && !asr.isEmpty()) {
            for (VoiceCommandInfo &command : m_voiceCommands) {
                if (!isFixedVoiceCommand(command.cmd) && command.asr == asr) {
                    target = &command;
                    break;
                }
            }
        }
        if (!target) {
            ++unmatched;
            continue;
        }

        const QString actionName = obj.value(QStringLiteral("action")).toString();
        KeyAction action;
        if (actionName == QStringLiteral("combo")) {
            action.actionType = ACTION_COMBO;
            action.modifierMask = static_cast<uint8_t>(
                obj.value(QStringLiteral("modifier")).toInt());
            const QJsonArray keys = obj.value(QStringLiteral("keys")).toArray();
            action.comboKeyCount = 0;
            for (const QJsonValue &key : keys) {
                if (action.comboKeyCount >= MAX_COMBO_KEYS)
                    break;
                action.comboKeycodes[action.comboKeyCount++] =
                    static_cast<uint8_t>(key.toInt());
            }
            if (action.comboKeyCount == 0 && action.modifierMask == 0) {
                ++invalid;
                continue;
            }
        } else if (actionName == QStringLiteral("macro")) {
            action.actionType = ACTION_MACRO;
            const QJsonArray steps = obj.value(QStringLiteral("steps")).toArray();
            for (const QJsonValue &stepValue : steps) {
                if (!stepValue.isObject())
                    continue;
                const QJsonObject stepObj = stepValue.toObject();
                MacroStep step;
                const int stepType = stepObj.value(QStringLiteral("type")).toInt();
                if (stepType < 0 || stepType > 4) {
                    action.macroSteps.clear();
                    break;
                }
                step.type = static_cast<MacroStepType>(stepType);
                step.keycode = static_cast<uint8_t>(
                    stepObj.value(QStringLiteral("data")).toInt());
                action.macroSteps.append(step);
            }
            if (action.macroSteps.isEmpty() ||
                action.macroSteps.size() > MAX_VOICE_MACRO_STEPS) {
                ++invalid;
                continue;
            }
        } else if (actionName == QStringLiteral("media")) {
            action.actionType = ACTION_MEDIA;
            action.mediaKeyCode =
                obj.value(QStringLiteral("media")).toVariant().toUInt();
            if (action.mediaKeyCode == 0) {
                ++invalid;
                continue;
            }
        } else {
            action.actionType = ACTION_DISABLED;
        }

        queue.append(qMakePair(target->index, action));
    }

    if (queue.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("导入语音配置"),
            QStringLiteral("没有找到可匹配的语音指令。"));
        return;
    }

    m_voiceImportQueue = queue;
    m_voiceImportIndex = 0;
    const int generation = ++m_voiceImportGeneration;
    statusBar()->showMessage(
        QStringLiteral("正在导入语音配置…"), 0);
    QTimer::singleShot(0, this, [this, generation]() {
        sendNextVoiceImport(generation);
    });

    if (unmatched > 0 || invalid > 0) {
        QMessageBox::information(this, QStringLiteral("导入语音配置"),
            QStringLiteral("已匹配 %1 条，跳过 %2 条未匹配、%3 条无效配置。")
                .arg(queue.size()).arg(unmatched).arg(invalid));
    }
}

void MainWindow::sendNextVoiceImport(int generation)
{
    if (generation != m_voiceImportGeneration)
        return;
    if (m_hidManager->state() != HidManager::Connected)
        return;

    if (m_voiceImportIndex >= m_voiceImportQueue.size()) {
        m_voiceImportQueue.clear();
        m_voiceImportIndex = 0;
        m_voiceCmdWidget->setDeviceCommands(m_voiceCommands);
        m_hidManager->sendConfigSuccess();
        statusBar()->showMessage(
            QStringLiteral("语音配置导入完成"), 3000);
        return;
    }

    const auto entry = m_voiceImportQueue[m_voiceImportIndex];
    ++m_voiceImportIndex;
    if (!m_hidManager->sendSetVoiceAction(entry.first, entry.second)) {
        m_voiceImportQueue.clear();
        m_voiceImportIndex = 0;
        statusBar()->showMessage(
            QStringLiteral("语音配置导入失败"), 3000);
        return;
    }
    applyVoiceAction(entry.first, entry.second);
    statusBar()->showMessage(
        QStringLiteral("正在导入语音配置 %1/%2…")
            .arg(m_voiceImportIndex).arg(m_voiceImportQueue.size()), 0);

    QTimer::singleShot(120, this, [this, generation]() {
        sendNextVoiceImport(generation);
    });
}

void MainWindow::onVersionRequested()
{
    if (m_hidManager->state() != HidManager::Connected) {
        statusBar()->showMessage(QStringLiteral("未连接设备"), 3000);
        return;
    }
    statusBar()->showMessage(QStringLiteral("正在获取版本信息…"), 0);
    m_hidManager->sendFrame(FrameBuilder::buildGetVersion());
}

void MainWindow::onDeviceError(const QString &msg)
{
    statusBar()->showMessage(QStringLiteral("错误: %1").arg(msg), 5000);
}

void MainWindow::onCloudBuildRequested()
{
    if (!m_cloudBuildDialog) {
        m_cloudBuildDialog = new CloudBuildDialog(this);
        m_cloudBuildDialog->setAttribute(Qt::WA_DeleteOnClose);
    }
    m_cloudBuildDialog->show();
    m_cloudBuildDialog->raise();
    m_cloudBuildDialog->activateWindow();
}

void MainWindow::onFirmwareUpdateRequested(int countdownSeconds)
{
    countdownSeconds = qBound(UPDATE_COUNTDOWN_MIN, countdownSeconds, UPDATE_COUNTDOWN_MAX);

    // Standalone package layout:
    //   <app>/tools/VoiceCoreUpdateTool/UniOneUpdateTool.exe
    QString exeName = QStringLiteral("UniOneUpdateTool.exe");
    QString toolSubDir = QStringLiteral("VoiceCoreUpdateTool");

    // Resolve tool path relative to the application directory,
    // so it works in release builds regardless of project location.
    const QString appDir = QCoreApplication::applicationDirPath();
    QString exePath = appDir + QStringLiteral("/tools/%1/%2").arg(toolSubDir, exeName);

    QFileInfo fi(exePath);
    if (!fi.exists()) {
        // Compatibility with older builds that split tools by device type.
        switch (m_deviceVersion.type) {
        case VERSION_EXPRESS:
            toolSubDir = QStringLiteral("VoiceCoreUpdateTool_Normal");
            exeName = QStringLiteral("UniOneUpdateTool.exe");
            break;
        case VERSION_GENERAL:
        default:
            toolSubDir = QStringLiteral("VoiceCoreUpdateTool_Performance");
            exeName = QStringLiteral("PACK_UPDATE_TOOL.exe");
            break;
        }
        exePath = appDir + QStringLiteral("/tools/%1/%2").arg(toolSubDir, exeName);
        fi.setFile(exePath);
    }
    if (!fi.exists()) {
        // Final fallback: tool placed directly next to VoiceCore.exe.
        exePath = appDir + QStringLiteral("/%1").arg(exeName);
        fi.setFile(exePath);
    }
    if (!fi.exists()) {
        QMessageBox::warning(this, QStringLiteral("固件更新"),
            QStringLiteral("未找到更新工具:\n%1").arg(exePath));
        return;
    }

    // Send the update-countdown command before starting the updater so the
    // device knows how long to wait before entering firmware update mode.
    bool countdownSent = false;
    if (m_hidManager->state() != HidManager::Connected) {
        auto reply = QMessageBox::question(this, QStringLiteral("固件更新"),
            QStringLiteral("设备未连接，更新倒计时指令（%1 秒）无法发送。\n"
                           "是否仍要启动固件更新工具？")
                .arg(countdownSeconds),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (reply != QMessageBox::Yes)
            return;
    } else if (!m_hidManager->sendSetUpdateCountdown(
                   static_cast<uint8_t>(countdownSeconds))) {
        QMessageBox::warning(this, QStringLiteral("固件更新"),
            QStringLiteral("更新倒计时指令发送失败，已取消启动更新工具。"));
        statusBar()->showMessage(QStringLiteral("更新倒计时指令发送失败"), 3000);
        return;
    } else {
        countdownSent = true;
    }

    statusBar()->showMessage(QStringLiteral("正在启动固件更新工具…"), 0);

    const QString toolWorkingDir = QFileInfo(exePath).absolutePath();
    if (!QProcess::startDetached(exePath, QStringList(), toolWorkingDir)) {
        QMessageBox::critical(this, QStringLiteral("固件更新"),
            QStringLiteral("启动更新工具失败:\n%1").arg(exePath));
        statusBar()->showMessage(QStringLiteral("固件更新工具启动失败"), 3000);
    } else {
        statusBar()->showMessage(
            countdownSent
                ? QStringLiteral("更新倒计时 %1 秒，固件更新工具已启动").arg(countdownSeconds)
                : QStringLiteral("固件更新工具已启动（倒计时指令未发送）"), 3000);
    }
}

// ============================================================
// Data sync
// ============================================================
void MainWindow::loadActionsFromWidgets()
{
    for (int i = 0; i < TOTAL_BUTTONS; ++i) {
        bool prevEnabled = m_actions[i].enabled;
        m_actions[i] = m_configWidgets[i]->action();
        m_actions[i].buttonId = static_cast<uint8_t>(i);
        m_actions[i].actionType = fixedTypeForId(i);
        m_actions[i].enabled = prevEnabled;  // preserve hardware-determined state
    }
}

void MainWindow::applyActionsToWidgets()
{
    // 阻塞所有控件的 changed 信号，防止 setAction 的 setChecked()/setCurrentIndex()
    // 触发信号链 -> MainWindow::onConfigChanged() -> loadActionsFromWidgets()
    // 导致在半设置状态下把错误数据读回 m_actions
    for (int i = 0; i < TOTAL_BUTTONS; ++i)
        m_configWidgets[i]->blockSignals(true);

    for (int i = 0; i < TOTAL_BUTTONS; ++i) {
        m_actions[i].actionType = fixedTypeForId(i);
        m_configWidgets[i]->setAction(m_actions[i]);
    }

    for (int i = 0; i < TOTAL_BUTTONS; ++i)
        m_configWidgets[i]->blockSignals(false);
}
