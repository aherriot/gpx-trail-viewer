#pragma once

#include <vector>

#include <QString>

#include "GpxPoint.h"

class GpxParser
{
public:
    static std::vector<GpxPoint> parse(const QString &filePath, QString *errorOut = nullptr);
};
