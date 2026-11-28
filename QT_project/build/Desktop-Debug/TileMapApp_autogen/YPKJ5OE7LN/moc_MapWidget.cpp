/****************************************************************************
** Meta object code from reading C++ file 'MapWidget.h'
**
** Created by: The Qt Meta Object Compiler version 69 (Qt 6.10.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../../../src/ui/MapWidget.h"
#include <QtCore/qmetatype.h>

#include <QtCore/qtmochelpers.h>

#include <memory>


#include <QtCore/qxptype_traits.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'MapWidget.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 69
#error "This file was generated using the moc from 6.10.2. It"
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
struct qt_meta_tag_ZN2UI9MapWidgetE_t {};
} // unnamed namespace

template <> constexpr inline auto UI::MapWidget::qt_create_metaobjectdata<qt_meta_tag_ZN2UI9MapWidgetE_t>()
{
    namespace QMC = QtMocConstants;
    QtMocHelpers::StringRefStorage qt_stringData {
        "UI::MapWidget",
        "viewportChanged",
        "",
        "Core::Viewport",
        "vp",
        "markerClicked",
        "Core::MapMarker",
        "marker",
        "addMarkerRequested",
        "lat",
        "lon",
        "performanceMetricsUpdated",
        "renderTimeMs",
        "fps",
        "onTileReady",
        "Core::TileId",
        "id",
        "QImage",
        "image",
        "onKineticTick",
        "onPipelineThrottleTimeout",
        "onFadeTimerTick"
    };

    QtMocHelpers::UintData qt_methods {
        // Signal 'viewportChanged'
        QtMocHelpers::SignalData<void(const Core::Viewport &)>(1, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 3, 4 },
        }}),
        // Signal 'markerClicked'
        QtMocHelpers::SignalData<void(const Core::MapMarker &)>(5, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 6, 7 },
        }}),
        // Signal 'addMarkerRequested'
        QtMocHelpers::SignalData<void(double, double)>(8, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Double, 9 }, { QMetaType::Double, 10 },
        }}),
        // Signal 'performanceMetricsUpdated'
        QtMocHelpers::SignalData<void(double, double)>(11, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Double, 12 }, { QMetaType::Double, 13 },
        }}),
        // Slot 'onTileReady'
        QtMocHelpers::SlotData<void(const Core::TileId &, const QImage &)>(14, 2, QMC::AccessPrivate, QMetaType::Void, {{
            { 0x80000000 | 15, 16 }, { 0x80000000 | 17, 18 },
        }}),
        // Slot 'onKineticTick'
        QtMocHelpers::SlotData<void()>(19, 2, QMC::AccessPrivate, QMetaType::Void),
        // Slot 'onPipelineThrottleTimeout'
        QtMocHelpers::SlotData<void()>(20, 2, QMC::AccessPrivate, QMetaType::Void),
        // Slot 'onFadeTimerTick'
        QtMocHelpers::SlotData<void()>(21, 2, QMC::AccessPrivate, QMetaType::Void),
    };
    QtMocHelpers::UintData qt_properties {
    };
    QtMocHelpers::UintData qt_enums {
    };
    return QtMocHelpers::metaObjectData<MapWidget, qt_meta_tag_ZN2UI9MapWidgetE_t>(QMC::MetaObjectFlag{}, qt_stringData,
            qt_methods, qt_properties, qt_enums);
}
Q_CONSTINIT const QMetaObject UI::MapWidget::staticMetaObject = { {
    QMetaObject::SuperData::link<QWidget::staticMetaObject>(),
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN2UI9MapWidgetE_t>.stringdata,
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN2UI9MapWidgetE_t>.data,
    qt_static_metacall,
    nullptr,
    qt_staticMetaObjectRelocatingContent<qt_meta_tag_ZN2UI9MapWidgetE_t>.metaTypes,
    nullptr
} };

void UI::MapWidget::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    auto *_t = static_cast<MapWidget *>(_o);
    if (_c == QMetaObject::InvokeMetaMethod) {
        switch (_id) {
        case 0: _t->viewportChanged((*reinterpret_cast<std::add_pointer_t<Core::Viewport>>(_a[1]))); break;
        case 1: _t->markerClicked((*reinterpret_cast<std::add_pointer_t<Core::MapMarker>>(_a[1]))); break;
        case 2: _t->addMarkerRequested((*reinterpret_cast<std::add_pointer_t<double>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<double>>(_a[2]))); break;
        case 3: _t->performanceMetricsUpdated((*reinterpret_cast<std::add_pointer_t<double>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<double>>(_a[2]))); break;
        case 4: _t->onTileReady((*reinterpret_cast<std::add_pointer_t<Core::TileId>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QImage>>(_a[2]))); break;
        case 5: _t->onKineticTick(); break;
        case 6: _t->onPipelineThrottleTimeout(); break;
        case 7: _t->onFadeTimerTick(); break;
        default: ;
        }
    }
    if (_c == QMetaObject::IndexOfMethod) {
        if (QtMocHelpers::indexOfMethod<void (MapWidget::*)(const Core::Viewport & )>(_a, &MapWidget::viewportChanged, 0))
            return;
        if (QtMocHelpers::indexOfMethod<void (MapWidget::*)(const Core::MapMarker & )>(_a, &MapWidget::markerClicked, 1))
            return;
        if (QtMocHelpers::indexOfMethod<void (MapWidget::*)(double , double )>(_a, &MapWidget::addMarkerRequested, 2))
            return;
        if (QtMocHelpers::indexOfMethod<void (MapWidget::*)(double , double )>(_a, &MapWidget::performanceMetricsUpdated, 3))
            return;
    }
}

const QMetaObject *UI::MapWidget::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *UI::MapWidget::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_staticMetaObjectStaticContent<qt_meta_tag_ZN2UI9MapWidgetE_t>.strings))
        return static_cast<void*>(this);
    return QWidget::qt_metacast(_clname);
}

int UI::MapWidget::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QWidget::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 8)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 8;
    }
    if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 8)
            *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
        _id -= 8;
    }
    return _id;
}

// SIGNAL 0
void UI::MapWidget::viewportChanged(const Core::Viewport & _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 0, nullptr, _t1);
}

// SIGNAL 1
void UI::MapWidget::markerClicked(const Core::MapMarker & _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 1, nullptr, _t1);
}

// SIGNAL 2
void UI::MapWidget::addMarkerRequested(double _t1, double _t2)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 2, nullptr, _t1, _t2);
}

// SIGNAL 3
void UI::MapWidget::performanceMetricsUpdated(double _t1, double _t2)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 3, nullptr, _t1, _t2);
}
QT_WARNING_POP
