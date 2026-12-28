#ifndef MACRORECORDER_H
#define MACRORECORDER_H

#include <QObject>
#include <QList>
#include <QSet>
#include <QElapsedTimer>
#include <cstdint>

#include "src/core/keyaction.h"

// ============================================================
// MacroRecorder – global keyboard recorder (Windows)
// Records key down/up, modifier down/up and inter-event delays.
// ============================================================
class MacroRecorder : public QObject
{
    Q_OBJECT
public:
    static MacroRecorder *instance();

    bool start();
    QList<MacroStep> stop();
    bool isRecording() const { return m_recording; }
    int stepCount() const { return m_steps.size(); }
    qint64 elapsedMs() const;
    const QList<MacroStep> &steps() const { return m_steps; }

    // Internal: called from the low-level keyboard hook.
    void recordKeyEvent(unsigned int vk, unsigned int scanCode,
                        bool isUp, bool isExtended, bool isInjected);

    static MacroRecorder *s_instance;

signals:
    void stepAdded(int count);
    void limitReached();

private:
    explicit MacroRecorder(QObject *parent = nullptr);
    ~MacroRecorder() override;

    void appendStep(const MacroStep &step);
    void appendDelay(qint64 delayMs);
    void uninstallHook();

    bool m_recording = false;
    void *m_hook = nullptr;
    QList<MacroStep> m_steps;
    QSet<unsigned int> m_downKeys;
    QElapsedTimer m_clock;
    qint64 m_lastEventMs = 0;
    bool m_hasEvent = false;
};

#endif // MACRORECORDER_H
