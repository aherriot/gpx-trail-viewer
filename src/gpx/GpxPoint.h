#pragma once

#include <QDateTime>
#include <limits>

struct GpxPoint
{
    double lat = 0.0;
    double lon = 0.0;
    double elevation = std::numeric_limits<double>::quiet_NaN();
    QDateTime timestamp;

    bool hasElevation() const { return !std::isnan(elevation); }
    bool hasTimestamp() const { return timestamp.isValid(); }
};
