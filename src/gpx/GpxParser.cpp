#include "GpxParser.h"

#include <limits>

#include <QFile>
#include <QXmlStreamReader>

namespace
{
    void setError(QString *errorOut, const QString &message)
    {
        if (errorOut)
            *errorOut = message;
    }

    GpxPoint readTrkpt(QXmlStreamReader &xml)
    {
        GpxPoint point;
        point.lat = xml.attributes().value("lat").toDouble();
        point.lon = xml.attributes().value("lon").toDouble();

        while (!(xml.tokenType() == QXmlStreamReader::EndElement && xml.name() == QLatin1String("trkpt")))
        {
            xml.readNext();

            if (xml.tokenType() == QXmlStreamReader::StartElement)
            {
                if (xml.name() == QLatin1String("ele"))
                {
                    point.elevation = xml.readElementText().toDouble();
                }
                else if (xml.name() == QLatin1String("time"))
                {
                    point.timestamp = QDateTime::fromString(xml.readElementText(), Qt::ISODate);
                }
            }
            else if (xml.atEnd() || xml.hasError())
            {
                break;
            }
        }

        return point;
    }
}

std::vector<GpxPoint> GpxParser::parse(const QString &filePath, QString *errorOut)
{
    setError(errorOut, QString());

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        setError(errorOut, QStringLiteral("Could not open file: %1").arg(filePath));
        return {};
    }

    std::vector<GpxPoint> points;
    QXmlStreamReader xml(&file);

    while (!xml.atEnd() && !xml.hasError())
    {
        xml.readNext();

        if (xml.tokenType() == QXmlStreamReader::StartElement && xml.name() == QLatin1String("trkpt"))
        {
            points.push_back(readTrkpt(xml));
        }
    }

    if (xml.hasError())
    {
        setError(errorOut, QStringLiteral("XML parse error: %1").arg(xml.errorString()));
        return {};
    }

    if (points.empty())
    {
        setError(errorOut, QStringLiteral("No track points found in file"));
        return {};
    }

    return points;
}
