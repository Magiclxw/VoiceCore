#ifndef DEVICESTATUSWIDGET_H
#define DEVICESTATUSWIDGET_H

#include <QWidget>
#include <QLabel>
#include <QComboBox>
#include <QListWidget>
#include <QList>

#include "src/protocol/hidprotocol.h"

// ============================================================
// DeviceStatusWidget – actual voice mode + commands in that mode
// ============================================================
class DeviceStatusWidget : public QWidget
{
    Q_OBJECT
public:
    explicit DeviceStatusWidget(QWidget *parent = nullptr);

    void setDeviceVersion(const DeviceVersionInfo &version);
    void setVoiceConfiguration(const QList<VoiceCommandInfo> &commands,
                               const QList<VoiceModeInfo> &modes);
    void setActiveVoiceMode(int index);
    void setVoiceModeName(const QString &name);

private:
    void refreshModeList();
    void refreshEnvironment();
    QString commandName(uint8_t index) const;

    QLabel *m_voiceModeLabel = nullptr;
    QComboBox *m_modeCombo = nullptr;
    QLabel *m_modeSummary = nullptr;
    QListWidget *m_commandList = nullptr;
    QLabel *m_versionLabel = nullptr;

    QList<VoiceCommandInfo> m_commands;
    QList<VoiceModeInfo> m_modes;
    int m_activeMode = 0;
};

#endif // DEVICESTATUSWIDGET_H
