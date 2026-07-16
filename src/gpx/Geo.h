#pragma once

#include <vector>

#include "GpxPoint.h"

namespace Geo
{
    double haversineMeters(const GpxPoint &a, const GpxPoint &b);
    double totalDistanceMeters(const std::vector<GpxPoint> &points);
}
