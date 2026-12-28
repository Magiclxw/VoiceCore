#ifndef VOICECOMMANDWIDGET_H
#define VOICECOMMANDWIDGET_H

#include <QWidget>
#include <QLineEdit>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QList>
#include <QPointer>

#include "src/protocol/hidprotocol.h"

// ============================================================
// VoiceCommandWidget – Device voice commands and custom actions
// Each row can be edited into a combo or macro action.
// ============================================================
class VoiceCommandWidget : public QWidget
{
    Q_OBJECT
public:
    explicit VoiceCommandWidget(QWidget *parent = nullptr);

    void setConnected(bool connected);
    void setDeviceCommands(const QList<VoiceCommandInfo> &commands);
    void clearDeviceCommands();
    void setVoiceModes(const QList<VoiceModeInfo> &modes);

signals:
    // Request the device command list again
    void syncRequested();
    // Request firmware version
    void versionRequested();
    // User confirmed a custom combo/macro for a voice command
    void voiceActionChanged(uint8_t commandIndex, const KeyAction &action);
    // User confirmed the voice mode configuration
    void voiceModesChanged(const QList<VoiceModeInfo> &modes);
    // Open the dedicated auto-click mode configuration
    void autoClickConfigRequested();
    // Save/load voice command actions to/from a local config file
    void voiceConfigExportRequested();
    void voiceConfigImportRequested();

private slots:
    void onSearchTextChanged(const QString &text);
    void onSyncClicked();
    void onVersionClicked();
    void onModeConfigClicked();
    void onAutoClickConfigClicked();
    void onExportConfigClicked();
    void onImportConfigClicked();

private:
    void rebuildTable();
    void applyFilter();
    void updateStats();
    QString actionDescription(const VoiceCommandInfo &command) const;
    bool isSystemCommand(const VoiceCommandInfo &command) const;
    void editAction(uint8_t commandIndex);

    QList<VoiceCommandInfo> m_commands;
    QList<VoiceModeInfo> m_voiceModes;
    bool m_connected = false;

    QLineEdit *m_searchEdit;
    QLabel *m_statsLabel;
    QTableWidget *m_table;
    QPushButton *m_modeBtn;
    QPushButton *m_autoClickBtn;
    QPushButton *m_exportConfigBtn;
    QPushButton *m_importConfigBtn;
    QPushButton *m_syncBtn;
    QPushButton *m_versionBtn;
    QPointer<QWidget> m_actionDialog;
};

#endif // VOICECOMMANDWIDGET_H
