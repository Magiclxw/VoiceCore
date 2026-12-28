#ifndef MACROEDITOR_H
#define MACROEDITOR_H

#include <QWidget>
#include <QListWidget>
#include <QComboBox>
#include <QPushButton>
#include <QSpinBox>
#include <QCheckBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>

#include "src/core/keyaction.h"

// ============================================================
// MacroEditor – Widget for editing a macro sequence
// Allows adding/removing/reordering macro steps
// ============================================================
class MacroStepWidget : public QWidget
{
    Q_OBJECT
public:
    explicit MacroStepWidget(int index, const MacroStep &step,
                             QWidget *parent = nullptr);

    MacroStep step() const;
    void setStep(const MacroStep &step);
    void setIndex(int index);

signals:
    void removeRequested(int index);
    void moveUpRequested(int index);
    void moveDownRequested(int index);
    void changed();

private:
    void populateKeyCombo();
    void onTypeChanged();
    uint8_t modMaskFromCheckboxes() const;
    void setCheckboxesFromMask(uint8_t mask);

    int m_index;
    QComboBox *m_typeCombo;
    QComboBox *m_keyCombo;
    QSpinBox  *m_delaySpin;
    QWidget   *m_modPanel;      // modifier checkbox panel
    QCheckBox *m_modLCtrl;
    QCheckBox *m_modLShift;
    QCheckBox *m_modLAlt;
    QCheckBox *m_modLGui;
    QCheckBox *m_modRCtrl;
    QCheckBox *m_modRShift;
    QCheckBox *m_modRAlt;
    QCheckBox *m_modRGui;
    QPushButton *m_removeBtn;
    QPushButton *m_upBtn;
    QPushButton *m_downBtn;
};

// ============================================================
class MacroEditor : public QWidget
{
    Q_OBJECT
public:
    explicit MacroEditor(QWidget *parent = nullptr);

    void setSteps(const QList<MacroStep> &steps);
    QList<MacroStep> steps() const;
    void setMaxSteps(int maxSteps);

signals:
    void changed();

private slots:
    void onAddStep();
    void onRemoveStep(int index);
    void onMoveUp(int index);
    void onMoveDown(int index);
    void rebuildList();

private:
    QList<MacroStep> m_steps;
    QVBoxLayout *m_stepsLayout;
    QPushButton *m_addBtn;
    int m_maxSteps = 25;  // key macro default; voice editor raises via setMaxSteps()
};

#endif // MACROEDITOR_H
