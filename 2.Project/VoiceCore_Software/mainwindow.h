#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QPushButton>
#include <QComboBox>
#include <QStackedWidget>
#include <QTabWidget>
#include <QLabel>
#include <QElapsedTimer>
#include <QPair>
#include <QPointer>

#include "src/core/keyaction.h"
#include "src/core/hidmanager.h"
#include "src/protocol/hidprotocol.h"
#include "src/widgets/devicepanel.h"
#include "src/widgets/keyconfigwidget.h"
#include "src/widgets/devicestatuswidget.h"
#include "src/widgets/voicecommandwidget.h"

class QTimer;
class CloudBuildDialog;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

signals:
    void startupProgress(const QString &message, int value);
    void startupFinished(bool connected);

private slots:
    void onCategoryClicked(int catIndex);
    void onItemSelected(int itemIndex);
    void onConfigChanged();
    void onResetRequested();
    void onImportRequested();
    void onExportRequested();
    void onFrameReceived(const ParsedFrame &frame);
    void onDeviceError(const QString &msg);
    void onAllConfigsReceived();
    void onVoiceCommandsRequested();
    void onVoiceActionChanged(uint8_t commandIndex, const KeyAction &action);
    void onVoiceModesChanged(const QList<VoiceModeInfo> &modes);
    void onAutoClickConfigRequested();
    void onVoiceConfigExportRequested();
    void onVoiceConfigImportRequested();
    void onVersionRequested();
    void onFirmwareUpdateRequested(int countdownSeconds);
    void onCloudBuildRequested();

private:
    void setupStyle();
    void setupUI();
    void setupConnections();
    void loadActionsFromWidgets();
    void applyActionsToWidgets();
    void rebuildItemCombo();
    void tryAutoConnect();
    int configsPerCategory() const;
    void startConfigSync();
    void requestVoiceCommands();
    void requestNextVoiceAction();
    void onVoiceCommandTimeout();
    void sendVoiceCommandRequest();
    void scheduleVoiceCommandRequest(int delayMs = 20);
    void requestVoiceModes();
    void requestNextVoiceMode();
    void updateVoiceModeStatus(uint8_t active);
    void sendNextVoiceMode(int generation);
    void applyVoiceAction(uint8_t index, const KeyAction &action);
    void sendNextVoiceImport(int generation);
    void markStartupStage(quint32 stage, const QString &message);
    int startupStageProgress() const;
    void checkStartupComplete();
    void finishStartup(const QString &message);

    int currentCategory() const { return m_currentCategory; }
    int currentItemLocalIndex() const;
    int currentItemGlobalId() const;

    static constexpr int CATEGORY_TAB_COUNT = 3;

    HidManager *m_hidManager;
    DevicePanel *m_devicePanel;
    QTabWidget *m_tabWidget;

    DeviceStatusWidget *m_statusWidget;
    VoiceCommandWidget *m_voiceCmdWidget;

    // Category bar
    int m_currentCategory = 0;
    QPushButton *m_catButtons[CATEGORY_TAB_COUNT];
    QLabel *m_catSummary;

    // Item selector
    QComboBox *m_itemCombo;

    // Config pages
    QStackedWidget *m_configStack;
    KeyConfigWidget *m_configWidgets[TOTAL_BUTTONS];

    // Data
    KeyAction m_actions[TOTAL_BUTTONS];
    int m_configsPending = 0;  // counter for sequential config request
    int m_configsPerCategory = BUTTONS_PER_CATEGORY;
    bool m_configSyncStarted = false;
    int m_connectionGeneration = 0;  // invalidates stale connect fallback timers

    // Voice command enumeration from the device
    QList<VoiceCommandInfo> m_voiceCommands;
    int m_voiceCommandTotal = 0;
    int m_voiceCommandNext = -1;
    int m_voiceActionNext = -1;

    QList<VoiceModeInfo> m_voiceModes;
    int m_voiceModeCount = 0;
    int m_voiceModeNext = -1;
    int m_activeVoiceMode = 0;

    QList<QPair<uint8_t, KeyAction>> m_voiceImportQueue;
    int m_voiceImportIndex = 0;
    int m_voiceImportGeneration = 0;

    QByteArray m_voiceActionChunk;
    int m_voiceActionChunkIndex = -1;
    int m_voiceActionChunkTotal = 0;

    QList<VoiceModeInfo> m_modeSaveQueue;
    int m_modeSaveIndex = 0;
    int m_modeSaveGeneration = 0;

    DeviceVersionInfo m_deviceVersion;  // cached device version info

    // Startup data loading (splash screen)
    enum StartupStage : quint32 {
        STAGE_VERSION        = 1u << 0,
        STAGE_CONFIGS        = 1u << 1,
        STAGE_STATUS         = 1u << 2,
        STAGE_DISPLAY_MODE   = 1u << 3,
        STAGE_SLEEP_TIMEOUT  = 1u << 4,
        STAGE_VOICE_COMMANDS = 1u << 5,
        STAGE_VOICE_MODES    = 1u << 6,
        STAGE_ACTIVE_MODE    = 1u << 7,
    };
    static constexpr quint32 STARTUP_ALL_STAGES =
        STAGE_VERSION | STAGE_CONFIGS | STAGE_STATUS | STAGE_DISPLAY_MODE |
        STAGE_SLEEP_TIMEOUT | STAGE_VOICE_COMMANDS | STAGE_VOICE_MODES |
        STAGE_ACTIVE_MODE;

    QTimer *m_startupTimeout = nullptr;
    QTimer *m_voiceCommandTimer = nullptr;
    int m_voiceCommandRetryCount = 0;
    QElapsedTimer m_startupElapsed;
    quint32 m_startupStages = 0;
    bool m_startupFinished = false;
    bool m_startupConnected = false;
    bool m_versionReceived = false;
    bool m_configReadDone = false;
    bool m_voiceCommandSyncActive = false;
    bool m_voiceCommandSyncAborted = false;
    int m_startupTimeoutExtensions = 0;
    QPointer<CloudBuildDialog> m_cloudBuildDialog;
};

#endif // MAINWINDOW_H
