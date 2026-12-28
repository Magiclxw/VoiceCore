#include "keyconfigwidget.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QScrollArea>
#include <QFrame>
#include <QTimer>
#include <QGuiApplication>
#include <QScreen>

KeyConfigWidget::KeyConfigWidget(uint8_t buttonId, QWidget *parent, bool typeSelectable)
    : QWidget(parent),
      m_buttonId(buttonId),
      m_fixedType(fixedTypeForId(buttonId)),
      m_typeSelectable(typeSelectable)
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(8, 6, 8, 6);
    mainLayout->setSpacing(4);

    // === Header: label only (enabled state determined by hardware) ===
    auto *headerLayout = new QHBoxLayout();
    m_buttonLabel = new QLabel(this);
    m_buttonLabel->setStyleSheet("font-size: 13px; font-weight: bold; padding: 2px;");
    headerLayout->addWidget(m_buttonLabel);
    headerLayout->addStretch();
    mainLayout->addLayout(headerLayout);

    // === Separator ===
    auto *sep = new QFrame(this);
    sep->setFrameShape(QFrame::HLine);
    sep->setFrameShadow(QFrame::Sunken);
    m_headerSep = sep;
    mainLayout->addWidget(sep);

    // === Optional action-type selector (used by the voice action editor) ===
    if (m_typeSelectable) {
        auto *typeRow = new QHBoxLayout();
        auto *typeLabel = new QLabel(QStringLiteral("操作类型:"), this);
        typeRow->addWidget(typeLabel);
        m_typeCombo = new QComboBox(this);
        m_typeCombo->addItem(QStringLiteral("组合键"), ACTION_COMBO);
        m_typeCombo->addItem(QStringLiteral("宏序列"), ACTION_MACRO);
        typeRow->addWidget(m_typeCombo, 1);
        mainLayout->addLayout(typeRow);
    }

    // === Type hint ===
    QStringList typeNames = { QStringLiteral("组合键"), QStringLiteral("宏序列"),
                              QStringLiteral("自动点击") };
    int typeIdx = static_cast<int>(m_fixedType) - 1;
    QString typeLabel = (typeIdx >= 0 && typeIdx < typeNames.size())
        ? typeNames[typeIdx] : QStringLiteral("未知");
    m_typeHint = new QLabel(QStringLiteral("类型: %1").arg(typeLabel), this);
    m_typeHint->setStyleSheet("color: #888; font-style: italic; font-size: 11px;");
    m_typeHint->setVisible(!m_typeSelectable);
    mainLayout->addWidget(m_typeHint);

    // === Stacked widget ===
    m_stack = new QStackedWidget(this);

    // Page 0: Combo (modifiers + up to 6 keys)
    m_comboPage = new QWidget(this);
    auto *comboLayout = new QVBoxLayout(m_comboPage);
    comboLayout->setSpacing(4);

    // --- Modifier group ---
    auto *modGroup = new QGroupBox(QStringLiteral("修饰键"), m_comboPage);
    auto *modGrid = new QHBoxLayout(modGroup);
    auto *leftCol = new QVBoxLayout();
    m_modLCtrl  = new QCheckBox(QStringLiteral("左 Ctrl"), modGroup);
    m_modLShift = new QCheckBox(QStringLiteral("左 Shift"), modGroup);
    m_modLAlt   = new QCheckBox(QStringLiteral("左 Alt"), modGroup);
    m_modLGui   = new QCheckBox(QStringLiteral("左 Win"), modGroup);
    leftCol->addWidget(m_modLCtrl);
    leftCol->addWidget(m_modLShift);
    leftCol->addWidget(m_modLAlt);
    leftCol->addWidget(m_modLGui);
    auto *rightCol = new QVBoxLayout();
    m_modRCtrl  = new QCheckBox(QStringLiteral("右 Ctrl"), modGroup);
    m_modRShift = new QCheckBox(QStringLiteral("右 Shift"), modGroup);
    m_modRAlt   = new QCheckBox(QStringLiteral("右 Alt"), modGroup);
    m_modRGui   = new QCheckBox(QStringLiteral("右 Win"), modGroup);
    rightCol->addWidget(m_modRCtrl);
    rightCol->addWidget(m_modRShift);
    rightCol->addWidget(m_modRAlt);
    rightCol->addWidget(m_modRGui);
    modGrid->addLayout(leftCol);
    modGrid->addLayout(rightCol);
    comboLayout->addWidget(modGroup);

    // --- Key selectors (up to 6) ---
    auto *keyGroup = new QGroupBox(QStringLiteral("键码（最多6个）"), m_comboPage);
    auto *keyForm = new QFormLayout(keyGroup);
    keyForm->setSpacing(4);
    for (int i = 0; i < MAX_COMBO_KEYS; ++i) {
        m_comboKeyCombos[i] = new QComboBox(m_comboPage);
        populateKeyCombo(m_comboKeyCombos[i]);
        keyForm->addRow(QStringLiteral("键%1:").arg(i + 1), m_comboKeyCombos[i]);
    }
    comboLayout->addWidget(keyGroup);
    comboLayout->addStretch();
    m_stack->addWidget(m_comboPage);   // Index 0

    // Page 1: Macro
    m_macroPage = new QWidget(this);
    auto *macroLayout = new QVBoxLayout(m_macroPage);
    m_macroEditor = new MacroEditor(m_macroPage);
    macroLayout->addWidget(m_macroEditor);
    m_stack->addWidget(m_macroPage);   // Index 1

    // Page 2: Auto Click
    m_autoClickPage = new QWidget(this);
    auto *acLayout = new QVBoxLayout(m_autoClickPage);
    acLayout->setSpacing(8);
    auto *acGroup = new QGroupBox(QStringLiteral("自动点击设置"), m_autoClickPage);
    auto *acForm = new QFormLayout(acGroup);

    m_clickTypeCombo = new QComboBox(m_autoClickPage);
    m_clickTypeCombo->addItem(QStringLiteral("鼠标点击"), AUTO_CLICK_MOUSE);
    m_clickTypeCombo->addItem(QStringLiteral("按键点击"), AUTO_CLICK_KEY);
    acForm->addRow(QStringLiteral("类型:"), m_clickTypeCombo);

    // --- Mouse button selector (for mouse type) ---
    m_mouseBtnCombo = new QComboBox(m_autoClickPage);
    m_mouseBtnCombo->addItem(QStringLiteral("左键"), MOUSE_BTN_LEFT);
    m_mouseBtnCombo->addItem(QStringLiteral("右键"), MOUSE_BTN_RIGHT);
    m_mouseBtnCombo->addItem(QStringLiteral("中键"), MOUSE_BTN_MIDDLE);
    acForm->addRow(QStringLiteral("鼠标按键:"), m_mouseBtnCombo);

    // --- Position picker row (for mouse type) ---
    auto *posRow = new QHBoxLayout();
    m_pickPosBtn = new QPushButton(QStringLiteral("选择位置"), m_autoClickPage);
    m_pickPosBtn->setStyleSheet(
        "QPushButton { padding: 4px 12px; background: #ff9800; color: white; "
        "border: none; border-radius: 3px; }"
        "QPushButton:hover { background: #f57c00; }");
    m_pickPosBtn->setToolTip(QStringLiteral("点击后在屏幕上选择鼠标点击位置"));
    posRow->addWidget(m_pickPosBtn);

    m_posDisplay = new QLabel(QStringLiteral("未设置"), m_autoClickPage);
    m_posDisplay->setStyleSheet("color: #888; font-size: 11px; padding-left: 4px;");
    posRow->addWidget(m_posDisplay, 1);
    acForm->addRow(QStringLiteral("坐标:"), posRow);

    // --- Scroll wheel (for mouse type) ---
    auto *scrollRow = new QHBoxLayout();
    m_scrollSpin = new QSpinBox(m_autoClickPage);
    m_scrollSpin->setRange(-127, 127);
    m_scrollSpin->setValue(0);
    m_scrollSpin->setSuffix(QStringLiteral(" 格"));
    m_scrollSpin->setSpecialValueText(QStringLiteral("不滚动"));
    scrollRow->addWidget(m_scrollSpin);
    m_scrollDirLabel = new QLabel(QStringLiteral("(正=下滚, 负=上滚)"), m_autoClickPage);
    m_scrollDirLabel->setStyleSheet("color: #888; font-size: 10px;");
    scrollRow->addWidget(m_scrollDirLabel);
    scrollRow->addStretch();
    acForm->addRow(QStringLiteral("滚轮:"), scrollRow);

    m_clickKeyCombo = new QComboBox(m_autoClickPage);
    populateKeyCombo(m_clickKeyCombo);
    acForm->addRow(QStringLiteral("按键:"), m_clickKeyCombo);

    m_infiniteCheck = new QCheckBox(QStringLiteral("无限点击"), m_autoClickPage);
    m_infiniteCheck->setToolTip(QStringLiteral("持续点击直到再次按下该物理按键停止"));
    acForm->addRow(m_infiniteCheck);
    m_clickCountSpin = new QSpinBox(m_autoClickPage);
    m_clickCountSpin->setRange(1, 255);
    m_clickCountSpin->setValue(1);
    m_clickCountSpin->setSuffix(QStringLiteral(" 次"));
    acForm->addRow(QStringLiteral("点击次数:"), m_clickCountSpin);
    m_clickIntervalSpin = new QSpinBox(m_autoClickPage);
    m_clickIntervalSpin->setRange(10, 2550);
    m_clickIntervalSpin->setSingleStep(10);
    m_clickIntervalSpin->setValue(100);
    m_clickIntervalSpin->setSuffix(QStringLiteral(" ms"));
    acForm->addRow(QStringLiteral("点击间隔:"), m_clickIntervalSpin);
    acLayout->addWidget(acGroup);
    auto *acHint = new QLabel(
        QStringLiteral("提示：按键点击使用 HID 键码模拟按键按下和释放；鼠标点击可设置鼠标按键、屏幕定位坐标和滚轮值。"), m_autoClickPage);
    acHint->setWordWrap(true);
    acHint->setStyleSheet("color: #888; font-size: 11px; padding: 2px;");
    acLayout->addWidget(acHint);
    acLayout->addStretch();
    m_stack->addWidget(m_autoClickPage);  // Index 2

    mainLayout->addWidget(m_stack, 1);

    // === Save button row ===
    auto *saveLayout = new QHBoxLayout();
    saveLayout->setSpacing(6);
    m_saveBtn = new QPushButton(QStringLiteral("发送到设备"), this);
    m_saveBtn->setStyleSheet(
        "QPushButton { padding: 5px 14px; font-weight: bold; background: #1976d2; "
        "color: white; border: none; border-radius: 3px; }"
        "QPushButton:hover { background: #1565c0; }"
        "QPushButton:pressed { background: #0d47a1; }");
    m_saveBtn->setToolTip(QStringLiteral("将此按键配置发送到设备并保存到 Flash"));
    saveLayout->addWidget(m_saveBtn);

    m_saveStatus = new QLabel(this);
    m_saveStatus->setStyleSheet("font-size: 11px; color: #4caf50;");
    saveLayout->addWidget(m_saveStatus);
    saveLayout->addStretch();
    mainLayout->addLayout(saveLayout);

    // Show the page matching this button's fixed type
    m_stack->setCurrentIndex(static_cast<int>(m_fixedType) - 1);

    // === Connections ===
    for (auto *cb : {m_modLCtrl, m_modLShift, m_modLAlt, m_modLGui,
                     m_modRCtrl, m_modRShift, m_modRAlt, m_modRGui})
        connect(cb, &QCheckBox::toggled, this, &KeyConfigWidget::onConfigChanged);
    for (int i = 0; i < MAX_COMBO_KEYS; ++i)
        connect(m_comboKeyCombos[i], QOverload<int>::of(&QComboBox::currentIndexChanged),
                this, &KeyConfigWidget::onConfigChanged);
    connect(m_macroEditor, &MacroEditor::changed, this, &KeyConfigWidget::onConfigChanged);
    connect(m_clickTypeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this]() {
                bool isKey = (m_clickTypeCombo->currentData().toUInt() == AUTO_CLICK_KEY);
                bool isMouse = (m_clickTypeCombo->currentData().toUInt() == AUTO_CLICK_MOUSE);
                m_clickKeyCombo->setVisible(isKey);
                m_mouseBtnCombo->setVisible(isMouse);
                m_pickPosBtn->setVisible(isMouse);
                m_posDisplay->setVisible(isMouse);
                m_posDisplay->parentWidget()->layout()->invalidate();
                m_scrollSpin->setVisible(isMouse);
                m_scrollDirLabel->setVisible(isMouse);
                onConfigChanged();
            });
    connect(m_clickKeyCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &KeyConfigWidget::onConfigChanged);
    connect(m_infiniteCheck, &QCheckBox::toggled, this, [this](bool checked) {
        m_clickCountSpin->setEnabled(!checked);
        onConfigChanged();
    });
    connect(m_clickCountSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &KeyConfigWidget::onConfigChanged);
    connect(m_clickIntervalSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &KeyConfigWidget::onConfigChanged);

    // Mouse button combo
    connect(m_mouseBtnCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &KeyConfigWidget::onConfigChanged);

    // Position picker button
    connect(m_pickPosBtn, &QPushButton::clicked, this, [this]() {
        // Keep the dialog visible while the full-screen picker is shown.
        // Hiding a modal dialog here makes QDialog::exec() exit on some
        // Windows/Qt combinations, which closes the configuration window.
        QPoint picked = ScreenPicker::pickCoordinate(this);

        // Bring the still-open configuration dialog back to the foreground.
        if (QWidget *dialog = window()) {
            dialog->raise();
            dialog->activateWindow();
        }

        if (picked.x() != 0 || picked.y() != 0) {
            m_pickScreenX = picked.x();
            m_pickScreenY = picked.y();
            // Save screen dimensions for coordinate conversion
            QScreen *screen = QGuiApplication::primaryScreen();
            if (screen) {
                m_pickScreenW = screen->geometry().width();
                m_pickScreenH = screen->geometry().height();
            }
            int x4096 = (4096 * m_pickScreenX) / m_pickScreenW;
            int y4096 = (4096 * m_pickScreenY) / m_pickScreenH;
            m_posDisplay->setText(
                QStringLiteral("屏幕(%1,%2) → 绝对(%3,%4)")
                    .arg(m_pickScreenX).arg(m_pickScreenY)
                    .arg(x4096).arg(y4096));
            m_posDisplay->setStyleSheet("color: #1976d2; font-size: 11px; padding-left: 4px;");
            onConfigChanged();
        }
    });

    // Scroll wheel
    connect(m_scrollSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &KeyConfigWidget::onConfigChanged);

    connect(m_saveBtn, &QPushButton::clicked, this, &KeyConfigWidget::onSaveClicked);

    if (m_typeSelectable && m_typeCombo) {
        connect(m_typeCombo, &QComboBox::currentIndexChanged, this, [this](int) {
            if (m_typeUpdating)
                return;
            m_fixedType = static_cast<ActionType>(m_typeCombo->currentData().toInt());
            m_stack->setCurrentIndex(static_cast<int>(m_fixedType) - 1);
            if (m_typeHint) {
                m_typeHint->setText(
                    QStringLiteral("类型: %1").arg(
                        m_fixedType == ACTION_MACRO ? QStringLiteral("宏序列")
                                                    : QStringLiteral("组合键")));
            }
            emit changed();
        });
    }
}

