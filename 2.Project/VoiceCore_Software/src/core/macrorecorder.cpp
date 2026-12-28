#include "macrorecorder.h"
#include "src/protocol/hidprotocol.h"

#include <QDebug>

#ifdef Q_OS_WIN
#  define WIN32_LEAN_AND_MEAN
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  include <windows.h>
#endif

MacroRecorder *MacroRecorder::s_instance = nullptr;

MacroRecorder *MacroRecorder::instance()
{
    static MacroRecorder recorder;
    return &recorder;
}

MacroRecorder::MacroRecorder(QObject *parent)
    : QObject(parent)
{
}

MacroRecorder::~MacroRecorder()
{
    stop();
}

qint64 MacroRecorder::elapsedMs() const
{
    return m_recording ? m_clock.elapsed() : 0;
}

#ifdef Q_OS_WIN
static LRESULT CALLBACK macroKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam)
{
    if (nCode == HC_ACTION && MacroRecorder::s_instance) {
        const auto *kb = reinterpret_cast<const KBDLLHOOKSTRUCT *>(lParam);
        const bool isUp = (wParam == WM_KEYUP || wParam == WM_SYSKEYUP);
        MacroRecorder::s_instance->recordKeyEvent(
            kb->vkCode, kb->scanCode, isUp,
            (kb->flags & LLKHF_EXTENDED) != 0,
            (kb->flags & LLKHF_INJECTED) != 0);
    }
    return CallNextHookEx(nullptr, nCode, wParam, lParam);
}
#endif

bool MacroRecorder::start()
{
#ifdef Q_OS_WIN
    if (m_recording)
        return true;

    m_steps.clear();
    m_downKeys.clear();
    m_lastEventMs = 0;
    m_hasEvent = false;
    m_clock.start();
    m_recording = true;
    s_instance = this;

    m_hook = SetWindowsHookExW(WH_KEYBOARD_LL, macroKeyboardProc,
                               GetModuleHandleW(nullptr), 0);
    if (!m_hook) {
        m_recording = false;
        s_instance = nullptr;
        qWarning() << "MacroRecorder: SetWindowsHookEx failed:" << GetLastError();
        return false;
    }
    return true;
#else
    return false;
#endif
}

void MacroRecorder::uninstallHook()
{
#ifdef Q_OS_WIN
    if (m_hook) {
        UnhookWindowsHookEx(static_cast<HHOOK>(m_hook));
        m_hook = nullptr;
    }
#endif
}

QList<MacroStep> MacroRecorder::stop()
{
    m_recording = false;
    uninstallHook();
    if (s_instance == this)
        s_instance = nullptr;
    return m_steps;
}

static uint8_t modifierMaskFromKey(unsigned int vk, unsigned int scanCode,
                                   bool extended)
{
#ifdef Q_OS_WIN
    switch (vk) {
    case VK_LSHIFT:   return HID_MOD_LSHIFT;
    case VK_RSHIFT:   return HID_MOD_RSHIFT;
    case VK_LCONTROL: return HID_MOD_LCTRL;
    case VK_RCONTROL: return HID_MOD_RCTRL;
    case VK_LMENU:    return HID_MOD_LALT;
    case VK_RMENU:    return HID_MOD_RALT;
    case VK_LWIN:     return HID_MOD_LGUI;
    case VK_RWIN:     return HID_MOD_RGUI;
    default:
        break;
    }

    switch (vk) {
    case VK_SHIFT:
        return (scanCode == 0x36) ? HID_MOD_RSHIFT : HID_MOD_LSHIFT;
    case VK_CONTROL:
        return extended ? HID_MOD_RCTRL : HID_MOD_LCTRL;
    case VK_MENU:
        return extended ? HID_MOD_RALT : HID_MOD_LALT;
    default:
        break;
    }
#else
    (void)vk;
    (void)scanCode;
    (void)extended;
#endif
    return 0;
}

