#include "Geo.h"

#include <cmath>

namespace
{
    constexpr double kEarthRadiusMeters = 6371000.0;

    double toRadians(double degrees)
    {
        return degrees * M_PI / 180.0;
    }
}

namespace Geo
{
    double haversineMeters(const GpxPoint &a, const GpxPoint &b)
    {
        const double lat1 = toRadians(a.lat);
        const double lat2 = toRadians(b.lat);
        const double dLat = toRadians(b.lat - a.lat);
        const double dLon = toRadians(b.lon - a.lon);

        const double sinDLat = std::sin(dLat / 2.0);
        const double sinDLon = std::sin(dLon / 2.0);

        const double h = sinDLat * sinDLat + std::cos(lat1) * std::cos(lat2) * sinDLon * sinDLon;
        const double c = 2.0 * std::atan2(std::sqrt(h), std::sqrt(1.0 - h));

        return kEarthRadiusMeters * c;
    }

    double totalDistanceMeters(const std::vector<GpxPoint> &points)
    {
        double total = 0.0;
        for (std::size_t i = 1; i < points.size(); ++i)
            total += haversineMeters(points[i - 1], points[i]);
        return total;
    }
}
