#include <QDir>
#include <QTemporaryFile>
#include <QTest>

#include "GpxParser.h"

class TstGpxParser : public QObject
{
    Q_OBJECT

private slots:
    void parse_validFile_returnsPoints();
    void parse_missingFile_setsError();
    void parse_malformedXml_setsError();
    void parse_noTrackPoints_setsError();
};

namespace
{
    QString writeTempGpx(const QByteArray &contents)
    {
        QTemporaryFile file(QDir::temp().filePath("tst_gpx_XXXXXX.gpx"));
        file.setAutoRemove(false);
        [[maybe_unused]] const bool opened = file.open();
        file.write(contents);
        file.close();
        return file.fileName();
    }
}

void TstGpxParser::parse_validFile_returnsPoints()
{
    const QString path = QStringLiteral(TEST_SAMPLE_DATA_DIR "/sample_trail.gpx");

    QString error;
    const std::vector<GpxPoint> points = GpxParser::parse(path, &error);

    QVERIFY2(error.isEmpty(), qPrintable(error));
    QCOMPARE(points.size(), std::size_t(3));
    QCOMPARE(points[0].lat, 45.4215);
    QCOMPARE(points[0].lon, -75.6972);
    QVERIFY(points[0].hasElevation());
    QCOMPARE(points[0].elevation, 70.0);
    QVERIFY(points[0].hasTimestamp());
    QCOMPARE(points[0].timestamp, QDateTime::fromString("2026-06-01T08:00:00Z", Qt::ISODate));
}

void TstGpxParser::parse_missingFile_setsError()
{
    QString error;
    const std::vector<GpxPoint> points = GpxParser::parse(QStringLiteral("/no/such/file.gpx"), &error);

    QVERIFY(points.empty());
    QVERIFY(!error.isEmpty());
}

void TstGpxParser::parse_malformedXml_setsError()
{
    const QString path = writeTempGpx("<gpx><trk><trkseg><trkpt lat=\"1\" lon=\"2\">");

    QString error;
    const std::vector<GpxPoint> points = GpxParser::parse(path, &error);

    QVERIFY(points.empty());
    QVERIFY(!error.isEmpty());
}

void TstGpxParser::parse_noTrackPoints_setsError()
{
    const QString path = writeTempGpx(
        "<?xml version=\"1.0\"?><gpx><trk><trkseg></trkseg></trk></gpx>");

    QString error;
    const std::vector<GpxPoint> points = GpxParser::parse(path, &error);

    QVERIFY(points.empty());
    QVERIFY(!error.isEmpty());
}

QTEST_APPLESS_MAIN(TstGpxParser)
#include "tst_gpxparser.moc"
