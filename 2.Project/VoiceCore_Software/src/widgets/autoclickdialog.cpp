#include "autoclickdialog.h"
#include "keyconfigwidget.h"

#include <QVBoxLayout>
#include <QLabel>
#include <QDialogButtonBox>
#include <QPushButton>

AutoClickDialog::AutoClickDialog(const KeyAction &action, QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("自动点击模式配置"));
    setMinimumSize(520, 560);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 8, 10, 8);
    layout->setSpacing(6);

    auto *hint = new QLabel(
        QStringLiteral("该配置仅对“自动点击模式”语音指令生效，不会影响其他语音指令。"),
        this);
    hint->setWordWrap(true);
    hint->setStyleSheet("color: #888; font-size: 11px;");
    layout->addWidget(hint);

    KeyAction initial = action;
    if (initial.actionType != ACTION_AUTO_CLICK) {
        initial = KeyAction();
        initial.actionType = ACTION_AUTO_CLICK;
    }

    m_editor = new KeyConfigWidget(26, this, false);
    m_editor->setButtonLabel(QStringLiteral("自动点击模式"));
    m_editor->setSaveVisible(false);
    m_editor->setHeaderVisible(false);
    m_editor->setAction(initial);
    layout->addWidget(m_editor, 1);

    auto *buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    if (auto *ok = buttons->button(QDialogButtonBox::Ok))
        ok->setText(QStringLiteral("保存"));
    if (auto *cancel = buttons->button(QDialogButtonBox::Cancel))
        cancel->setText(QStringLiteral("取消"));
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
}

KeyAction AutoClickDialog::action() const
{
    KeyAction act = m_editor->action();
    act.actionType = ACTION_AUTO_CLICK;
    return act;
}
