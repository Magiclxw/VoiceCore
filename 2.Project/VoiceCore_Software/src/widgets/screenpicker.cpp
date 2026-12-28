#include "screenpicker.h"

#include <QPainter>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QScreen>
#include <QGuiApplication>
#include <QFont>
#include <QEventLoop>
#include <QPixmap>

ScreenPicker::ScreenPicker(QWidget *parent)
    : QWidget(parent)
{
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint
                   | Qt::Tool | Qt::X11BypassWindowManagerHint);
    setAttribute(Qt::WA_ShowWithoutActivating, false);
    setCursor(Qt::CrossCursor);
    setFocusPolicy(Qt::StrongFocus);
    setWindowModality(Qt::ApplicationModal);

    // Cover the entire virtual desktop
    QRect screenRect;
    const auto screens = QGuiApplication::screens();
    for (const auto *screen : screens)
        screenRect = screenRect.united(screen->geometry());
    setGeometry(screenRect);

    // Take full screenshot as the background
    m_screenshot = QGuiApplication::primaryScreen()->grabWindow(0, screenRect.x(), screenRect.y(),
                                                                 screenRect.width(), screenRect.height());

    // Hint label
    m_hintLabel = new QLabel(this);
    m_hintLabel->setStyleSheet(
        "QLabel {"
        "  background: rgba(0, 0, 0, 180);"
        "  color: #fff;"
        "  font: bold 16px;"
        "  padding: 8px 16px;"
        "  border-radius: 6px;"
        "}");
    m_hintLabel->setAlignment(Qt::AlignCenter);
    m_hintLabel->setText(QStringLiteral("请点击目标位置 (ESC取消)"));
    m_hintLabel->adjustSize();
    m_hintLabel->move((width() - m_hintLabel->width()) / 2, 20);
    m_hintLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
}

void ScreenPicker::showEvent(QShowEvent * /*event*/)
{
    m_hintLabel->move((width() - m_hintLabel->width()) / 2, 20);
}

void ScreenPicker::paintEvent(QPaintEvent * /*event*/)
{
    QPainter painter(this);
    // Screenshot background with slight dim
    painter.drawPixmap(0, 0, m_screenshot);
    painter.fillRect(rect(), QColor(0, 0, 0, 40));
}

void ScreenPicker::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        QPoint pos = event->pos();
        emit coordinatePicked(pos.x(), pos.y());
        close();
    }
}

void ScreenPicker::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape) {
        emit cancelled();
        close();
    }
}

QPoint ScreenPicker::pickCoordinate(QWidget *parent)
{
    Q_UNUSED(parent);

    /* Use an independent top-level picker. The caller hides its dialog before
     * picking; if the picker were parented to that hidden dialog, Windows can
     * keep the picker hidden and the nested event loop would block the app. */
    ScreenPicker *picker = new ScreenPicker(nullptr);
    QPoint result(0, 0);
    bool picked = false;

    QObject::connect(picker, &ScreenPicker::coordinatePicked,
                     [&](int x, int y) {
                         result = QPoint(x, y);
                         picked = true;
                     });

    QEventLoop loop;
    QObject::connect(picker, &ScreenPicker::coordinatePicked, &loop, &QEventLoop::quit);
    QObject::connect(picker, &ScreenPicker::cancelled, &loop, &QEventLoop::quit);
    QObject::connect(picker, &ScreenPicker::destroyed, &loop, &QEventLoop::quit);

    picker->show();
    picker->raise();
    picker->activateWindow();
    loop.exec();

    picker->deleteLater();

    if (!picked)
        return QPoint(0, 0);
    return result;
}
