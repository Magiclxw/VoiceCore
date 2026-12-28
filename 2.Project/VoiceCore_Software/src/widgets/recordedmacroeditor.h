#ifndef RECORDEDMACROEDITOR_H
#define RECORDEDMACROEDITOR_H

#include <QWidget>
#include <QList>

#include "src/core/keyaction.h"

class QLabel;
class QListWidget;
class QPushButton;
class QTimer;
class QTabWidget;
class MacroEditor;

// ============================================================
// RecordedMacroEditor – record real key operations into a macro
// ============================================================
class RecordedMacroEditor : public QWidget
{
    Q_OBJECT
public:
    explicit RecordedMacroEditor(QWidget *parent = nullptr);
    ~RecordedMacroEditor() override;

    void setSteps(const QList<MacroStep> &steps);
    QList<MacroStep> steps() const { return m_steps; }

signals:
    void changed();

private slots:
    void onRecordClicked();
    void onStopClicked();
    void updateOverlay();
    void onManualChanged();

private:
    void startRecording();
    void stopRecording();
    void destroyOverlay();
    void restoreDialog();
    void updateList(bool syncManual = true);
    QString stepText(const MacroStep &step) const;

    QList<MacroStep> m_steps;
    QTabWidget *m_tabs = nullptr;
    QListWidget *m_list = nullptr;
    MacroEditor *m_manualEditor = nullptr;
    QPushButton *m_recordBtn = nullptr;
    QLabel *m_status = nullptr;

    QWidget *m_overlay = nullptr;
    QLabel *m_overlayTime = nullptr;
    QLabel *m_overlayCount = nullptr;
    QTimer *m_overlayTimer = nullptr;
    bool m_recording = false;
    Qt::WindowModality m_oldModality = Qt::NonModal;
    bool m_oldModal = false;
};

#endif // RECORDEDMACROEDITOR_H
