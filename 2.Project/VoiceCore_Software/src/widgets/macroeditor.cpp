#include "macroeditor.h"
#include "src/protocol/hidprotocol.h"

#include <QScrollArea>
#include <QLabel>
#include <QFrame>
#include <QGridLayout>

// ============================================================
// MacroStepWidget
// ============================================================
MacroStepWidget::MacroStepWidget(int index, const MacroStep &step,
                                 QWidget *parent)
    : QWidget(parent), m_index(index)
{
    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(2, 2, 2, 2);

    // Index label
    auto *idxLabel = new QLabel(QString("#%1").arg(index + 1), this);
    idxLabel->setFixedWidth(28);
    layout->addWidget(idxLabel);

    // Type combo (now includes MOD_DOWN / MOD_UP)
    m_typeCombo = new QComboBox(this);
    m_typeCombo->addItem(QStringLiteral("按下"),      static_cast<int>(MACRO_KEY_DOWN));
    m_typeCombo->addItem(QStringLiteral("松开"),      static_cast<int>(MACRO_KEY_UP));
    m_typeCombo->addItem(QStringLiteral("延时"),      static_cast<int>(MACRO_DELAY));
    m_typeCombo->addItem(QStringLiteral("修饰按下"),  static_cast<int>(MACRO_MOD_DOWN));
    m_typeCombo->addItem(QStringLiteral("修饰松开"),  static_cast<int>(MACRO_MOD_UP));
    m_typeCombo->setCurrentIndex(static_cast<int>(step.type));
    m_typeCombo->setFixedWidth(85);
    layout->addWidget(m_typeCombo);

    // Key combo (for KEY_DOWN / KEY_UP)
    m_keyCombo = new QComboBox(this);
    populateKeyCombo();
    for (int i = 0; i < m_keyCombo->count(); ++i) {
        if (m_keyCombo->itemData(i).toUInt() == step.keycode) {
            m_keyCombo->setCurrentIndex(i);
            break;
        }
    }
    layout->addWidget(m_keyCombo);

    // Delay spin (for DELAY)
    m_delaySpin = new QSpinBox(this);
    m_delaySpin->setRange(10, 2550);
    m_delaySpin->setSingleStep(10);
    m_delaySpin->setSuffix(" ms");
    m_delaySpin->setValue(static_cast<int>(step.keycode) * 10);
    m_delaySpin->setFixedWidth(110);
    layout->addWidget(m_delaySpin);

    // Modifier panel (for MOD_DOWN / MOD_UP) — 8 checkboxes in 2×4 grid
    m_modPanel = new QWidget(this);
    auto *modGrid = new QGridLayout(m_modPanel);
    modGrid->setContentsMargins(2, 0, 2, 0);
    modGrid->setSpacing(2);

    m_modLCtrl  = new QCheckBox(QStringLiteral("LCtrl"),  m_modPanel);
    m_modLShift = new QCheckBox(QStringLiteral("LShift"), m_modPanel);
    m_modLAlt   = new QCheckBox(QStringLiteral("LAlt"),   m_modPanel);
    m_modLGui   = new QCheckBox(QStringLiteral("LWin"),   m_modPanel);
    m_modRCtrl  = new QCheckBox(QStringLiteral("RCtrl"),  m_modPanel);
    m_modRShift = new QCheckBox(QStringLiteral("RShift"), m_modPanel);
    m_modRAlt   = new QCheckBox(QStringLiteral("RAlt"),   m_modPanel);
    m_modRGui   = new QCheckBox(QStringLiteral("RWin"),   m_modPanel);

    modGrid->addWidget(m_modLCtrl,  0, 0);
    modGrid->addWidget(m_modLShift, 0, 1);
    modGrid->addWidget(m_modLAlt,   1, 0);
    modGrid->addWidget(m_modLGui,   1, 1);
    modGrid->addWidget(m_modRCtrl,  2, 0);
    modGrid->addWidget(m_modRShift, 2, 1);
    modGrid->addWidget(m_modRAlt,   3, 0);
    modGrid->addWidget(m_modRGui,   3, 1);
    m_modPanel->setFixedWidth(166);

    // Set checkboxes from step data (only if MOD_DOWN/UP)
    if (step.type == MACRO_MOD_DOWN || step.type == MACRO_MOD_UP)
        setCheckboxesFromMask(step.keycode);

    layout->addWidget(m_modPanel);

    // Up/Down buttons
    m_upBtn = new QPushButton("▲", this);
    m_upBtn->setFixedWidth(28);
    m_upBtn->setToolTip(QStringLiteral("上移"));
    layout->addWidget(m_upBtn);

    m_downBtn = new QPushButton("▼", this);
    m_downBtn->setFixedWidth(28);
    m_downBtn->setToolTip(QStringLiteral("下移"));
    layout->addWidget(m_downBtn);

    // Remove button
    m_removeBtn = new QPushButton("✕", this);
    m_removeBtn->setFixedWidth(28);
    m_removeBtn->setToolTip(QStringLiteral("删除此步"));
    m_removeBtn->setStyleSheet("QPushButton { color: red; }");
    layout->addWidget(m_removeBtn);

    // Connections
    connect(m_typeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MacroStepWidget::onTypeChanged);
    connect(m_keyCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MacroStepWidget::changed);
    connect(m_delaySpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &MacroStepWidget::changed);
    // All modifier checkboxes signal changed
    for (auto *cb : {m_modLCtrl, m_modLShift, m_modLAlt, m_modLGui,
                     m_modRCtrl, m_modRShift, m_modRAlt, m_modRGui})
        connect(cb, &QCheckBox::toggled, this, &MacroStepWidget::changed);
    connect(m_removeBtn, &QPushButton::clicked, this, [this]() {
        emit removeRequested(m_index);
    });
    connect(m_upBtn, &QPushButton::clicked, this, [this]() {
        emit moveUpRequested(m_index);
    });
    connect(m_downBtn, &QPushButton::clicked, this, [this]() {
        emit moveDownRequested(m_index);
    });

    onTypeChanged();
}

