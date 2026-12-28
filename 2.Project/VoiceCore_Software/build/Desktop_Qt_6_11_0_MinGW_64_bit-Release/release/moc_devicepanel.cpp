/****************************************************************************
** Meta object code from reading C++ file 'devicepanel.h'
**
** Created by: The Qt Meta Object Compiler version 69 (Qt 6.11.0)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../../src/widgets/devicepanel.h"
#include <QtGui/qtextcursor.h>
#include <QtCore/qmetatype.h>

#include <QtCore/qtmochelpers.h>

#include <memory>


#include <QtCore/qxptype_traits.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'devicepanel.h' doesn't include <QObject>."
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
struct qt_meta_tag_ZN11DevicePanelE_t {};
} // unnamed namespace

template <> constexpr inline auto DevicePanel::qt_create_metaobjectdata<qt_meta_tag_ZN11DevicePanelE_t>()
{
    namespace QMC = QtMocConstants;
    QtMocHelpers::StringRefStorage qt_stringData {
        "DevicePanel",
        "resetRequested",
        "",
        "importRequested",
        "exportRequested",
        "firmwareUpdateRequested",
        "countdownSeconds",
        "cloudBuildRequested",
        "loadFromDeviceRequested",
        "onRefreshClicked",
        "onConnectClicked",
        "onSleepTimeoutReceived",
        "uint32_t",
        "timeoutMs",
        "onSendSleepTimeout",
        "onGetSleepTimeout",
        "onDisplayModeReceived",
        "uint8_t",
        "mode",
        "onSendDisplayMode",
        "onGetDisplayMode",
        "onSendBootPassword",
        "onAutoStartToggled",
        "enabled"
    };

    QtMocHelpers::UintData qt_methods {
        // Signal 'resetRequested'
        QtMocHelpers::SignalData<void()>(1, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'importRequested'
        QtMocHelpers::SignalData<void()>(3, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'exportRequested'
        QtMocHelpers::SignalData<void()>(4, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'firmwareUpdateRequested'
        QtMocHelpers::SignalData<void(int)>(5, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Int, 6 },
        }}),
        // Signal 'cloudBuildRequested'
        QtMocHelpers::SignalData<void()>(7, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'loadFromDeviceRequested'
        QtMocHelpers::SignalData<void()>(8, 2, QMC::AccessPublic, QMetaType::Void),
        // Slot 'onRefreshClicked'
        QtMocHelpers::SlotData<void()>(9, 2, QMC::AccessPrivate, QMetaType::Void),
        // Slot 'onConnectClicked'
        QtMocHelpers::SlotData<void()>(10, 2, QMC::AccessPrivate, QMetaType::Void),
        // Slot 'onSleepTimeoutReceived'
        QtMocHelpers::SlotData<void(uint32_t)>(11, 2, QMC::AccessPrivate, QMetaType::Void, {{
            { 0x80000000 | 12, 13 },
        }}),
        // Slot 'onSendSleepTimeout'
        QtMocHelpers::SlotData<void()>(14, 2, QMC::AccessPrivate, QMetaType::Void),
        // Slot 'onGetSleepTimeout'
        QtMocHelpers::SlotData<void()>(15, 2, QMC::AccessPrivate, QMetaType::Void),
        // Slot 'onDisplayModeReceived'
        QtMocHelpers::SlotData<void(uint8_t)>(16, 2, QMC::AccessPrivate, QMetaType::Void, {{
            { 0x80000000 | 17, 18 },
        }}),
        // Slot 'onSendDisplayMode'
        QtMocHelpers::SlotData<void()>(19, 2, QMC::AccessPrivate, QMetaType::Void),
        // Slot 'onGetDisplayMode'
        QtMocHelpers::SlotData<void()>(20, 2, QMC::AccessPrivate, QMetaType::Void),
        // Slot 'onSendBootPassword'
        QtMocHelpers::SlotData<void()>(21, 2, QMC::AccessPrivate, QMetaType::Void),
        // Slot 'onAutoStartToggled'
        QtMocHelpers::SlotData<void(bool)>(22, 2, QMC::AccessPrivate, QMetaType::Void, {{
            { QMetaType::Bool, 23 },
        }}),
    };
    QtMocHelpers::UintData qt_properties {
    };
    QtMocHelpers::UintData qt_enums {
    };
    return QtMocHelpers::metaObjectData<DevicePanel, qt_meta_tag_ZN11DevicePanelE_t>(QMC::MetaObjectFlag{}, qt_stringData,
            qt_methods, qt_properties, qt_enums);
}
Q_CONSTINIT const QMetaObject DevicePanel::staticMetaObject = { {
    QMetaObject::SuperData::link<QWidget::staticMetaObject>(),
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN11DevicePanelE_t>.stringdata,
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN11DevicePanelE_t>.data,
    qt_static_metacall,
    nullptr,
    qt_staticMetaObjectRelocatingContent<qt_meta_tag_ZN11DevicePanelE_t>.metaTypes,
    nullptr
} };

void DevicePanel::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    auto *_t = static_cast<DevicePanel *>(_o);
    if (_c == QMetaObject::InvokeMetaMethod) {
        switch (_id) {
        case 0: _t->resetRequested(); break;
        case 1: _t->importRequested(); break;
        case 2: _t->exportRequested(); break;
        case 3: _t->firmwareUpdateRequested((*reinterpret_cast<std::add_pointer_t<int>>(_a[1]))); break;
        case 4: _t->cloudBuildRequested(); break;
        case 5: _t->loadFromDeviceRequested(); break;
        case 6: _t->onRefreshClicked(); break;
        case 7: _t->onConnectClicked(); break;
        case 8: _t->onSleepTimeoutReceived((*reinterpret_cast<std::add_pointer_t<uint32_t>>(_a[1]))); break;
        case 9: _t->onSendSleepTimeout(); break;
        case 10: _t->onGetSleepTimeout(); break;
        case 11: _t->onDisplayModeReceived((*reinterpret_cast<std::add_pointer_t<uint8_t>>(_a[1]))); break;
        case 12: _t->onSendDisplayMode(); break;
        case 13: _t->onGetDisplayMode(); break;
        case 14: _t->onSendBootPassword(); break;
        case 15: _t->onAutoStartToggled((*reinterpret_cast<std::add_pointer_t<bool>>(_a[1]))); break;
        default: ;
        }
    }
    if (_c == QMetaObject::IndexOfMethod) {
        if (QtMocHelpers::indexOfMethod<void (DevicePanel::*)()>(_a, &DevicePanel::resetRequested, 0))
            return;
        if (QtMocHelpers::indexOfMethod<void (DevicePanel::*)()>(_a, &DevicePanel::importRequested, 1))
            return;
        if (QtMocHelpers::indexOfMethod<void (DevicePanel::*)()>(_a, &DevicePanel::exportRequested, 2))
            return;
        if (QtMocHelpers::indexOfMethod<void (DevicePanel::*)(int )>(_a, &DevicePanel::firmwareUpdateRequested, 3))
            return;
        if (QtMocHelpers::indexOfMethod<void (DevicePanel::*)()>(_a, &DevicePanel::cloudBuildRequested, 4))
            return;
        if (QtMocHelpers::indexOfMethod<void (DevicePanel::*)()>(_a, &DevicePanel::loadFromDeviceRequested, 5))
            return;
    }
}

const QMetaObject *DevicePanel::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *DevicePanel::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_staticMetaObjectStaticContent<qt_meta_tag_ZN11DevicePanelE_t>.strings))
        return static_cast<void*>(this);
    return QWidget::qt_metacast(_clname);
}

int DevicePanel::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QWidget::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 16)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 16;
    }
    if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 16)
            *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
        _id -= 16;
    }
    return _id;
}

// SIGNAL 0
void DevicePanel::resetRequested()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}

// SIGNAL 1
void DevicePanel::importRequested()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}

// SIGNAL 2
void DevicePanel::exportRequested()
{
    QMetaObject::activate(this, &staticMetaObject, 2, nullptr);
}

// SIGNAL 3
void DevicePanel::firmwareUpdateRequested(int _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 3, nullptr, _t1);
}

// SIGNAL 4
void DevicePanel::cloudBuildRequested()
{
    QMetaObject::activate(this, &staticMetaObject, 4, nullptr);
}

// SIGNAL 5
void DevicePanel::loadFromDeviceRequested()
{
    QMetaObject::activate(this, &staticMetaObject, 5, nullptr);
}
QT_WARNING_POP
