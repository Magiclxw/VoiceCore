#ifndef KEYCONFIGWIDGET_H
#define KEYCONFIGWIDGET_H

#include <QWidget>
#include <QComboBox>
#include <QCheckBox>
#include <QGroupBox>
#include <QStackedWidget>
#include <QLabel>
#include <QSpinBox>
#include <QPushButton>

#include "src/core/keyaction.h"
#include "macroeditor.h"
#include "screenpicker.h"

class QFrame;

// ============================================================
// KeyConfigWidget – Configuration panel for a single button
// The action type is fixed per button slot.
// ============================================================
class KeyConfigWidget : public QWidget
{
    Q_OBJECT
public:
    explicit KeyConfigWidget(uint8_t buttonId, QWidget *parent = nullptr,
                             bool typeSelectable = false);

    void setAction(const KeyAction &action);
    KeyAction action() const;
    void setButtonLabel(const QString &label);
    void setSaveVisible(bool visible);
    void setHeaderVisible(bool visible);
    uint8_t buttonId() const { return m_buttonId; }

    // Show brief feedback on the save label
    void showSavedFeedback(bool ok);

signals:
    void changed();
    void saveToDeviceRequested(uint8_t buttonId);

private slots:
    void onConfigChanged();
    void onSaveClicked();

private:
    void populateKeyCombo(QComboBox *combo);

    uint8_t m_buttonId;
    ActionType m_fixedType;
    bool m_typeSelectable = false;
    bool m_typeUpdating = false;
    QComboBox *m_typeCombo = nullptr;
    QLabel *m_typeHint = nullptr;

    QLabel *m_buttonLabel;
    QFrame *m_headerSep = nullptr;

    // Combo widgets
    QWidget *m_comboPage;
    QCheckBox *m_modLCtrl;
    QCheckBox *m_modLShift;
    QCheckBox *m_modLAlt;
    QCheckBox *m_modLGui;
    QCheckBox *m_modRCtrl;
    QCheckBox *m_modRShift;
    QCheckBox *m_modRAlt;
    QCheckBox *m_modRGui;
    QComboBox *m_comboKeyCombos[MAX_COMBO_KEYS];  // 6 key selectors

    // Macro widgets
    QWidget *m_macroPage;
    MacroEditor *m_macroEditor;

    // Auto Click widgets
    QWidget *m_autoClickPage;
    QComboBox *m_clickTypeCombo;
    QComboBox *m_clickKeyCombo;
    QCheckBox *m_infiniteCheck;
    QSpinBox *m_clickCountSpin;
    QSpinBox *m_clickIntervalSpin;
    // Mouse type widgets
    QComboBox *m_mouseBtnCombo;
    QPushButton *m_pickPosBtn;
    QLabel *m_posDisplay;
    QSpinBox *m_scrollSpin;
    QLabel *m_scrollDirLabel;
    // Current picked position
    int m_pickScreenX = 0;
    int m_pickScreenY = 0;
    int m_pickScreenW = 0;
    int m_pickScreenH = 0;

    QStackedWidget *m_stack;
    QPushButton *m_saveBtn;
    QLabel *m_saveStatus;
};

#endif // KEYCONFIGWIDGET_H