void KeyConfigWidget::populateKeyCombo(QComboBox *combo)
{
    combo->clear();
    combo->addItem(QStringLiteral("无"), HID_KEY_NONE);
    for (char ch = 'A'; ch <= 'Z'; ++ch)
        combo->addItem(QString(ch), HID_KEY_A + (ch - 'A'));
    for (char ch = '1'; ch <= '9'; ++ch)
        combo->addItem(QString(ch), HID_KEY_1 + (ch - '1'));
    combo->addItem("0", HID_KEY_0);
    combo->addItem(QStringLiteral("回车"), HID_KEY_ENTER);
    combo->addItem(QStringLiteral("ESC"), HID_KEY_ESCAPE);
    combo->addItem(QStringLiteral("退格"), HID_KEY_BACKSPACE);
    combo->addItem(QStringLiteral("Tab"), HID_KEY_TAB);
    combo->addItem(QStringLiteral("空格"), HID_KEY_SPACE);
    combo->addItem("-", HID_KEY_MINUS);
    combo->addItem("=", HID_KEY_EQUAL);
    combo->addItem("[", HID_KEY_LEFTBRACE);
    combo->addItem("]", HID_KEY_RIGHTBRACE);
    combo->addItem("\\", HID_KEY_BACKSLASH);
    combo->addItem(";", HID_KEY_SEMICOLON);
    combo->addItem("'", HID_KEY_APOSTROPHE);
    combo->addItem(",", HID_KEY_COMMA);
    combo->addItem(".", HID_KEY_DOT);
    combo->addItem("/", HID_KEY_SLASH);
    combo->addItem("`", HID_KEY_GRAVE);
    for (int i = 1; i <= 12; ++i)
        combo->addItem(QString("F%1").arg(i), HID_KEY_F1 + i - 1);
    combo->addItem(QStringLiteral("插入"), HID_KEY_INSERT);
    combo->addItem(QStringLiteral("删除"), HID_KEY_DELETE);
    combo->addItem(QStringLiteral("Home"), HID_KEY_HOME);
    combo->addItem(QStringLiteral("End"), HID_KEY_END);
    combo->addItem(QStringLiteral("上翻页"), HID_KEY_PAGEUP);
    combo->addItem(QStringLiteral("下翻页"), HID_KEY_PAGEDOWN);
    combo->addItem(QStringLiteral("←"), HID_KEY_LEFT);
    combo->addItem(QStringLiteral("↑"), HID_KEY_UP);
    combo->addItem(QStringLiteral("→"), HID_KEY_RIGHT);
    combo->addItem(QStringLiteral("↓"), HID_KEY_DOWN);
    combo->addItem(QStringLiteral("截屏"), HID_KEY_SYSRQ);
    combo->addItem(QStringLiteral("滚动锁定"), HID_KEY_SCROLLLOCK);
    combo->addItem(QStringLiteral("暂停"), HID_KEY_PAUSE);
    combo->addItem(QStringLiteral("大写锁定"), HID_KEY_CAPSLOCK);
    combo->addItem(QStringLiteral("数字锁定"), HID_KEY_KP_NUMLOCK);
    combo->addItem(QStringLiteral("菜单"), HID_KEY_APPLICATION);
    combo->addItem(QStringLiteral("播放/暂停"), HID_KEY_MEDIA_PLAYPAUSE);
    combo->addItem(QStringLiteral("停止"), HID_KEY_MEDIA_STOP);
    combo->addItem(QStringLiteral("上一曲"), HID_KEY_MEDIA_PREV);
    combo->addItem(QStringLiteral("下一曲"), HID_KEY_MEDIA_NEXT);
    combo->addItem(QStringLiteral("音量+"), HID_KEY_MEDIA_VOL_UP);
    combo->addItem(QStringLiteral("音量-"), HID_KEY_MEDIA_VOL_DOWN);
    combo->addItem(QStringLiteral("静音"), HID_KEY_MEDIA_MUTE);
}

