#include "voiceactiondialog.h"
#include "keyconfigwidget.h"
#include "recordedmacroeditor.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QCheckBox>
#include <QComboBox>
#include <QStackedWidget>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QLabel>
#include <QMessageBox>

VoiceActionDialog::VoiceActionDialog(const QString &commandText,
                                     const KeyAction &action,
                                     QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("自定义语音操作"));
    setMinimumSize(520, 560);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 8, 10, 8);
    layout->setSpacing(6);

    auto *caption = new QLabel(
        QStringLiteral("语音指令：%1").arg(commandText), this);
    caption->setStyleSheet("font-size: 13px; font-weight: bold;");
    layout->addWidget(caption);

    auto *hint = new QLabel(
        QStringLiteral("不启用时执行设备原始操作；启用后，识别到该语音指令时执行下面配置的操作。"),
        this);
    hint->setWordWrap(true);
    hint->setStyleSheet("color: #888; font-size: 11px;");
    layout->addWidget(hint);

    const bool custom =
        (action.actionType == ACTION_COMBO ||
         action.actionType == ACTION_MACRO ||
         action.actionType == ACTION_MEDIA);

    m_enableCheck = new QCheckBox(QStringLiteral("启用自定义操作"), this);
    m_enableCheck->setChecked(custom);
    layout->addWidget(m_enableCheck);

    auto *typeRow = new QHBoxLayout();
    typeRow->addWidget(new QLabel(QStringLiteral("操作类型:"), this));
    m_typeCombo = new QComboBox(this);
    m_typeCombo->addItem(QStringLiteral("组合键"), static_cast<int>(ACTION_COMBO));
    m_typeCombo->addItem(QStringLiteral("宏序列"), static_cast<int>(ACTION_MACRO));
    m_typeCombo->addItem(QStringLiteral("多媒体控制"), static_cast<int>(ACTION_MEDIA));
    typeRow->addWidget(m_typeCombo, 1);
    layout->addLayout(typeRow);

    m_stack = new QStackedWidget(this);

    // Combo editor: reuse KeyConfigWidget restricted to the combo page.
    m_comboEditor = new KeyConfigWidget(0, this, false);
    m_comboEditor->setButtonLabel(QStringLiteral("组合键"));
    m_comboEditor->setSaveVisible(false);
    m_comboEditor->setHeaderVisible(false);
    m_stack->addWidget(m_comboEditor);

    // Macro editor: record the real key operations.
    m_macroEditor = new RecordedMacroEditor(this);
    m_stack->addWidget(m_macroEditor);

    // Multimedia / consumer-control action.
    auto *mediaPage = new QWidget(this);
    auto *mediaLayout = new QVBoxLayout(mediaPage);
    mediaLayout->setContentsMargins(4, 10, 4, 4);
    auto *mediaLabel = new QLabel(
        QStringLiteral("选择要模拟的多媒体控制键："), mediaPage);
    mediaLabel->setStyleSheet("font-size: 12px; font-weight: bold;");
    mediaLayout->addWidget(mediaLabel);

    m_mediaCombo = new QComboBox(mediaPage);
    m_mediaCombo->addItem(QStringLiteral("打开计算器"),
                          static_cast<uint>(MEDIA_KEY_CALCULATOR));
    m_mediaCombo->addItem(QStringLiteral("打开邮箱"),
                          static_cast<uint>(MEDIA_KEY_EMAIL));
    m_mediaCombo->addItem(QStringLiteral("打开文件资源管理器"),
                          static_cast<uint>(MEDIA_KEY_EXPLORER));
    m_mediaCombo->addItem(QStringLiteral("打开我的电脑"),
                          static_cast<uint>(MEDIA_KEY_COMPUTER));
    m_mediaCombo->addItem(QStringLiteral("打开媒体播放器"),
                          static_cast<uint>(MEDIA_KEY_MEDIA));
    m_mediaCombo->addItem(QStringLiteral("浏览器主页"),
                          static_cast<uint>(MEDIA_KEY_HOME));
    m_mediaCombo->addItem(QStringLiteral("浏览器后退"),
                          static_cast<uint>(MEDIA_KEY_BACK));
    m_mediaCombo->addItem(QStringLiteral("浏览器前进"),
                          static_cast<uint>(MEDIA_KEY_FORWARD));
    m_mediaCombo->addItem(QStringLiteral("搜索"),
                          static_cast<uint>(MEDIA_KEY_SEARCH));
    m_mediaCombo->addItem(QStringLiteral("播放/暂停"),
                          static_cast<uint>(MEDIA_KEY_PLAY_PAUSE));
    m_mediaCombo->addItem(QStringLiteral("上一曲"),
                          static_cast<uint>(MEDIA_KEY_PREV_TRACK));
    m_mediaCombo->addItem(QStringLiteral("下一曲"),
                          static_cast<uint>(MEDIA_KEY_NEXT_TRACK));
    m_mediaCombo->addItem(QStringLiteral("停止播放"),
                          static_cast<uint>(MEDIA_KEY_CD_STOP));
    m_mediaCombo->addItem(QStringLiteral("音量+"),
                          static_cast<uint>(MEDIA_KEY_VOLUME_UP));
    m_mediaCombo->addItem(QStringLiteral("音量-"),
                          static_cast<uint>(MEDIA_KEY_VOLUME_DOWN));
    m_mediaCombo->addItem(QStringLiteral("静音"),
                          static_cast<uint>(MEDIA_KEY_MUTE));
    mediaLayout->addWidget(m_mediaCombo);

    auto *mediaHint = new QLabel(
        QStringLiteral("通过设备端的 HID Consumer Control 发送，"
                       "例如可让语音指令直接打开计算器或邮箱。"), mediaPage);
    mediaHint->setWordWrap(true);
    mediaHint->setStyleSheet("color: #888; font-size: 11px;");
    mediaLayout->addWidget(mediaHint);
    mediaLayout->addStretch();
    m_stack->addWidget(mediaPage);

    layout->addWidget(m_stack, 1);

    // Load the existing action.
    if (action.actionType == ACTION_MACRO) {
        m_typeCombo->setCurrentIndex(1);
        m_macroEditor->setSteps(action.macroSteps);
    } else if (action.actionType == ACTION_MEDIA) {
        m_typeCombo->setCurrentIndex(2);
        const int mediaIndex = m_mediaCombo->findData(
            static_cast<uint>(action.mediaKeyCode));
        if (mediaIndex >= 0)
            m_mediaCombo->setCurrentIndex(mediaIndex);
    } else {
        m_typeCombo->setCurrentIndex(0);
        KeyAction initial = action;
        if (initial.actionType != ACTION_COMBO) {
            initial = KeyAction();
            initial.actionType = ACTION_COMBO;
        }
        m_comboEditor->setAction(initial);
    }
    m_stack->setCurrentIndex(m_typeCombo->currentIndex());

    m_stack->setEnabled(custom);
    m_typeCombo->setEnabled(custom);

    connect(m_enableCheck, &QCheckBox::toggled, this, [this](bool checked) {
        m_stack->setEnabled(checked);
        m_typeCombo->setEnabled(checked);
    });
    connect(m_typeCombo, &QComboBox::currentIndexChanged,
            this, &VoiceActionDialog::onTypeChanged);
    connect(m_macroEditor, &RecordedMacroEditor::changed, this, [this]() {
        if (!m_macroEditor->steps().isEmpty()) {
            m_enableCheck->setChecked(true);
            m_typeCombo->setCurrentIndex(1);
        }
    });

    auto *buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    if (auto *ok = buttons->button(QDialogButtonBox::Ok))
        ok->setText(QStringLiteral("保存"));
    if (auto *cancel = buttons->button(QDialogButtonBox::Cancel))
        cancel->setText(QStringLiteral("取消"));
    connect(buttons, &QDialogButtonBox::accepted,
            this, &VoiceActionDialog::onAcceptClicked);
    connect(buttons, &QDialogButtonBox::rejected,
            this, &QDialog::reject);
    layout->addWidget(buttons);
}

