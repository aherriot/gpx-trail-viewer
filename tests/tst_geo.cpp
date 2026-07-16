#include <QTest>

#include "Geo.h"

class TstGeo : public QObject
{
    Q_OBJECT

private slots:
    void haversine_samePoint_isZero();
    void haversine_knownDistance();
    void totalDistance_sumsSegments();
};

void TstGeo::haversine_samePoint_isZero()
{
    GpxPoint a{45.4215, -75.6972};
    QCOMPARE(Geo::haversineMeters(a, a), 0.0);
}

void TstGeo::haversine_knownDistance()
{
    // Paris (48.8566, 2.3522) to London (51.5074, -0.1278): ~343.5 km great-circle distance.
    GpxPoint paris{48.8566, 2.3522};
    GpxPoint london{51.5074, -0.1278};

    const double distanceKm = Geo::haversineMeters(paris, london) / 1000.0;
    QVERIFY(qAbs(distanceKm - 343.5) < 2.0);
}

void TstGeo::totalDistance_sumsSegments()
{
    GpxPoint a{45.4215, -75.6972};
    GpxPoint b{45.4220, -75.6980};
    GpxPoint c{45.4230, -75.6990};

    const double ab = Geo::haversineMeters(a, b);
    const double bc = Geo::haversineMeters(b, c);

    std::vector<GpxPoint> points{a, b, c};
    QCOMPARE(Geo::totalDistanceMeters(points), ab + bc);
}

QTEST_APPLESS_MAIN(TstGeo)
#include "tst_geo.moc"