void KeyConfigWidget::onConfigChanged()  { emit changed(); }
void KeyConfigWidget::onSaveClicked()    { emit saveToDeviceRequested(m_buttonId); }

void KeyConfigWidget::setAction(const KeyAction &action)
{
    // Local copy avoids potential struct alignment issues with const reference
    KeyAction act = action;

    if (m_typeSelectable &&
        (act.actionType == ACTION_COMBO || act.actionType == ACTION_MACRO)) {
        m_fixedType = act.actionType;
        m_typeUpdating = true;
        if (m_typeCombo) {
            const int idx = m_typeCombo->findData(static_cast<int>(m_fixedType));
            if (idx >= 0)
                m_typeCombo->setCurrentIndex(idx);
        }
        m_typeUpdating = false;
        m_stack->setCurrentIndex(static_cast<int>(m_fixedType) - 1);
    }

    m_buttonLabel->setText(
        QStringLiteral("%1 #%2")
            .arg(QString::fromUtf8(categoryNameForId(act.buttonId)))
            .arg(localIndexForId(act.buttonId) + 1));

    m_saveStatus->clear();

    // Combo modifiers
    m_modLCtrl->setChecked(act.modifierMask & HID_MOD_LCTRL);
    m_modLShift->setChecked(act.modifierMask & HID_MOD_LSHIFT);
    m_modLAlt->setChecked(act.modifierMask & HID_MOD_LALT);
    m_modLGui->setChecked(act.modifierMask & HID_MOD_LGUI);
    m_modRCtrl->setChecked(act.modifierMask & HID_MOD_RCTRL);
    m_modRShift->setChecked(act.modifierMask & HID_MOD_RSHIFT);
    m_modRAlt->setChecked(act.modifierMask & HID_MOD_RALT);
    m_modRGui->setChecked(act.modifierMask & HID_MOD_RGUI);

    // Combo keycodes (up to 6)
    for (int i = 0; i < MAX_COMBO_KEYS; ++i) {
        uint8_t target = (i < act.comboKeyCount) ? act.comboKeycodes[i] : static_cast<uint8_t>(HID_KEY_NONE);
        QComboBox *combo = m_comboKeyCombos[i];
        for (int j = 0; j < combo->count(); ++j) {
            if (combo->itemData(j).toUInt() == target) {
                combo->setCurrentIndex(j);
                break;
            }
        }
    }

    // Macro
    m_macroEditor->setSteps(act.macroSteps);

    // Auto click
    m_clickTypeCombo->setCurrentIndex(0);
    for (int i = 0; i < m_clickTypeCombo->count(); ++i) {
        if (m_clickTypeCombo->itemData(i).toUInt() == static_cast<uint8_t>(act.autoClickType)) {
            m_clickTypeCombo->setCurrentIndex(i);
            break;
        }
    }

    bool isKey = (act.autoClickType == AUTO_CLICK_KEY);
    bool isMouse = (act.autoClickType == AUTO_CLICK_MOUSE);

    // Mouse button
    for (int i = 0; i < m_mouseBtnCombo->count(); ++i) {
        if (m_mouseBtnCombo->itemData(i).toUInt() == act.autoClickMouseButton) {
            m_mouseBtnCombo->setCurrentIndex(i);
            break;
        }
    }
    m_mouseBtnCombo->setVisible(isMouse);

    // Position display
    m_pickScreenX = 0;
    m_pickScreenY = 0;
    m_pickScreenW = 0;
    m_pickScreenH = 0;
    if (isMouse && (act.autoClickTargetX != 0 || act.autoClickTargetY != 0)) {
        // Try to reverse-calculate screen position from absolute 4096 coordinates
        m_pickScreenW = QGuiApplication::primaryScreen()
            ? QGuiApplication::primaryScreen()->geometry().width() : 1920;
        m_pickScreenH = QGuiApplication::primaryScreen()
            ? QGuiApplication::primaryScreen()->geometry().height() : 1080;
        m_pickScreenX = (act.autoClickTargetX * m_pickScreenW) / 4096;
        m_pickScreenY = (act.autoClickTargetY * m_pickScreenH) / 4096;
        m_posDisplay->setText(
            QStringLiteral("屏幕(%1,%2) → 绝对(%3,%4)")
                .arg(m_pickScreenX).arg(m_pickScreenY)
                .arg(act.autoClickTargetX).arg(act.autoClickTargetY));
        m_posDisplay->setStyleSheet("color: #1976d2; font-size: 11px; padding-left: 4px;");
    } else {
        m_posDisplay->setText(QStringLiteral("未设置"));
        m_posDisplay->setStyleSheet("color: #888; font-size: 11px; padding-left: 4px;");
    }
    m_pickPosBtn->setVisible(isMouse);
    m_posDisplay->setVisible(isMouse);

    // Scroll wheel
    m_scrollSpin->setValue(static_cast<int>(static_cast<int8_t>(act.autoClickScrollValue)));
    m_scrollSpin->setVisible(isMouse);
    m_scrollDirLabel->setVisible(isMouse);

    // Key combo
    m_clickKeyCombo->setVisible(isKey);
    for (int i = 0; i < m_clickKeyCombo->count(); ++i) {
        if (m_clickKeyCombo->itemData(i).toUInt() == act.autoClickKeycode) {
            m_clickKeyCombo->setCurrentIndex(i);
            break;
        }
    }
    bool infinite = act.isInfiniteClick();
    m_infiniteCheck->setChecked(infinite);
    m_clickCountSpin->setEnabled(!infinite);
    m_clickCountSpin->setValue(infinite ? 1 : act.autoClickCount);
    m_clickIntervalSpin->setValue(static_cast<int>(act.autoClickIntervalMs));
}

