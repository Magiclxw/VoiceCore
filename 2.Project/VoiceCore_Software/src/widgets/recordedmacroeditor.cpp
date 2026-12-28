#include "recordedmacroeditor.h"
#include "macroeditor.h"
#include "src/core/macrorecorder.h"
#include "src/protocol/hidprotocol.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QTimer>
#include <QGuiApplication>
#include <QScreen>
#include <QMessageBox>
#include <QDialog>
#include <QColor>
#include <QTabWidget>
#include <QScrollArea>
#include <QFrame>
#include <QSignalBlocker>

RecordedMacroEditor::RecordedMacroEditor(QWidget *parent)
    : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(4, 4, 4, 4);
    layout->setSpacing(6);

    m_tabs = new QTabWidget(this);

    // --- Automatic recording tab ---
    auto *recordPage = new QWidget(m_tabs);
    auto *recordLayout = new QVBoxLayout(recordPage);
    recordLayout->setContentsMargins(2, 4, 2, 2);
    recordLayout->setSpacing(6);

    auto *hint = new QLabel(
        QStringLiteral("点击“开始录制”，然后切换到目标窗口执行按键操作。"
                       "支持多键同时按下、修饰键和真实按键间隔。"), recordPage);
    hint->setWordWrap(true);
    hint->setStyleSheet("color: #888; font-size: 11px;");
    recordLayout->addWidget(hint);

    m_list = new QListWidget(recordPage);
    m_list->setMinimumHeight(220);
    m_list->setStyleSheet(
        "QListWidget { border: 1px solid #ddd; background: #fff; "
        "font-size: 12px; }"
        "QListWidget::item { padding: 3px 6px; }");
    recordLayout->addWidget(m_list, 1);

    auto *bottom = new QHBoxLayout();
    m_status = new QLabel(QStringLiteral("尚未录制"), recordPage);
    m_status->setStyleSheet("color: #888; font-size: 11px;");
    bottom->addWidget(m_status);
    bottom->addStretch();

    m_recordBtn = new QPushButton(QStringLiteral("开始录制"), recordPage);
    m_recordBtn->setStyleSheet(
        "QPushButton { padding: 6px 16px; font-weight: bold; "
        "background: #1976d2; color: white; border: none; border-radius: 3px; }"
        "QPushButton:hover { background: #1565c0; }");
    bottom->addWidget(m_recordBtn);
    recordLayout->addLayout(bottom);
    m_tabs->addTab(recordPage, QStringLiteral("自动录制"));

    // --- Manual configuration tab ---
    auto *manualPage = new QWidget(m_tabs);
    auto *manualLayout = new QVBoxLayout(manualPage);
    manualLayout->setContentsMargins(2, 4, 2, 2);
    manualLayout->setSpacing(4);

    auto *manualHint = new QLabel(
        QStringLiteral("可手动添加、删除、修改和排序步骤，并与录制结果配合使用。"),
        manualPage);
    manualHint->setWordWrap(true);
    manualHint->setStyleSheet("color: #888; font-size: 11px;");
    manualLayout->addWidget(manualHint);

    m_manualEditor = new MacroEditor(manualPage);
    m_manualEditor->setMaxSteps(MAX_VOICE_MACRO_STEPS);
    auto *scroll = new QScrollArea(manualPage);
    scroll->setWidgetResizable(true);
    scroll->setWidget(m_manualEditor);
    scroll->setFrameShape(QFrame::NoFrame);
    manualLayout->addWidget(scroll, 1);
    m_tabs->addTab(manualPage, QStringLiteral("手动配置"));

    layout->addWidget(m_tabs, 1);

    m_overlayTimer = new QTimer(this);
    m_overlayTimer->setInterval(200);
    connect(m_overlayTimer, &QTimer::timeout,
            this, &RecordedMacroEditor::updateOverlay);
    connect(m_recordBtn, &QPushButton::clicked,
            this, &RecordedMacroEditor::onRecordClicked);
    connect(m_manualEditor, &MacroEditor::changed,
            this, &RecordedMacroEditor::onManualChanged);
    connect(MacroRecorder::instance(), &MacroRecorder::limitReached,
            this, &RecordedMacroEditor::updateOverlay, Qt::QueuedConnection);

    updateList();
}

