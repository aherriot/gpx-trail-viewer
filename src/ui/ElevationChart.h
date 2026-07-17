#pragma once

#include <vector>

#include <QChartView>

#include "GpxPoint.h"

QT_BEGIN_NAMESPACE
class QLineSeries;
class QValueAxis;
QT_END_NAMESPACE

class ElevationChart : public QChartView
{
    Q_OBJECT

public:
    explicit ElevationChart(QWidget *parent = nullptr);

    void setTrail(const std::vector<GpxPoint> &points);

private:
    QLineSeries *m_series;
    QValueAxis *m_axisX;
    QValueAxis *m_axisY;
};
