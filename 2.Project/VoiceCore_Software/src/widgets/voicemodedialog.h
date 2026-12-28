#ifndef VOICEMODEDIALOG_H
#define VOICEMODEDIALOG_H

#include <QDialog>
#include <QList>

#include "src/protocol/hidprotocol.h"

class QComboBox;
class QLabel;
class QListWidget;
class QListWidgetItem;
class QPushButton;

// ============================================================
// VoiceModeDialog – define trigger commands and member commands
// ============================================================
class VoiceModeDialog : public QDialog
{
    Q_OBJECT
public:
    VoiceModeDialog(const QList<VoiceCommandInfo> &commands,
                    const QList<VoiceModeInfo> &modes,
                    QWidget *parent = nullptr);

    QList<VoiceModeInfo> modes() const { return m_modes; }

private slots:
    void onModeSelected(int row);
    void onAddMode();
    void onRemoveMode();
    void onTriggerChanged(int index);
    void onMemberItemChanged(QListWidgetItem *item);
    void onSelectAll();
    void onSelectNone();
    void onAccept();

private:
    void rebuildModeList(int selectRow);
    void loadModeEditor(int row);
    void updateModeLabel(int row);
    void refreshEditorEnabled();
    QString commandText(uint8_t index) const;
    bool isSystemCommand(const VoiceCommandInfo &command) const;

    QList<VoiceCommandInfo> m_commands;
    QList<VoiceModeInfo> m_modes;

    QListWidget *m_modeList = nullptr;
    QComboBox *m_triggerCombo = nullptr;
    QListWidget *m_memberList = nullptr;
    QPushButton *m_addBtn = nullptr;
    QPushButton *m_removeBtn = nullptr;
    QPushButton *m_selectAllBtn = nullptr;
    QPushButton *m_selectNoneBtn = nullptr;
    QLabel *m_hint = nullptr;
    bool m_updating = false;
};

#endif // VOICEMODEDIALOG_H