RecordedMacroEditor::~RecordedMacroEditor()
{
    if (m_recording) {
        MacroRecorder::instance()->stop();
        m_recording = false;
    }
    destroyOverlay();
}

void RecordedMacroEditor::setSteps(const QList<MacroStep> &steps)
{
    m_steps = steps;
    updateList();
}

void RecordedMacroEditor::onRecordClicked()
{
    if (m_recording)
        return;
    startRecording();
}

void RecordedMacroEditor::startRecording()
{
    QWidget *top = window();
    if (top) {
        m_oldModality = top->windowModality();
        auto *dialog = qobject_cast<QDialog *>(top);
        m_oldModal = dialog ? dialog->isModal() : false;
        // Allow the floating recorder window to receive mouse input while
        // the editor dialog is hidden.
        if (dialog)
            dialog->setModal(false);
        top->setWindowModality(Qt::NonModal);
        top->hide();
    }

    m_overlay = new QWidget(nullptr,
        Qt::Tool | Qt::FramelessWindowHint |
        Qt::WindowStaysOnTopHint | Qt::WindowDoesNotAcceptFocus);
    m_overlay->setObjectName(QStringLiteral("recordOverlay"));
    m_overlay->setStyleSheet(
        "#recordOverlay { background: #1e1e1e; border: 1px solid #555; "
        "border-radius: 8px; }"
        "#recordOverlay QLabel { color: white; background: transparent; "
        "border: none; }"
        "#recordOverlay QPushButton { background: #d32f2f; color: white; "
        "border: none; border-radius: 4px; padding: 5px 14px; "
        "font-weight: bold; }"
        "#recordOverlay QPushButton:hover { background: #b71c1c; }");

    auto *overlayLayout = new QVBoxLayout(m_overlay);
    overlayLayout->setContentsMargins(12, 10, 12, 10);
    overlayLayout->setSpacing(6);

    auto *title = new QLabel(QStringLiteral("● 正在录制…"), m_overlay);
    title->setStyleSheet(
        "color: #ff5252; font-weight: bold; font-size: 13px;");
    overlayLayout->addWidget(title);

    m_overlayTime = new QLabel(QStringLiteral("0.0 秒"), m_overlay);
    m_overlayTime->setStyleSheet("font-size: 12px;");
    overlayLayout->addWidget(m_overlayTime);

    m_overlayCount = new QLabel(QStringLiteral("0 步"), m_overlay);
    m_overlayCount->setStyleSheet("font-size: 12px; color: #bbb;");
    overlayLayout->addWidget(m_overlayCount);

    auto *hint = new QLabel(
        QStringLiteral("请切换到目标窗口操作，完成后点击“停止录制”。"), m_overlay);
    hint->setWordWrap(true);
    hint->setStyleSheet("font-size: 10px; color: #aaa;");
    overlayLayout->addWidget(hint);

    auto *stopBtn = new QPushButton(QStringLiteral("停止录制"), m_overlay);
    connect(stopBtn, &QPushButton::clicked,
            this, &RecordedMacroEditor::onStopClicked);
    overlayLayout->addWidget(stopBtn);

    m_overlay->setFixedWidth(300);
    m_overlay->adjustSize();

    if (QScreen *screen = QGuiApplication::primaryScreen()) {
        const QRect geo = screen->availableGeometry();
        m_overlay->move(geo.right() - m_overlay->width() - 20, geo.top() + 20);
    }
    m_overlay->show();
    m_overlay->raise();

    if (!MacroRecorder::instance()->start()) {
        destroyOverlay();
        restoreDialog();
        QMessageBox::warning(this, QStringLiteral("录制宏"),
            QStringLiteral("无法安装键盘钩子，请检查系统权限后重试。"));
        return;
    }

    m_recording = true;
    m_overlayTimer->start();
    updateOverlay();
}

