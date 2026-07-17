#pragma once

#include <vector>

#include <QWidget>

#include "GpxPoint.h"

QT_BEGIN_NAMESPACE
class QChart;
class QChartView;
class QTabBar;
class QLineSeries;
class QValueAxis;
QT_END_NAMESPACE

class ProfileChart : public QWidget
{
    Q_OBJECT

public:
    explicit ProfileChart(QWidget *parent = nullptr);

    void setTrail(const std::vector<GpxPoint> &points);

private:
    enum Metric
    {
        Elevation,
        Speed
    };

    void showMetric(Metric metric);

    QTabBar *m_metricTabs;
    QChart *m_chart;
    QChartView *m_chartView;
    QValueAxis *m_axisX;

    QLineSeries *m_elevationSeries;
    QValueAxis *m_elevationAxisY;
    bool m_hasElevationData;

    QLineSeries *m_speedSeries;
    QValueAxis *m_speedAxisY;
    bool m_hasSpeedData;

    double m_totalDistanceKm;
    bool m_loaded;
};
