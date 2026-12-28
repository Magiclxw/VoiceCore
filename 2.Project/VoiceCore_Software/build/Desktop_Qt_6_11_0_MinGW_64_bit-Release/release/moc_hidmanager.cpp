/****************************************************************************
** Meta object code from reading C++ file 'hidmanager.h'
**
** Created by: The Qt Meta Object Compiler version 69 (Qt 6.11.0)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../../src/core/hidmanager.h"
#include <QtCore/qmetatype.h>

#include <QtCore/qtmochelpers.h>

#include <memory>


#include <QtCore/qxptype_traits.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'hidmanager.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 69
#error "This file was generated using the moc from 6.11.0. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

#ifndef Q_CONSTINIT
#define Q_CONSTINIT
#endif

QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
QT_WARNING_DISABLE_GCC("-Wuseless-cast")
namespace {
struct qt_meta_tag_ZN10HidManagerE_t {};
} // unnamed namespace

template <> constexpr inline auto HidManager::qt_create_metaobjectdata<qt_meta_tag_ZN10HidManagerE_t>()
{
    namespace QMC = QtMocConstants;
    QtMocHelpers::StringRefStorage qt_stringData {
        "HidManager",
        "deviceConnected",
        "",
        "info",
        "deviceDisconnected",
        "frameReceived",
        "ParsedFrame",
        "frame",
        "configActionReceived",
        "KeyAction",
        "action",
        "statusDataReceived",
        "DeviceStatus",
        "status",
        "sleepTimeoutReceived",
        "uint32_t",
        "timeoutMs",
        "displayModeReceived",
        "uint8_t",
        "mode",
        "errorOccurred",
        "message",
        "sendProgress",
        "current",
        "total",
        "reconnectStarted",
        "reconnectProgress",
        "attempt",
        "maxAttempts",
        "reconnectFailed",
        "msg",
        "singleConfigReceived",
        "buttonId",
        "allConfigsReceived",
        "onTryReconnect",
        "onSingleConfigTimeout",
        "State",
        "Disconnected",
        "Connected"
    };

    QtMocHelpers::UintData qt_methods {
        // Signal 'deviceConnected'
        QtMocHelpers::SignalData<void(const QString &)>(1, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 3 },
        }}),
        // Signal 'deviceDisconnected'
        QtMocHelpers::SignalData<void()>(4, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'frameReceived'
        QtMocHelpers::SignalData<void(const ParsedFrame &)>(5, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 6, 7 },
        }}),
        // Signal 'configActionReceived'
        QtMocHelpers::SignalData<void(const KeyAction &)>(8, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 9, 10 },
        }}),
        // Signal 'statusDataReceived'
        QtMocHelpers::SignalData<void(const DeviceStatus &)>(11, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 12, 13 },
        }}),
        // Signal 'sleepTimeoutReceived'
        QtMocHelpers::SignalData<void(uint32_t)>(14, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 15, 16 },
        }}),
        // Signal 'displayModeReceived'
        QtMocHelpers::SignalData<void(uint8_t)>(17, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 18, 19 },
        }}),
        // Signal 'errorOccurred'
        QtMocHelpers::SignalData<void(const QString &)>(20, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 21 },
        }}),
        // Signal 'sendProgress'
        QtMocHelpers::SignalData<void(int, int)>(22, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Int, 23 }, { QMetaType::Int, 24 },
        }}),
        // Signal 'reconnectStarted'
        QtMocHelpers::SignalData<void()>(25, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'reconnectProgress'
        QtMocHelpers::SignalData<void(int, int)>(26, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Int, 27 }, { QMetaType::Int, 28 },
        }}),
        // Signal 'reconnectFailed'
        QtMocHelpers::SignalData<void(const QString &)>(29, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 30 },
        }}),
        // Signal 'singleConfigReceived'
        QtMocHelpers::SignalData<void(uint8_t)>(31, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 18, 32 },
        }}),
        // Signal 'allConfigsReceived'
        QtMocHelpers::SignalData<void()>(33, 2, QMC::AccessPublic, QMetaType::Void),
        // Slot 'onTryReconnect'
        QtMocHelpers::SlotData<void()>(34, 2, QMC::AccessPrivate, QMetaType::Void),
        // Slot 'onSingleConfigTimeout'
        QtMocHelpers::SlotData<void()>(35, 2, QMC::AccessPrivate, QMetaType::Void),
    };
    QtMocHelpers::UintData qt_properties {
    };
    QtMocHelpers::UintData qt_enums {
        // enum 'State'
        QtMocHelpers::EnumData<enum State>(36, 36, QMC::EnumFlags{}).add({
            {   37, State::Disconnected },
            {   38, State::Connected },
        }),
    };
    return QtMocHelpers::metaObjectData<HidManager, qt_meta_tag_ZN10HidManagerE_t>(QMC::MetaObjectFlag{}, qt_stringData,
            qt_methods, qt_properties, qt_enums);
}
Q_CONSTINIT const QMetaObject HidManager::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN10HidManagerE_t>.stringdata,
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN10HidManagerE_t>.data,
    qt_static_metacall,
    nullptr,
    qt_staticMetaObjectRelocatingContent<qt_meta_tag_ZN10HidManagerE_t>.metaTypes,
    nullptr
} };

void HidManager::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    auto *_t = static_cast<HidManager *>(_o);
    if (_c == QMetaObject::InvokeMetaMethod) {
        switch (_id) {
        case 0: _t->deviceConnected((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1]))); break;
        case 1: _t->deviceDisconnected(); break;
        case 2: _t->frameReceived((*reinterpret_cast<std::add_pointer_t<ParsedFrame>>(_a[1]))); break;
        case 3: _t->configActionReceived((*reinterpret_cast<std::add_pointer_t<KeyAction>>(_a[1]))); break;
        case 4: _t->statusDataReceived((*reinterpret_cast<std::add_pointer_t<DeviceStatus>>(_a[1]))); break;
        case 5: _t->sleepTimeoutReceived((*reinterpret_cast<std::add_pointer_t<uint32_t>>(_a[1]))); break;
        case 6: _t->displayModeReceived((*reinterpret_cast<std::add_pointer_t<uint8_t>>(_a[1]))); break;
        case 7: _t->errorOccurred((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1]))); break;
        case 8: _t->sendProgress((*reinterpret_cast<std::add_pointer_t<int>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<int>>(_a[2]))); break;
        case 9: _t->reconnectStarted(); break;
        case 10: _t->reconnectProgress((*reinterpret_cast<std::add_pointer_t<int>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<int>>(_a[2]))); break;
        case 11: _t->reconnectFailed((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1]))); break;
        case 12: _t->singleConfigReceived((*reinterpret_cast<std::add_pointer_t<uint8_t>>(_a[1]))); break;
        case 13: _t->allConfigsReceived(); break;
        case 14: _t->onTryReconnect(); break;
        case 15: _t->onSingleConfigTimeout(); break;
        default: ;
        }
    }
    if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        switch (_id) {
        default: *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType(); break;
        case 3:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType(); break;
            case 0:
                *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType::fromType< KeyAction >(); break;
            }
            break;
        }
    }
    if (_c == QMetaObject::IndexOfMethod) {
        if (QtMocHelpers::indexOfMethod<void (HidManager::*)(const QString & )>(_a, &HidManager::deviceConnected, 0))
            return;
        if (QtMocHelpers::indexOfMethod<void (HidManager::*)()>(_a, &HidManager::deviceDisconnected, 1))
            return;
        if (QtMocHelpers::indexOfMethod<void (HidManager::*)(const ParsedFrame & )>(_a, &HidManager::frameReceived, 2))
            return;
        if (QtMocHelpers::indexOfMethod<void (HidManager::*)(const KeyAction & )>(_a, &HidManager::configActionReceived, 3))
            return;
        if (QtMocHelpers::indexOfMethod<void (HidManager::*)(const DeviceStatus & )>(_a, &HidManager::statusDataReceived, 4))
            return;
        if (QtMocHelpers::indexOfMethod<void (HidManager::*)(uint32_t )>(_a, &HidManager::sleepTimeoutReceived, 5))
            return;
        if (QtMocHelpers::indexOfMethod<void (HidManager::*)(uint8_t )>(_a, &HidManager::displayModeReceived, 6))
            return;
        if (QtMocHelpers::indexOfMethod<void (HidManager::*)(const QString & )>(_a, &HidManager::errorOccurred, 7))
            return;
        if (QtMocHelpers::indexOfMethod<void (HidManager::*)(int , int )>(_a, &HidManager::sendProgress, 8))
            return;
        if (QtMocHelpers::indexOfMethod<void (HidManager::*)()>(_a, &HidManager::reconnectStarted, 9))
            return;
        if (QtMocHelpers::indexOfMethod<void (HidManager::*)(int , int )>(_a, &HidManager::reconnectProgress, 10))
            return;
        if (QtMocHelpers::indexOfMethod<void (HidManager::*)(const QString & )>(_a, &HidManager::reconnectFailed, 11))
            return;
        if (QtMocHelpers::indexOfMethod<void (HidManager::*)(uint8_t )>(_a, &HidManager::singleConfigReceived, 12))
            return;
        if (QtMocHelpers::indexOfMethod<void (HidManager::*)()>(_a, &HidManager::allConfigsReceived, 13))
            return;
    }
}

const QMetaObject *HidManager::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *HidManager::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_staticMetaObjectStaticContent<qt_meta_tag_ZN10HidManagerE_t>.strings))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int HidManager::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 16)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 16;
    }
    if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 16)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 16;
    }
    return _id;
}

// SIGNAL 0
void HidManager::deviceConnected(const QString & _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 0, nullptr, _t1);
}

// SIGNAL 1
void HidManager::deviceDisconnected()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}

// SIGNAL 2
void HidManager::frameReceived(const ParsedFrame & _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 2, nullptr, _t1);
}

// SIGNAL 3
void HidManager::configActionReceived(const KeyAction & _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 3, nullptr, _t1);
}

// SIGNAL 4
void HidManager::statusDataReceived(const DeviceStatus & _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 4, nullptr, _t1);
}

// SIGNAL 5
void HidManager::sleepTimeoutReceived(uint32_t _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 5, nullptr, _t1);
}

// SIGNAL 6
void HidManager::displayModeReceived(uint8_t _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 6, nullptr, _t1);
}

// SIGNAL 7
void HidManager::errorOccurred(const QString & _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 7, nullptr, _t1);
}

// SIGNAL 8
void HidManager::sendProgress(int _t1, int _t2)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 8, nullptr, _t1, _t2);
}

// SIGNAL 9
void HidManager::reconnectStarted()
{
    QMetaObject::activate(this, &staticMetaObject, 9, nullptr);
}

// SIGNAL 10
void HidManager::reconnectProgress(int _t1, int _t2)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 10, nullptr, _t1, _t2);
}

// SIGNAL 11
void HidManager::reconnectFailed(const QString & _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 11, nullptr, _t1);
}

// SIGNAL 12
void HidManager::singleConfigReceived(uint8_t _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 12, nullptr, _t1);
}

// SIGNAL 13
void HidManager::allConfigsReceived()
{
    QMetaObject::activate(this, &staticMetaObject, 13, nullptr);
}
QT_WARNING_POP