static uint8_t keycodeFromScan(unsigned int vk, unsigned int scanCode,
                               bool extended)
{
#ifdef Q_OS_WIN
    switch (vk) {
    case VK_VOLUME_MUTE:       return HID_KEY_MEDIA_MUTE;
    case VK_VOLUME_DOWN:       return HID_KEY_MEDIA_VOL_DOWN;
    case VK_VOLUME_UP:         return HID_KEY_MEDIA_VOL_UP;
    case VK_MEDIA_NEXT_TRACK:  return HID_KEY_MEDIA_NEXT;
    case VK_MEDIA_PREV_TRACK:  return HID_KEY_MEDIA_PREV;
    case VK_MEDIA_STOP:        return HID_KEY_MEDIA_STOP;
    case VK_MEDIA_PLAY_PAUSE:  return HID_KEY_MEDIA_PLAYPAUSE;
    case VK_BROWSER_BACK:      return HID_KEY_MEDIA_BACK;
    case VK_BROWSER_FORWARD:   return HID_KEY_MEDIA_FORWARD;
    default:
        break;
    }
#endif

    const unsigned int scan = scanCode & 0xFF;

    if (extended) {
        switch (scan) {
        case 0x1C: return HID_KEY_KP_ENTER;
        case 0x35: return HID_KEY_KP_SLASH;
        case 0x37: return HID_KEY_SYSRQ;
        case 0x47: return HID_KEY_HOME;
        case 0x48: return HID_KEY_UP;
        case 0x49: return HID_KEY_PAGEUP;
        case 0x4B: return HID_KEY_LEFT;
        case 0x4D: return HID_KEY_RIGHT;
        case 0x4F: return HID_KEY_END;
        case 0x50: return HID_KEY_DOWN;
        case 0x51: return HID_KEY_PAGEDOWN;
        case 0x52: return HID_KEY_INSERT;
        case 0x53: return HID_KEY_DELETE;
        case 0x5D: return HID_KEY_APPLICATION;
        default: break;
        }
        return HID_KEY_NONE;
    }

    switch (scan) {
    case 0x01: return HID_KEY_ESCAPE;
    case 0x02: return HID_KEY_1;
    case 0x03: return HID_KEY_2;
    case 0x04: return HID_KEY_3;
    case 0x05: return HID_KEY_4;
    case 0x06: return HID_KEY_5;
    case 0x07: return HID_KEY_6;
    case 0x08: return HID_KEY_7;
    case 0x09: return HID_KEY_8;
    case 0x0A: return HID_KEY_9;
    case 0x0B: return HID_KEY_0;
    case 0x0C: return HID_KEY_MINUS;
    case 0x0D: return HID_KEY_EQUAL;
    case 0x0E: return HID_KEY_BACKSPACE;
    case 0x0F: return HID_KEY_TAB;
    case 0x10: return HID_KEY_Q;
    case 0x11: return HID_KEY_W;
    case 0x12: return HID_KEY_E;
    case 0x13: return HID_KEY_R;
    case 0x14: return HID_KEY_T;
    case 0x15: return HID_KEY_Y;
    case 0x16: return HID_KEY_U;
    case 0x17: return HID_KEY_I;
    case 0x18: return HID_KEY_O;
    case 0x19: return HID_KEY_P;
    case 0x1A: return HID_KEY_LEFTBRACE;
    case 0x1B: return HID_KEY_RIGHTBRACE;
    case 0x1C: return HID_KEY_ENTER;
    case 0x1E: return HID_KEY_A;
    case 0x1F: return HID_KEY_S;
    case 0x20: return HID_KEY_D;
    case 0x21: return HID_KEY_F;
    case 0x22: return HID_KEY_G;
    case 0x23: return HID_KEY_H;
    case 0x24: return HID_KEY_J;
    case 0x25: return HID_KEY_K;
    case 0x26: return HID_KEY_L;
    case 0x27: return HID_KEY_SEMICOLON;
    case 0x28: return HID_KEY_APOSTROPHE;
    case 0x29: return HID_KEY_GRAVE;
    case 0x2B: return HID_KEY_BACKSLASH;
    case 0x2C: return HID_KEY_Z;
    case 0x2D: return HID_KEY_X;
    case 0x2E: return HID_KEY_C;
    case 0x2F: return HID_KEY_V;
    case 0x30: return HID_KEY_B;
    case 0x31: return HID_KEY_N;
    case 0x32: return HID_KEY_M;
    case 0x33: return HID_KEY_COMMA;
    case 0x34: return HID_KEY_DOT;
    case 0x35: return HID_KEY_SLASH;
    case 0x37: return HID_KEY_KP_ASTERISK;
    case 0x39: return HID_KEY_SPACE;
    case 0x3A: return HID_KEY_CAPSLOCK;
    case 0x3B: return HID_KEY_F1;
    case 0x3C: return HID_KEY_F2;
    case 0x3D: return HID_KEY_F3;
    case 0x3E: return HID_KEY_F4;
    case 0x3F: return HID_KEY_F5;
    case 0x40: return HID_KEY_F6;
    case 0x41: return HID_KEY_F7;
    case 0x42: return HID_KEY_F8;
    case 0x43: return HID_KEY_F9;
    case 0x44: return HID_KEY_F10;
    case 0x45: return HID_KEY_KP_NUMLOCK;
    case 0x46: return HID_KEY_SCROLLLOCK;
    case 0x47: return HID_KEY_KP_7;
    case 0x48: return HID_KEY_KP_8;
    case 0x49: return HID_KEY_KP_9;
    case 0x4A: return HID_KEY_KP_MINUS;
    case 0x4B: return HID_KEY_KP_4;
    case 0x4C: return HID_KEY_KP_5;
    case 0x4D: return HID_KEY_KP_6;
    case 0x4E: return HID_KEY_KP_PLUS;
    case 0x4F: return HID_KEY_KP_1;
    case 0x50: return HID_KEY_KP_2;
    case 0x51: return HID_KEY_KP_3;
    case 0x52: return HID_KEY_KP_0;
    case 0x53: return HID_KEY_KP_DOT;
    case 0x57: return HID_KEY_F11;
    case 0x58: return HID_KEY_F12;
    default:   return HID_KEY_NONE;
    }
}

