#pragma once

#include <vector>

#include <QQuickWidget>

#include "GpxPoint.h"

class MapView : public QQuickWidget
{
    Q_OBJECT

public:
    explicit MapView(QWidget *parent = nullptr);

    void setTrail(const std::vector<GpxPoint> &points);

protected:
    bool event(QEvent *event) override;
};
