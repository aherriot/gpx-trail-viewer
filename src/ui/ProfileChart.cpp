#include "ProfileChart.h"

#include <limits>

#include <QChart>
#include <QChartView>
#include <QHBoxLayout>
#include <QLineSeries>
#include <QTabBar>
#include <QValueAxis>
#include <QVBoxLayout>

#include "Geo.h"

namespace
{
    void applyRange(QValueAxis *axis, double min, double max)
    {
        if (min == max)
            axis->setRange(min - 1.0, max + 1.0);
        else
        {
            axis->setRange(min, max);
            axis->applyNiceNumbers();
        }
    }

    // GPS-derived speed over very short intervals is dominated by position noise
    // (a few meters of jitter divided by ~1 second reads as tens of km/h), so
    // implausibly high readings are dropped before smoothing the rest.
    constexpr double kMinSpeedSampleSeconds = 1.0;
    constexpr double kMaxPlausibleSpeedKmh = 120.0;
    constexpr int kSpeedSmoothingWindow = 5;

    std::vector<double> movingAverage(const std::vector<double> &values, int window)
    {
        std::vector<double> smoothed(values.size());
        const int halfWindow = window / 2;

        for (std::size_t i = 0; i < values.size(); ++i)
        {
            const int lo = std::max(0, static_cast<int>(i) - halfWindow);
            const int hi = std::min(static_cast<int>(values.size()) - 1, static_cast<int>(i) + halfWindow);

            double sum = 0.0;
            for (int j = lo; j <= hi; ++j)
                sum += values[j];
            smoothed[i] = sum / (hi - lo + 1);
        }

        return smoothed;
    }
}

ProfileChart::ProfileChart(QWidget *parent)
    : QWidget(parent)
    , m_metricTabs(new QTabBar(this))
    , m_chart(new QChart())
    , m_chartView(new QChartView(m_chart, this))
    , m_axisX(new QValueAxis())
    , m_elevationSeries(new QLineSeries())
    , m_elevationAxisY(new QValueAxis())
    , m_hasElevationData(false)
    , m_speedSeries(new QLineSeries())
    , m_speedAxisY(new QValueAxis())
    , m_hasSpeedData(false)
    , m_totalDistanceKm(0.0)
    , m_loaded(false)
{
    m_metricTabs->addTab(QStringLiteral("Elevation"));
    m_metricTabs->addTab(QStringLiteral("Speed"));
    m_metricTabs->setExpanding(false);
    connect(m_metricTabs, &QTabBar::currentChanged, this, [this](int index) {
        showMetric(index == 0 ? Elevation : Speed);
    });

    m_chartView->setRenderHint(QPainter::Antialiasing);
    m_chartView->setMinimumHeight(180);
    m_chart->legend()->hide();
    m_chart->setTitle(QStringLiteral("Open a .gpx file to see its profile"));

    const QFont axisTitleFont(font().family(), 9);
    m_axisX->setTitleText(QStringLiteral("Distance (km)"));
    m_axisX->setTitleFont(axisTitleFont);
    m_elevationAxisY->setTitleText(QStringLiteral("Elevation (m)"));
    m_elevationAxisY->setTitleFont(axisTitleFont);
    m_speedAxisY->setTitleText(QStringLiteral("Speed (km/h)"));
    m_speedAxisY->setTitleFont(axisTitleFont);
    m_chart->addAxis(m_axisX, Qt::AlignBottom);

    auto *tabsRow = new QHBoxLayout();
    tabsRow->setContentsMargins(0, 0, 0, 0);
    tabsRow->addWidget(m_metricTabs, 0);
    tabsRow->addStretch(1);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addLayout(tabsRow);
    layout->addWidget(m_chartView, 1);

    showMetric(Elevation);
}

void ProfileChart::setTrail(const std::vector<GpxPoint> &points)
{
    m_elevationSeries->clear();
    m_speedSeries->clear();
    m_totalDistanceKm = 0.0;

    double minElevation = std::numeric_limits<double>::max();
    double maxElevation = std::numeric_limits<double>::lowest();

    std::vector<double> speedDistancesKm;
    std::vector<double> rawSpeedsKmh;

    for (std::size_t i = 0; i < points.size(); ++i)
    {
        double segmentDistanceMeters = 0.0;
        if (i > 0)
        {
            segmentDistanceMeters = Geo::haversineMeters(points[i - 1], points[i]);
            m_totalDistanceKm += segmentDistanceMeters / 1000.0;
        }

        if (points[i].hasElevation())
        {
            m_elevationSeries->append(m_totalDistanceKm, points[i].elevation);
            minElevation = std::min(minElevation, points[i].elevation);
            maxElevation = std::max(maxElevation, points[i].elevation);
        }

        if (i > 0 && points[i - 1].hasTimestamp() && points[i].hasTimestamp())
        {
            const double dtSeconds = points[i - 1].timestamp.secsTo(points[i].timestamp);
            if (dtSeconds >= kMinSpeedSampleSeconds)
            {
                const double speedKmh = (segmentDistanceMeters / 1000.0) / (dtSeconds / 3600.0);
                if (speedKmh <= kMaxPlausibleSpeedKmh)
                {
                    speedDistancesKm.push_back(m_totalDistanceKm);
                    rawSpeedsKmh.push_back(speedKmh);
                }
            }
        }
    }

    const std::vector<double> smoothedSpeedsKmh = movingAverage(rawSpeedsKmh, kSpeedSmoothingWindow);

    double minSpeed = std::numeric_limits<double>::max();
    double maxSpeed = std::numeric_limits<double>::lowest();
    for (std::size_t i = 0; i < smoothedSpeedsKmh.size(); ++i)
    {
        m_speedSeries->append(speedDistancesKm[i], smoothedSpeedsKmh[i]);
        minSpeed = std::min(minSpeed, smoothedSpeedsKmh[i]);
        maxSpeed = std::max(maxSpeed, smoothedSpeedsKmh[i]);
    }

    m_hasElevationData = m_elevationSeries->count() > 0;
    m_hasSpeedData = m_speedSeries->count() > 0;
    m_loaded = true;

    m_axisX->setRange(0.0, m_totalDistanceKm > 0.0 ? m_totalDistanceKm : 1.0);
    if (m_hasElevationData)
        applyRange(m_elevationAxisY, minElevation, maxElevation);
    if (m_hasSpeedData)
        applyRange(m_speedAxisY, minSpeed, maxSpeed);

    showMetric(m_metricTabs->currentIndex() == 0 ? Elevation : Speed);
}

void ProfileChart::showMetric(Metric metric)
{
    for (QAbstractSeries *series : m_chart->series())
        m_chart->removeSeries(series);
    if (m_chart->axes(Qt::Vertical).count() > 0)
        m_chart->removeAxis(m_chart->axes(Qt::Vertical).first());

    QLineSeries *series = (metric == Elevation) ? m_elevationSeries : m_speedSeries;
    QValueAxis *axisY = (metric == Elevation) ? m_elevationAxisY : m_speedAxisY;
    const bool hasData = (metric == Elevation) ? m_hasElevationData : m_hasSpeedData;

    m_chart->addSeries(series);
    m_chart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(m_axisX);
    series->attachAxis(axisY);

    if (!m_loaded)
        return;

    if (!hasData)
    {
        m_chart->setTitle(metric == Elevation ? QStringLiteral("No elevation data in this trail")
                                                : QStringLiteral("No speed data (trail has no timestamps)"));
    }
    else
    {
        m_chart->setTitle(metric == Elevation ? QStringLiteral("Elevation Profile") : QStringLiteral("Speed Profile"));
    }
}
