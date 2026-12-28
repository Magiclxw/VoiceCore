#ifndef LOADINGWINDOW_H
#define LOADINGWINDOW_H

#include <QWidget>

class QLabel;
class QProgressBar;
class QTimer;

// ============================================================
// LoadingWindow – startup splash shown while device info is read
// ============================================================
class LoadingWindow : public QWidget
{
    Q_OBJECT
public:
    explicit LoadingWindow(QWidget *parent = nullptr);

public slots:
    void setProgress(const QString &message, int value);

private slots:
    void updateBusyIndicator();

private:
    QLabel *m_status = nullptr;
    QLabel *m_busy = nullptr;
    QProgressBar *m_progress = nullptr;
    QTimer *m_busyTimer = nullptr;
    int m_busyPhase = 0;
};

#endif // LOADINGWINDOW_H
