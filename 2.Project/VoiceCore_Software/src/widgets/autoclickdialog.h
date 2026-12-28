#ifndef AUTOCLICKDIALOG_H
#define AUTOCLICKDIALOG_H

#include <QDialog>

#include "src/core/keyaction.h"

class KeyConfigWidget;

// ============================================================
// AutoClickDialog – configuration used only by the auto-click mode
// ============================================================
class AutoClickDialog : public QDialog
{
    Q_OBJECT
public:
    explicit AutoClickDialog(const KeyAction &action, QWidget *parent = nullptr);

    KeyAction action() const;

private:
    KeyConfigWidget *m_editor = nullptr;
};

#endif // AUTOCLICKDIALOG_H
