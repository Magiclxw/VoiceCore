#ifndef SCREENPICKER_H
#define SCREENPICKER_H

#include <QWidget>
#include <QLabel>
#include <QPoint>
#include <QPixmap>

// ============================================================
// ScreenPicker – Full-screen screenshot overlay
//
// Takes a screenshot, shows it full-screen with a slight dim,
// and waits for the user to click once to pick coordinates.
// ESC cancels.
// ============================================================
class ScreenPicker : public QWidget
{
    Q_OBJECT

public:
    explicit ScreenPicker(QWidget *parent = nullptr);

    // Run the picker modally and return the picked screen coordinates.
    // Returns {0,0} if cancelled (Escape pressed).
    static QPoint pickCoordinate(QWidget *parent = nullptr);

signals:
    void coordinatePicked(int screenX, int screenY);
    void cancelled();

protected:
    void showEvent(QShowEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    QLabel *m_hintLabel;
    QPixmap m_screenshot;
};

#endif // SCREENPICKER_H