void RecordedMacroEditor::onStopClicked()
{
    stopRecording();
}

void RecordedMacroEditor::stopRecording()
{
    if (!m_recording)
        return;

    m_steps = MacroRecorder::instance()->stop();
    m_recording = false;
    m_overlayTimer->stop();
    destroyOverlay();
    restoreDialog();

    updateList();
    emit changed();
}

void RecordedMacroEditor::updateOverlay()
{
    if (!m_overlay)
        return;

    const qint64 ms = MacroRecorder::instance()->elapsedMs();
    if (m_overlayTime) {
        m_overlayTime->setText(
            QStringLiteral("%1.%2 秒")
                .arg(ms / 1000)
                .arg((ms % 1000) / 100, 1, 10, QChar('0')));
    }
    if (m_overlayCount) {
        const int count = MacroRecorder::instance()->stepCount();
        if (count >= MAX_VOICE_MACRO_STEPS) {
            m_overlayCount->setText(
                QStringLiteral("%1 步（已达上限，请停止录制）")
                    .arg(count));
        } else {
            m_overlayCount->setText(
                QStringLiteral("%1 步").arg(count));
        }
    }
}

void RecordedMacroEditor::restoreDialog()
{
    QWidget *top = window();
    if (!top)
        return;

    if (auto *dialog = qobject_cast<QDialog *>(top))
        dialog->setModal(m_oldModal);
    top->setWindowModality(m_oldModality);
    top->show();
    top->raise();
    top->activateWindow();
}

void RecordedMacroEditor::destroyOverlay()
{
    if (!m_overlay)
        return;
    m_overlay->hide();
    m_overlay->deleteLater();
    m_overlay = nullptr;
    m_overlayTime = nullptr;
    m_overlayCount = nullptr;
}

void RecordedMacroEditor::onManualChanged()
{
    if (!m_manualEditor)
        return;
    m_steps = m_manualEditor->steps();
    updateList(false);
    emit changed();
}

void RecordedMacroEditor::updateList(bool syncManual)
{
    if (!m_list)
        return;
    m_list->clear();

    for (int i = 0; i < m_steps.size(); ++i) {
        auto *item = new QListWidgetItem(
            QStringLiteral("%1. %2").arg(i + 1).arg(stepText(m_steps[i])));
        if (m_steps[i].type == MACRO_DELAY)
            item->setForeground(QColor("#888"));
        m_list->addItem(item);
    }

    if (m_status) {
        if (m_steps.isEmpty())
            m_status->setText(QStringLiteral("尚未配置"));
        else
            m_status->setText(QStringLiteral("已配置 %1 步").arg(m_steps.size()));
    }
    if (m_recordBtn) {
        m_recordBtn->setText(m_steps.isEmpty()
            ? QStringLiteral("开始录制")
            : QStringLiteral("重新录制"));
    }

    if (syncManual && m_manualEditor) {
        const QSignalBlocker blocker(m_manualEditor);
        m_manualEditor->setSteps(m_steps);
    }
}

QString RecordedMacroEditor::stepText(const MacroStep &step) const
{
    switch (step.type) {
    case MACRO_KEY_DOWN:
        return QStringLiteral("按下 %1").arg(describeKey(step.keycode));
    case MACRO_KEY_UP:
        return QStringLiteral("松开 %1").arg(describeKey(step.keycode));
    case MACRO_DELAY:
        return QStringLiteral("延时 %1 ms").arg(step.keycode * 10);
    case MACRO_MOD_DOWN:
        return QStringLiteral("修饰键按下 %1").arg(describeModifierMask(step.keycode));
    case MACRO_MOD_UP:
        return QStringLiteral("修饰键松开 %1").arg(describeModifierMask(step.keycode));
    }
    return QStringLiteral("未知步骤");
}

