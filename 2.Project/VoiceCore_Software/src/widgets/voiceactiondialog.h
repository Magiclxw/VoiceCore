#ifndef VOICEACTIONDIALOG_H
#define VOICEACTIONDIALOG_H

#include <QDialog>

#include "src/core/keyaction.h"

class QCheckBox;
class QComboBox;
class QStackedWidget;
class KeyConfigWidget;
class RecordedMacroEditor;

// ============================================================
// VoiceActionDialog – choose combo or simple macro action
// ============================================================
class VoiceActionDialog : public QDialog
{
    Q_OBJECT
public:
    explicit VoiceActionDialog(const QString &commandText,
                               const KeyAction &action,
                               QWidget *parent = nullptr);

    KeyAction action() const;

private slots:
    void onAcceptClicked();
    void onTypeChanged();

private:
    QCheckBox *m_enableCheck = nullptr;
    QComboBox *m_typeCombo = nullptr;
    QStackedWidget *m_stack = nullptr;
    KeyConfigWidget *m_comboEditor = nullptr;
    RecordedMacroEditor *m_macroEditor = nullptr;
    QComboBox *m_mediaCombo = nullptr;
};

#endif // VOICEACTIONDIALOG_H
