#include "loadingwindow.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QGuiApplication>
#include <QScreen>
#include <QPixmap>
#include <QTimer>

LoadingWindow::LoadingWindow(QWidget *parent)
    : QWidget(parent, Qt::SplashScreen | Qt::FramelessWindowHint)
{
    setWindowTitle(QStringLiteral("VoiceCore"));
    setFixedSize(420, 230);
    setStyleSheet(
        "LoadingWindow { background-color: #1e2a38; }"
        "QLabel#title { color: #ffffff; font-size: 22px; font-weight: bold; }"
        "QLabel#subtitle { color: #90a4ae; font-size: 11px; }"
        "QLabel#status { color: #cfd8dc; font-size: 12px; }"
        "QLabel#busy { color: #42a5f5; font-size: 15px; font-weight: bold; }"
        "QProgressBar { border: none; border-radius: 4px; "
        "background: #37474f; height: 8px; text-align: center; }"
        "QProgressBar::chunk { border-radius: 4px; background: #42a5f5; }");

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(26, 24, 26, 22);
    layout->setSpacing(8);

    auto *header = new QHBoxLayout();
    header->setSpacing(14);

    auto *icon = new QLabel(this);
    QPixmap pixmap(QStringLiteral(":/res/icon.png"));
    if (!pixmap.isNull()) {
        icon->setPixmap(pixmap.scaled(64, 64, Qt::KeepAspectRatio,
                                      Qt::SmoothTransformation));
    }
    icon->setFixedSize(64, 64);
    header->addWidget(icon);

    auto *titleColumn = new QVBoxLayout();
    titleColumn->setSpacing(2);
    auto *title = new QLabel(QStringLiteral("VoiceCore"), this);
    title->setObjectName(QStringLiteral("title"));
    auto *subtitle = new QLabel(QStringLiteral("设备配置工具"), this);
    subtitle->setObjectName(QStringLiteral("subtitle"));
    titleColumn->addWidget(title);
    titleColumn->addWidget(subtitle);
    titleColumn->addStretch();
    header->addLayout(titleColumn, 1);

    layout->addLayout(header);
    layout->addStretch();

    auto *statusRow = new QHBoxLayout();
    statusRow->setSpacing(8);

    m_busy = new QLabel(QStringLiteral("|"), this);
    m_busy->setObjectName(QStringLiteral("busy"));
    m_busy->setFixedWidth(16);
    statusRow->addWidget(m_busy);

    m_status = new QLabel(QStringLiteral("正在启动…"), this);
    m_status->setObjectName(QStringLiteral("status"));
    statusRow->addWidget(m_status, 1);
    layout->addLayout(statusRow);

    m_busyTimer = new QTimer(this);
    m_busyTimer->setInterval(250);
    connect(m_busyTimer, &QTimer::timeout,
            this, &LoadingWindow::updateBusyIndicator);
    m_busyTimer->start();

    m_progress = new QProgressBar(this);
    m_progress->setRange(0, 100);
    m_progress->setValue(3);
    m_progress->setTextVisible(false);
    m_progress->setFixedHeight(8);
    layout->addWidget(m_progress);

    // Center on the primary screen.
    if (QScreen *screen = QGuiApplication::primaryScreen()) {
        const QRect available = screen->availableGeometry();
        move(available.center() - rect().center());
    }
}

void LoadingWindow::updateBusyIndicator()
{
    static const QChar frames[] = {QChar('|'), QChar('/'), QChar('-'), QChar('\\')};
    m_busy->setText(QString(frames[m_busyPhase++ % 4]));
}

void LoadingWindow::setProgress(const QString &message, int value)
{
    m_status->setText(message);
    m_progress->setValue(qBound(0, value, 100));
}
