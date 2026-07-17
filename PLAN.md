# GPX Trail Viewer — Implementation Plan

## Context

Building on the existing Qt6/CMake hello-world (`main.cpp`, `CMakeLists.txt`, Homebrew Qt 6.11.1, no Qt Creator). Goal: a phased learning project — parse GPX trail files in C++, show them in a Qt Widgets UI, then visualize the route on an interactive Qt Location map. Each phase should produce a runnable, demoable app before moving to the next.

## Target project structure

```
qt-tracker/
  CMakeLists.txt
  main.cpp
  src/
    gpx/
      GpxPoint.h          # Phase 1
      GpxParser.h/.cpp    # Phase 1
      Geo.h/.cpp          # Phase 1 (Haversine)
    ui/
      MainWindow.h/.cpp   # Phase 2
      TrailTableModel.h/.cpp  # Phase 2
      MapView.h/.cpp      # Phase 3
  tests/
    tst_gpxparser.cpp     # Phase 1
    tst_geo.cpp           # Phase 1
  sample_data/
    sample_trail.gpx      # small hand-written or downloaded sample
```

Introduce `src/` once Phase 1 starts (hello-world stays flat until then).

## Phase 1 — Data Layer (C++ & Geospatial Logic)

**Goal:** parse a `.gpx` file into an in-memory point list; compute total trail distance.

1. `GpxPoint` struct: `double lat, lon, elevation; QDateTime timestamp;` (elevation/timestamp optional/NaN if absent).
2. `GpxParser` class using `QXmlStreamReader` (already available via `Qt6::Core`, no new dependency):
   - `static std::vector<GpxPoint> parse(const QString &filePath, QString *errorOut = nullptr)`
   - Walk `<trk><trkseg><trkpt lat=".." lon="..">` elements, read optional `<ele>` and `<time>` children.
   - Return empty vector + error message on malformed XML or missing `<trkpt>` elements (no exceptions — Qt-style error-out param).
3. `Geo::haversineMeters(GpxPoint a, GpxPoint b)` and `Geo::totalDistanceMeters(const std::vector<GpxPoint>&)`.
4. Unit tests via Qt Test (`QTest`) module, added as a second CMake target:
   - `tst_gpxparser`: valid file, missing file, malformed XML, file with no track points.
   - `tst_geo`: known-distance point pairs (e.g., verify against a known haversine result to within a meter).
5. Sample data: user-provided 3-point sample committed as `sample_data/sample_trail.gpx`, extended with `<time>` elements so the Phase 2 Time column and optional-timestamp parsing path are both exercised:
   ```xml
   <?xml version="1.0" encoding="UTF-8"?>
   <gpx version="1.1" creator="MyProject">
     <trk>
       <name>My Test Walk</name>
       <trkseg>
         <trkpt lat="45.4215" lon="-75.6972"><ele>70</ele><time>2026-06-01T08:00:00Z</time></trkpt>
         <trkpt lat="45.4220" lon="-75.6980"><ele>72</ele><time>2026-06-01T08:02:00Z</time></trkpt>
         <trkpt lat="45.4230" lon="-75.6990"><ele>75</ele><time>2026-06-01T08:05:00Z</time></trkpt>
       </trkseg>
     </trk>
   </gpx>
   ```
   Parser and tests still treat timestamp (and elevation) as optional/nullable, since not all real-world GPX files include them.

**CMake changes:** add `find_package(Qt6 REQUIRED COMPONENTS Core Test)`, `enable_testing()`, a `tests/` subdirectory or targets, and `add_test(...)`.

**Verification:** `ctest` passes; a throwaway `main.cpp` change (temporary, reverted before Phase 2) prints parsed point count + total distance for `sample_data/sample_trail.gpx` to confirm parsing end-to-end. With the 3 sample points, expect ~2 small consecutive-segment distances (~tens of meters each).

## Phase 2 — UI Layer (Qt Widgets)

**Goal:** replace the hello-world `QLabel` with a real `QMainWindow` app: open a GPX file, show its points in a table.

1. `MainWindow : public QMainWindow`:
   - Menu bar → `File > Open...` (`QAction`, `Ctrl+O`) → `QFileDialog::getOpenFileName` filtered to `*.gpx`.
   - On successful parse: populate table; show status bar message with point count + total distance (reuse `Geo::totalDistanceMeters` from Phase 1).
   - On parse error: `QMessageBox::warning`.
2. `TrailTableModel : public QAbstractTableModel` wrapping `std::vector<GpxPoint>` — columns: `#`, `Lat`, `Lon`, `Elevation`, `Time`. (Model/view instead of manually filling `QTableWidget` — small step up in Qt idiom, still simple.)
3. `main.cpp` shrinks to just constructing `QApplication` + `MainWindow`.
4. Manual test: open the Phase 1 sample GPX, confirm table populates and status bar shows correct distance; try opening a bad file, confirm the warning dialog.

**CMake changes:** add `Widgets` (already present), no new deps.

## Phase 3 — Visualization Layer (Qt Location)