void MacroRecorder::appendStep(const MacroStep &step)
{
    if (!m_recording)
        return;
    if (m_steps.size() >= MAX_VOICE_MACRO_STEPS) {
        emit limitReached();
        return;
    }
    m_steps.append(step);
    emit stepAdded(m_steps.size());
    if (m_steps.size() >= MAX_VOICE_MACRO_STEPS)
        emit limitReached();
}

void MacroRecorder::appendDelay(qint64 delayMs)
{
    if (delayMs < 10)
        return;

    int units = static_cast<int>(delayMs / 10);
    units = qBound(0, units, 255);
    if (units <= 0)
        return;

    if (!m_steps.isEmpty() && m_steps.last().type == MACRO_DELAY) {
        const int total = m_steps.last().keycode + units;
        m_steps.last().keycode = static_cast<uint8_t>(qMin(255, total));
        return;
    }

    MacroStep delay;
    delay.type = MACRO_DELAY;
    delay.keycode = static_cast<uint8_t>(units);
    appendStep(delay);
}

void MacroRecorder::recordKeyEvent(unsigned int vk, unsigned int scanCode,
                                   bool isUp, bool isExtended, bool isInjected)
{
    if (!m_recording || isInjected)
        return;

    const uint8_t modifier = modifierMaskFromKey(vk, scanCode, isExtended);
    const uint8_t keycode = modifier ? static_cast<uint8_t>(HID_KEY_NONE)
                                     : keycodeFromScan(vk, scanCode, isExtended);
    if (modifier == 0 && keycode == HID_KEY_NONE)
        return;

    if (isUp) {
        if (!m_downKeys.contains(vk))
            return;
        m_downKeys.remove(vk);
    } else {
        if (m_downKeys.contains(vk))
            return;  // ignore auto-repeat
        m_downKeys.insert(vk);
    }

    const qint64 now = m_clock.elapsed();
    if (!m_hasEvent) {
        m_lastEventMs = now;
        m_hasEvent = true;
    } else {
        const qint64 delta = now - m_lastEventMs;
        if (delta >= 10)
            appendDelay(delta);
        m_lastEventMs = now;
    }

    MacroStep step;
    if (modifier != 0) {
        step.type = isUp ? MACRO_MOD_UP : MACRO_MOD_DOWN;
        step.keycode = modifier;
    } else {
        step.type = isUp ? MACRO_KEY_UP : MACRO_KEY_DOWN;
        step.keycode = keycode;
    }
    appendStep(step);
}

