#include "MapView.h"

#include <QGeoCoordinate>
#include <QMetaObject>
#include <QQuickItem>
#include <QUrl>
#include <QVariant>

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
