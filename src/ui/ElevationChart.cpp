#include "ElevationChart.h"

#include <limits>

#include <QChart>
#include <QLineSeries>
#include <QValueAxis>

#include "Geo.h"

ElevationChart::ElevationChart(QWidget *parent)
    : QChartView(new QChart(), parent)
    , m_series(new QLineSeries())
    , m_axisX(new QValueAxis())
    , m_axisY(new QValueAxis())
{
    setRenderHint(QPainter::Antialiasing);

    chart()->addSeries(m_series);
    chart()->legend()->hide();
    chart()->setTitle(QStringLiteral("Open a .gpx file to see its elevation profile"));

    m_axisX->setTitleText(QStringLiteral("Distance (km)"));
    m_axisY->setTitleText(QStringLiteral("Elevation (m)"));

    chart()->addAxis(m_axisX, Qt::AlignBottom);
    chart()->addAxis(m_axisY, Qt::AlignLeft);
    m_series->attachAxis(m_axisX);
    m_series->attachAxis(m_axisY);
}

void ElevationChart::setTrail(const std::vector<GpxPoint> &points)
{
    m_series->clear();

    double cumulativeDistanceKm = 0.0;
    double minElevation = std::numeric_limits<double>::max();
    double maxElevation = std::numeric_limits<double>::lowest();

    for (std::size_t i = 0; i < points.size(); ++i)
    {
        if (i > 0)
            cumulativeDistanceKm += Geo::haversineMeters(points[i - 1], points[i]) / 1000.0;

        if (!points[i].hasElevation())
            continue;

        m_series->append(cumulativeDistanceKm, points[i].elevation);
        minElevation = std::min(minElevation, points[i].elevation);
        maxElevation = std::max(maxElevation, points[i].elevation);
    }

    if (m_series->count() == 0)
    {
        chart()->setTitle(QStringLiteral("No elevation data in this trail"));
        m_axisX->setRange(0.0, 1.0);
        m_axisY->setRange(0.0, 1.0);
        return;
    }

    chart()->setTitle(QStringLiteral("Elevation Profile"));
    m_axisX->setRange(0.0, cumulativeDistanceKm);

    if (minElevation == maxElevation)
    {
        m_axisY->setRange(minElevation - 1.0, maxElevation + 1.0);
    }
    else
    {
        m_axisY->setRange(minElevation, maxElevation);
        m_axisY->applyNiceNumbers();
    }
}
