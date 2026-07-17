#include "MapView.h"

#include <QGeoCoordinate>
#include <QInputDevice>
#include <QMetaObject>
#include <QNativeGestureEvent>
#include <QPointingDevice>
#include <QQuickItem>
#include <QUrl>
#include <QVariant>
#include <QWheelEvent>

MapView::MapView(QWidget *parent)
    : QQuickWidget(parent)
{
    setResizeMode(QQuickWidget::SizeRootObjectToView);
    setSource(QUrl(QStringLiteral("qrc:/qml/MapView.qml")));
}

void MapView::setTrail(const std::vector<GpxPoint> &points)
{
    QVariantList coords;
    coords.reserve(static_cast<int>(points.size()));
    for (const GpxPoint &point : points)
        coords.append(QVariant::fromValue(QGeoCoordinate(point.lat, point.lon)));

    QMetaObject::invokeMethod(rootObject(), "setPath", Qt::DirectConnection, Q_ARG(QVariant, QVariant(coords)));
}

bool MapView::event(QEvent *event)
{
    // QQuickWidget does not reliably forward wheel/native-gesture events into the QML
    // scene, so trackpad pan/zoom is handled directly here instead of via QML handlers.
    if (event->type() == QEvent::Wheel)
    {
        auto *wheelEvent = static_cast<QWheelEvent *>(event);
        const bool isTouchpad = wheelEvent->pointingDevice()
            && wheelEvent->pointingDevice()->type() == QInputDevice::DeviceType::TouchPad;

        if (isTouchpad)
        {
            // Trackpad two-finger scroll: pan. Prefer pixelDelta when the platform
            // supplies it; otherwise approximate pixels from angleDelta.
            QPointF delta = wheelEvent->pixelDelta();
            if (delta.isNull())
                delta = QPointF(wheelEvent->angleDelta()) / 8.0;

            QMetaObject::invokeMethod(rootObject(), "panBy", Qt::DirectConnection,
                                       Q_ARG(QVariant, QVariant(-delta.x())),
                                       Q_ARG(QVariant, QVariant(-delta.y())));
        }
        else
        {
            // Physical mouse wheel: zoom.
            const int steps = wheelEvent->angleDelta().y() > 0 ? 1 : -1;
            QMetaObject::invokeMethod(rootObject(), "zoomStep", Qt::DirectConnection,
                                       Q_ARG(QVariant, QVariant(steps)));
        }
        return true;
    }

    if (event->type() == QEvent::NativeGesture)
    {
        auto *gestureEvent = static_cast<QNativeGestureEvent *>(event);
        if (gestureEvent->gestureType() == Qt::ZoomNativeGesture)
        {
            QMetaObject::invokeMethod(rootObject(), "zoomBy", Qt::DirectConnection,
                                       Q_ARG(QVariant, QVariant(gestureEvent->value())));
            return true;
        }
    }

    return QQuickWidget::event(event);
}