KeyAction KeyConfigWidget::action() const
{
    KeyAction act;
    act.buttonId = m_buttonId;
    act.actionType = m_fixedType;
    // enabled is determined by hardware, not configurable via UI

    // Combo modifiers
    act.modifierMask = 0;
    if (m_modLCtrl->isChecked())  act.modifierMask |= HID_MOD_LCTRL;
    if (m_modLShift->isChecked()) act.modifierMask |= HID_MOD_LSHIFT;
    if (m_modLAlt->isChecked())   act.modifierMask |= HID_MOD_LALT;
    if (m_modLGui->isChecked())   act.modifierMask |= HID_MOD_LGUI;
    if (m_modRCtrl->isChecked())  act.modifierMask |= HID_MOD_RCTRL;
    if (m_modRShift->isChecked()) act.modifierMask |= HID_MOD_RSHIFT;
    if (m_modRAlt->isChecked())   act.modifierMask |= HID_MOD_RALT;
    if (m_modRGui->isChecked())   act.modifierMask |= HID_MOD_RGUI;

    // Combo keycodes
    act.comboKeyCount = 0;
    for (int i = 0; i < MAX_COMBO_KEYS; ++i) {
        uint8_t code = static_cast<uint8_t>(m_comboKeyCombos[i]->currentData().toUInt());
        if (code != HID_KEY_NONE && act.comboKeyCount < MAX_COMBO_KEYS) {
            act.comboKeycodes[act.comboKeyCount++] = code;
        }
    }

    // Macro
    act.macroSteps = m_macroEditor->steps();

    // Auto click
    act.autoClickType = static_cast<AutoClickType>(
        static_cast<uint8_t>(m_clickTypeCombo->currentData().toUInt()));

    // Mouse-specific data
    act.autoClickMouseButton = static_cast<uint8_t>(m_mouseBtnCombo->currentData().toUInt());
    if (m_pickScreenW > 0 && m_pickScreenH > 0) {
        act.autoClickTargetX = static_cast<uint16_t>(
            (4096 * static_cast<quint64>(m_pickScreenX)) / m_pickScreenW);
        act.autoClickTargetY = static_cast<uint16_t>(
            (4096 * static_cast<quint64>(m_pickScreenY)) / m_pickScreenH);
    }
    // Store scroll value as uint8_t (bit 7 = direction sign)
    int scrollVal = m_scrollSpin->value();
    if (scrollVal < 0) {
        // Store negative as two's complement for 8-bit
        act.autoClickScrollValue = static_cast<uint8_t>(256 + scrollVal);
    } else {
        act.autoClickScrollValue = static_cast<uint8_t>(scrollVal);
    }

    // Key-specific data
    act.autoClickKeycode = static_cast<uint8_t>(m_clickKeyCombo->currentData().toUInt());
    if (m_infiniteCheck->isChecked())
        act.autoClickCount = INFINITE_CLICKS;
    else
        act.autoClickCount = static_cast<uint8_t>(m_clickCountSpin->value());
    act.autoClickIntervalMs = static_cast<uint16_t>(m_clickIntervalSpin->value());

    return act;
}

void KeyConfigWidget::setButtonLabel(const QString &label)
{
    m_buttonLabel->setText(label);
}

void KeyConfigWidget::setSaveVisible(bool visible)
{
    if (m_saveBtn)
        m_saveBtn->setVisible(visible);
    if (m_saveStatus)
        m_saveStatus->setVisible(visible);
}

void KeyConfigWidget::setHeaderVisible(bool visible)
{
    if (m_buttonLabel)
        m_buttonLabel->setVisible(visible);
    if (m_headerSep)
        m_headerSep->setVisible(visible);
    if (m_typeHint)
        m_typeHint->setVisible(visible && !m_typeSelectable);
}

void KeyConfigWidget::showSavedFeedback(bool ok)
{
    if (ok) {
        m_saveStatus->setText(QStringLiteral("✓ 已发送"));
        m_saveStatus->setStyleSheet("font-size: 11px; color: #4caf50;");
    } else {
        m_saveStatus->setText(QStringLiteral("✗ 发送失败"));
        m_saveStatus->setStyleSheet("font-size: 11px; color: #e53935;");
    }
    QTimer::singleShot(3000, this, [this]() { m_saveStatus->clear(); });
}
