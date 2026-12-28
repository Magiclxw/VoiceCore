/****************************************************************************
** Meta object code from reading C++ file 'voicecommandwidget.h'
**
** Created by: The Qt Meta Object Compiler version 69 (Qt 6.11.0)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../../src/widgets/voicecommandwidget.h"
#include <QtGui/qtextcursor.h>
#include <QtCore/qmetatype.h>
#include <QtCore/QList>

#include <QtCore/qtmochelpers.h>

#include <memory>


#include <QtCore/qxptype_traits.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'voicecommandwidget.h' doesn't include <QObject>."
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
struct qt_meta_tag_ZN18VoiceCommandWidgetE_t {};
} // unnamed namespace

template <> constexpr inline auto VoiceCommandWidget::qt_create_metaobjectdata<qt_meta_tag_ZN18VoiceCommandWidgetE_t>()
{
    namespace QMC = QtMocConstants;
    QtMocHelpers::StringRefStorage qt_stringData {
        "VoiceCommandWidget",
        "syncRequested",
        "",
        "versionRequested",
        "voiceActionChanged",
        "uint8_t",
        "commandIndex",
        "KeyAction",
        "action",
        "voiceModesChanged",
        "QList<VoiceModeInfo>",
        "modes",
        "autoClickConfigRequested",
        "voiceConfigExportRequested",
        "voiceConfigImportRequested",
        "onSearchTextChanged",
        "text",
        "onSyncClicked",
        "onVersionClicked",
        "onModeConfigClicked",
        "onAutoClickConfigClicked",
        "onExportConfigClicked",
        "onImportConfigClicked"
    };

    QtMocHelpers::UintData qt_methods {
        // Signal 'syncRequested'
        QtMocHelpers::SignalData<void()>(1, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'versionRequested'
        QtMocHelpers::SignalData<void()>(3, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'voiceActionChanged'
        QtMocHelpers::SignalData<void(uint8_t, const KeyAction &)>(4, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 5, 6 }, { 0x80000000 | 7, 8 },
        }}),
        // Signal 'voiceModesChanged'
        QtMocHelpers::SignalData<void(const QList<VoiceModeInfo> &)>(9, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 10, 11 },
        }}),
        // Signal 'autoClickConfigRequested'
        QtMocHelpers::SignalData<void()>(12, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'voiceConfigExportRequested'
        QtMocHelpers::SignalData<void()>(13, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'voiceConfigImportRequested'
        QtMocHelpers::SignalData<void()>(14, 2, QMC::AccessPublic, QMetaType::Void),
        // Slot 'onSearchTextChanged'
        QtMocHelpers::SlotData<void(const QString &)>(15, 2, QMC::AccessPrivate, QMetaType::Void, {{
            { QMetaType::QString, 16 },
        }}),
        // Slot 'onSyncClicked'
        QtMocHelpers::SlotData<void()>(17, 2, QMC::AccessPrivate, QMetaType::Void),
        // Slot 'onVersionClicked'
        QtMocHelpers::SlotData<void()>(18, 2, QMC::AccessPrivate, QMetaType::Void),
        // Slot 'onModeConfigClicked'
        QtMocHelpers::SlotData<void()>(19, 2, QMC::AccessPrivate, QMetaType::Void),
        // Slot 'onAutoClickConfigClicked'
        QtMocHelpers::SlotData<void()>(20, 2, QMC::AccessPrivate, QMetaType::Void),
        // Slot 'onExportConfigClicked'
        QtMocHelpers::SlotData<void()>(21, 2, QMC::AccessPrivate, QMetaType::Void),
        // Slot 'onImportConfigClicked'
        QtMocHelpers::SlotData<void()>(22, 2, QMC::AccessPrivate, QMetaType::Void),
    };
    QtMocHelpers::UintData qt_properties {
    };
    QtMocHelpers::UintData qt_enums {
    };
    return QtMocHelpers::metaObjectData<VoiceCommandWidget, qt_meta_tag_ZN18VoiceCommandWidgetE_t>(QMC::MetaObjectFlag{}, qt_stringData,
            qt_methods, qt_properties, qt_enums);
}
Q_CONSTINIT const QMetaObject VoiceCommandWidget::staticMetaObject = { {
    QMetaObject::SuperData::link<QWidget::staticMetaObject>(),
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN18VoiceCommandWidgetE_t>.stringdata,
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN18VoiceCommandWidgetE_t>.data,
    qt_static_metacall,
    nullptr,
    qt_staticMetaObjectRelocatingContent<qt_meta_tag_ZN18VoiceCommandWidgetE_t>.metaTypes,
    nullptr
} };

void VoiceCommandWidget::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    auto *_t = static_cast<VoiceCommandWidget *>(_o);
    if (_c == QMetaObject::InvokeMetaMethod) {
        switch (_id) {
        case 0: _t->syncRequested(); break;
        case 1: _t->versionRequested(); break;
        case 2: _t->voiceActionChanged((*reinterpret_cast<std::add_pointer_t<uint8_t>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<KeyAction>>(_a[2]))); break;
        case 3: _t->voiceModesChanged((*reinterpret_cast<std::add_pointer_t<QList<VoiceModeInfo>>>(_a[1]))); break;
        case 4: _t->autoClickConfigRequested(); break;
        case 5: _t->voiceConfigExportRequested(); break;
        case 6: _t->voiceConfigImportRequested(); break;
        case 7: _t->onSearchTextChanged((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1]))); break;
        case 8: _t->onSyncClicked(); break;
        case 9: _t->onVersionClicked(); break;
        case 10: _t->onModeConfigClicked(); break;
        case 11: _t->onAutoClickConfigClicked(); break;
        case 12: _t->onExportConfigClicked(); break;
        case 13: _t->onImportConfigClicked(); break;
        default: ;
        }
    }
    if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        switch (_id) {
        default: *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType(); break;
        case 2:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType(); break;
            case 1:
                *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType::fromType< KeyAction >(); break;
            }
            break;
        }
    }
    if (_c == QMetaObject::IndexOfMethod) {
        if (QtMocHelpers::indexOfMethod<void (VoiceCommandWidget::*)()>(_a, &VoiceCommandWidget::syncRequested, 0))
            return;
        if (QtMocHelpers::indexOfMethod<void (VoiceCommandWidget::*)()>(_a, &VoiceCommandWidget::versionRequested, 1))
            return;
        if (QtMocHelpers::indexOfMethod<void (VoiceCommandWidget::*)(uint8_t , const KeyAction & )>(_a, &VoiceCommandWidget::voiceActionChanged, 2))
            return;
        if (QtMocHelpers::indexOfMethod<void (VoiceCommandWidget::*)(const QList<VoiceModeInfo> & )>(_a, &VoiceCommandWidget::voiceModesChanged, 3))
            return;
        if (QtMocHelpers::indexOfMethod<void (VoiceCommandWidget::*)()>(_a, &VoiceCommandWidget::autoClickConfigRequested, 4))
            return;
        if (QtMocHelpers::indexOfMethod<void (VoiceCommandWidget::*)()>(_a, &VoiceCommandWidget::voiceConfigExportRequested, 5))
            return;
        if (QtMocHelpers::indexOfMethod<void (VoiceCommandWidget::*)()>(_a, &VoiceCommandWidget::voiceConfigImportRequested, 6))
            return;
    }
}

const QMetaObject *VoiceCommandWidget::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *VoiceCommandWidget::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_staticMetaObjectStaticContent<qt_meta_tag_ZN18VoiceCommandWidgetE_t>.strings))
        return static_cast<void*>(this);
    return QWidget::qt_metacast(_clname);
}

int VoiceCommandWidget::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QWidget::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 14)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 14;
    }
    if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 14)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 14;
    }
    return _id;
}

// SIGNAL 0
void VoiceCommandWidget::syncRequested()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}

// SIGNAL 1
void VoiceCommandWidget::versionRequested()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}

// SIGNAL 2
void VoiceCommandWidget::voiceActionChanged(uint8_t _t1, const KeyAction & _t2)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 2, nullptr, _t1, _t2);
}

// SIGNAL 3
void VoiceCommandWidget::voiceModesChanged(const QList<VoiceModeInfo> & _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 3, nullptr, _t1);
}

// SIGNAL 4
void VoiceCommandWidget::autoClickConfigRequested()
{
    QMetaObject::activate(this, &staticMetaObject, 4, nullptr);
}

// SIGNAL 5
void VoiceCommandWidget::voiceConfigExportRequested()
{
    QMetaObject::activate(this, &staticMetaObject, 5, nullptr);
}

// SIGNAL 6
void VoiceCommandWidget::voiceConfigImportRequested()
{
    QMetaObject::activate(this, &staticMetaObject, 6, nullptr);
}
QT_WARNING_POP