void VoiceActionDialog::onTypeChanged()
{
    m_stack->setCurrentIndex(m_typeCombo->currentIndex());
}

KeyAction VoiceActionDialog::action() const
{
    if (!m_enableCheck->isChecked()) {
        KeyAction act;
        act.actionType = ACTION_DISABLED;
        return act;
    }

    if (m_typeCombo->currentData().toInt() == ACTION_MACRO) {
        KeyAction act;
        act.actionType = ACTION_MACRO;
        act.macroSteps = m_macroEditor->steps();
        return act;
    }

    if (m_typeCombo->currentData().toInt() == ACTION_MEDIA) {
        KeyAction act;
        act.actionType = ACTION_MEDIA;
        act.mediaKeyCode = m_mediaCombo->currentData().toUInt();
        return act;
    }

    return m_comboEditor->action();
}

void VoiceActionDialog::onAcceptClicked()
{
    if (m_enableCheck->isChecked()) {
        if (m_typeCombo->currentData().toInt() == ACTION_MACRO) {
            if (m_macroEditor->steps().isEmpty()) {
                QMessageBox::warning(this, windowTitle(),
                    QStringLiteral("宏流程至少需要录制一个操作。"));
                return;
            }
        } else if (m_typeCombo->currentData().toInt() == ACTION_MEDIA) {
            if (m_mediaCombo->currentData().toUInt() == 0) {
                QMessageBox::warning(this, windowTitle(),
                    QStringLiteral("请选择一个多媒体控制键。"));
                return;
            }
        } else if (m_typeCombo->currentData().toInt() == ACTION_COMBO) {
            const KeyAction act = m_comboEditor->action();
            if (act.comboKeyCount == 0 && act.modifierMask == 0) {
                QMessageBox::warning(this, windowTitle(),
                    QStringLiteral("组合键至少需要选择一个修饰键或按键。"));
                return;
            }
        }
    }
    accept();
}