void MacroStepWidget::populateKeyCombo()
{
    m_keyCombo->clear();
    m_keyCombo->addItem("None", HID_KEY_NONE);
    // Letters
    for (char ch = 'A'; ch <= 'Z'; ++ch) {
        uint8_t code = HID_KEY_A + (ch - 'A');
        m_keyCombo->addItem(QString(ch), code);
    }
    // Numbers
    for (char ch = '1'; ch <= '9'; ++ch) {
        uint8_t code = HID_KEY_1 + (ch - '1');
        m_keyCombo->addItem(QString(ch), code);
    }
    m_keyCombo->addItem("0", HID_KEY_0);
    // Common keys
    m_keyCombo->addItem("Enter", HID_KEY_ENTER);
    m_keyCombo->addItem("Escape", HID_KEY_ESCAPE);
    m_keyCombo->addItem("Backspace", HID_KEY_BACKSPACE);
    m_keyCombo->addItem("Tab", HID_KEY_TAB);
    m_keyCombo->addItem("Space", HID_KEY_SPACE);
    m_keyCombo->addItem("-", HID_KEY_MINUS);
    m_keyCombo->addItem("=", HID_KEY_EQUAL);
    m_keyCombo->addItem("[", HID_KEY_LEFTBRACE);
    m_keyCombo->addItem("]", HID_KEY_RIGHTBRACE);
    m_keyCombo->addItem("\\", HID_KEY_BACKSLASH);
    m_keyCombo->addItem(";", HID_KEY_SEMICOLON);
    m_keyCombo->addItem("'", HID_KEY_APOSTROPHE);
    m_keyCombo->addItem(",", HID_KEY_COMMA);
    m_keyCombo->addItem(".", HID_KEY_DOT);
    m_keyCombo->addItem("/", HID_KEY_SLASH);
    m_keyCombo->addItem("`", HID_KEY_GRAVE);
    // Function keys
    for (int i = 1; i <= 12; ++i)
        m_keyCombo->addItem(QString("F%1").arg(i), HID_KEY_F1 + i - 1);
    // Navigation
    m_keyCombo->addItem("Insert", HID_KEY_INSERT);
    m_keyCombo->addItem("Delete", HID_KEY_DELETE);
    m_keyCombo->addItem("Home", HID_KEY_HOME);
    m_keyCombo->addItem("End", HID_KEY_END);
    m_keyCombo->addItem("PageUp", HID_KEY_PAGEUP);
    m_keyCombo->addItem("PageDown", HID_KEY_PAGEDOWN);
    m_keyCombo->addItem("←", HID_KEY_LEFT);
    m_keyCombo->addItem("↑", HID_KEY_UP);
    m_keyCombo->addItem("→", HID_KEY_RIGHT);
    m_keyCombo->addItem("↓", HID_KEY_DOWN);
}