**Goal:** show the parsed trail as a polyline on an interactive OpenStreetMap-tiled map, embedded in the existing Widgets window.

Qt Location's `Map`/`MapPolyline` types are QML-only, so this phase embeds a small QML scene inside the Widgets app via `QQuickWidget`.

1. Add CMake components: `find_package(Qt6 REQUIRED COMPONENTS ... Quick QuickWidgets Positioning Location)`; link `Qt6::Quick Qt6::QuickWidgets Qt6::Positioning Qt6::Location`.
2. `resources/MapView.qml`:
   - `import QtLocation`, `import QtPositioning`
   - `Map { plugin: Plugin { name: "osm" } }` + a `MapItemView`/`MapPolyline` bound to a coordinate list.
   - Expose a QML-callable slot/property (e.g. `setPath(var coords)`) to receive points pushed from C++.
3. `MapView` C++ wrapper (`QQuickWidget` subclass or thin helper) that:
   - Loads `MapView.qml` as its source.
   - Converts `std::vector<GpxPoint>` → `QVariantList` of `QGeoCoordinate`/`{lat,lon}` and calls into the QML root object (`rootObject()->setProperty(...)` or `QMetaObject::invokeMethod`).
   - Centers/fits the map to the trail's bounding box on load (compute min/max lat/lon in C++, or via `QGeoCoordinate` bounding logic).
4. Wire into `MainWindow`: add the `MapView` widget in a splitter/tab alongside the existing `TrailTableModel` table, update it whenever a new file is opened.
5. Bundle `MapView.qml` via Qt's resource system (`qt_add_qml_module` or a `.qrc`) so it ships with the binary rather than being loaded from a loose file path.

**Verification:** open the sample GPX, confirm the map renders real tiles, centers on the trail, and draws the polyline matching the table's coordinates. Requires network access for tiles.

**Tile provider note:** Qt's OSM plugin fetches a remote provider config from `maps-redirect.qt.io` by default, and several of its map styles (including, at the time of writing, "Street Map") are backed by Thunderforest, which requires a paid API key — without one, tiles render with a repeating "API key required" watermark baked into the image. Fix: disable that remote config (`osm.mapping.providersrepository.disabled: true`) and point `osm.mapping.host` at a free, no-key tile source directly. We use CartoDB's Positron style (`https://basemaps.cartocdn.com/rastertiles/light_all/`) — deliberately minimal/light so the trail polyline stands out, versus the busier default OSM-carto look. Qt's own tile disk cache (`~/Library/Caches/QtLocation`) keys by provider id + z/x/y, not by host, so switching hosts requires clearing that cache to see the change.

## Phase 4 — Elevation/Speed Profile Chart (Qt Charts)

**Goal:** show an elevation-vs-distance line chart for the loaded trail, alongside the existing table and map.

Qt Charts (`Qt6::Charts`) is a Widgets-native chart module (no QML needed, unlike Phase 3), so this is a more self-contained addition than the map was.

1. Add CMake component: `find_package(Qt6 REQUIRED COMPONENTS ... Charts)`; link `Qt6::Charts`.
2. `src/ui/ElevationChart.h/.cpp`: a `QChartView` subclass that owns a `QChart` with:
   - A `QLineSeries` plotting elevation (m, y-axis) against cumulative distance (km, x-axis), computed by walking the points with `Geo::haversineMeters` between consecutive pairs (same running-total approach as `Geo::totalDistanceMeters`, but keeping intermediate values instead of just the final sum).
   - `QValueAxis` for both axes, with reasonable auto-ranging (`axis->applyNiceNumbers()` or manual min/max from the data).
   - A `setTrail(const std::vector<GpxPoint>&)` method mirroring `MapView::setTrail`, called from `MainWindow::loadGpxFile`.
3. Points with `!hasElevation()` (NaN elevation): skip them from the series rather than plotting NaN — if a file has no elevation data at all, show an empty/placeholder chart state instead of a broken line.
4. Wire into `MainWindow`: add the chart as a third pane (e.g., a second `QSplitter` stacked vertically below the existing table+map splitter, or a `QTabWidget` tab — a stacked splitter keeps everything visible at once and fits the "simple trail viewer" scope better than tabs).
5. Stretch within this phase, only if elevation looks solid first: a second series (or secondary y-axis) for speed between consecutive points (`distance / (timestamp[i] - timestamp[i-1])`), skipped entirely for points/files without timestamps (e.g. the original hand-written `sample_trail.gpx` now has synthetic times, but real-world files may not).

**Verification:** open `sample_data/Lunch_Ride.gpx` (real elevation data) and confirm the chart's line shape roughly matches the elevation numbers in the table. Open `sample_data/sample_trail.gpx` too (only 3 points, small elevation range) to confirm the chart doesn't break on a short trail. If time permits, test a synthetic file with no `<ele>` elements to confirm the empty-state path.

## Stretch / later (not in this plan)

- GEOS integration for buffering/intersection once basic viewer is solid.
- Multi-track GPX files, waypoints (`<wpt>`), route (`<rte>`) support beyond `<trk>`.