void MacroStepWidget::onTypeChanged()
{
    int type = m_typeCombo->currentData().toInt();
    bool isKeyAction = (type == MACRO_KEY_DOWN || type == MACRO_KEY_UP);
    bool isModAction = (type == MACRO_MOD_DOWN || type == MACRO_MOD_UP);
    m_keyCombo->setVisible(isKeyAction);
    m_delaySpin->setVisible(type == MACRO_DELAY);
    m_modPanel->setVisible(isModAction);
    emit changed();
}

uint8_t MacroStepWidget::modMaskFromCheckboxes() const
{
    return modifierMaskFromCheckboxes(
        m_modLCtrl->isChecked(),  m_modLShift->isChecked(),
        m_modLAlt->isChecked(),   m_modLGui->isChecked(),
        m_modRCtrl->isChecked(),  m_modRShift->isChecked(),
        m_modRAlt->isChecked(),   m_modRGui->isChecked());
}

void MacroStepWidget::setCheckboxesFromMask(uint8_t mask)
{
    m_modLCtrl->setChecked(mask & HID_MOD_LCTRL);
    m_modLShift->setChecked(mask & HID_MOD_LSHIFT);
    m_modLAlt->setChecked(mask & HID_MOD_LALT);
    m_modLGui->setChecked(mask & HID_MOD_LGUI);
    m_modRCtrl->setChecked(mask & HID_MOD_RCTRL);
    m_modRShift->setChecked(mask & HID_MOD_RSHIFT);
    m_modRAlt->setChecked(mask & HID_MOD_RALT);
    m_modRGui->setChecked(mask & HID_MOD_RGUI);
}

MacroStep MacroStepWidget::step() const
{
    MacroStep s;
    s.type = static_cast<MacroStepType>(m_typeCombo->currentData().toInt());

    switch (s.type) {
    case MACRO_DELAY:
        s.keycode = static_cast<uint8_t>(m_delaySpin->value() / 10);
        break;
    case MACRO_MOD_DOWN:
    case MACRO_MOD_UP:
        s.keycode = modMaskFromCheckboxes();
        break;
    default: // KEY_DOWN / KEY_UP
        s.keycode = static_cast<uint8_t>(m_keyCombo->currentData().toUInt());
        break;
    }
    return s;
}

void MacroStepWidget::setStep(const MacroStep &step)
{
    m_typeCombo->setCurrentIndex(static_cast<int>(step.type));

    switch (step.type) {
    case MACRO_DELAY:
        m_delaySpin->setValue(static_cast<int>(step.keycode) * 10);
        break;
    case MACRO_MOD_DOWN:
    case MACRO_MOD_UP:
        setCheckboxesFromMask(step.keycode);
        break;
    default: // KEY_DOWN / KEY_UP
        for (int i = 0; i < m_keyCombo->count(); ++i) {
            if (m_keyCombo->itemData(i).toUInt() == step.keycode) {
                m_keyCombo->setCurrentIndex(i);
                break;
            }
        }
        break;
    }
}

void MacroStepWidget::setIndex(int index)
{
    m_index = index;
}

// ============================================================
// MacroEditor (unchanged below)
// ============================================================
MacroEditor::MacroEditor(QWidget *parent)
    : QWidget(parent)
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    auto *group = new QGroupBox(QStringLiteral("宏步骤"), this);
    auto *groupLayout = new QVBoxLayout(group);

    // Scroll area for steps
    auto *scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);

    auto *stepsContainer = new QWidget(scrollArea);
    m_stepsLayout = new QVBoxLayout(stepsContainer);
    m_stepsLayout->setSpacing(4);
    m_stepsLayout->addStretch();

    scrollArea->setWidget(stepsContainer);
    groupLayout->addWidget(scrollArea);

    // Add step button
    m_addBtn = new QPushButton(QStringLiteral("+ 添加步骤"), this);
    m_addBtn->setStyleSheet("QPushButton { padding: 6px; font-weight: bold; }");
    groupLayout->addWidget(m_addBtn);

    mainLayout->addWidget(group);

    connect(m_addBtn, &QPushButton::clicked, this, &MacroEditor::onAddStep);
}

void MacroEditor::setSteps(const QList<MacroStep> &steps)
{
    m_steps = steps;
    rebuildList();
}

QList<MacroStep> MacroEditor::steps() const
{
    QList<MacroStep> result;
    for (int i = 0; i < m_stepsLayout->count(); ++i) {
        auto *w = m_stepsLayout->itemAt(i)->widget();
        auto *stepW = qobject_cast<MacroStepWidget*>(w);
        if (stepW)
            result.append(stepW->step());
    }
    return result;
}

void MacroEditor::setMaxSteps(int maxSteps)
{
    m_maxSteps = qBound(1, maxSteps, 255);
}

void MacroEditor::onAddStep()
{
    m_steps = steps();
    if (m_steps.size() >= m_maxSteps)
        return;

    MacroStep step;
    step.type = MACRO_KEY_DOWN;
    step.keycode = HID_KEY_NONE;
    m_steps.append(step);
    rebuildList();
    emit changed();
}

void MacroEditor::onRemoveStep(int index)
{
    if (index >= 0 && index < m_steps.size()) {
        m_steps.removeAt(index);
        rebuildList();
        emit changed();
    }
}

void MacroEditor::onMoveUp(int index)
{
    if (index > 0 && index < m_steps.size()) {
        m_steps.swapItemsAt(index, index - 1);
        rebuildList();
        emit changed();
    }
}

void MacroEditor::onMoveDown(int index)
{
    if (index >= 0 && index < m_steps.size() - 1) {
        m_steps.swapItemsAt(index, index + 1);
        rebuildList();
        emit changed();
    }
}

void MacroEditor::rebuildList()
{
    QLayoutItem *item;
    while ((item = m_stepsLayout->takeAt(0)) != nullptr) {
        delete item->widget();
        delete item;
    }

    for (int i = 0; i < m_steps.size(); ++i) {
        auto *stepW = new MacroStepWidget(i, m_steps[i], this);
        connect(stepW, &MacroStepWidget::removeRequested,
                this, &MacroEditor::onRemoveStep);
        connect(stepW, &MacroStepWidget::moveUpRequested,
                this, &MacroEditor::onMoveUp);
        connect(stepW, &MacroStepWidget::moveDownRequested,
                this, &MacroEditor::onMoveDown);
        connect(stepW, &MacroStepWidget::changed, this, &MacroEditor::changed);
        m_stepsLayout->addWidget(stepW);
    }

    if (m_steps.isEmpty()) {
        auto *emptyLabel = new QLabel(QStringLiteral("暂无步骤。点击「+ 添加步骤」开始。"), this);
        emptyLabel->setStyleSheet("color: #888; padding: 12px;");
        m_stepsLayout->addWidget(emptyLabel);
    }

    m_stepsLayout->addStretch();
}
