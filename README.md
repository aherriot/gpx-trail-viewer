# GPX Trail Viewer

A small desktop app that opens a `.gpx` file — the standard export format from Strava, Garmin, Apple Health/Fitness, Komoot, and pretty much every GPS watch or fitness app — and shows the route on an interactive map, alongside the raw track points and an elevation/speed profile.

![GPX Trail Viewer showing a bike ride along the Ottawa River, with the table, map, and elevation chart all visible](docs/screenshot.jpg)

## Why this project

It's a compact way to touch three different, genuinely useful skills at once:

- **C++**: parsing an XML file by hand with `QXmlStreamReader`, modeling the data as a plain `std::vector<GpxPoint>`, and implementing real geospatial math (the [Haversine formula](https://en.wikipedia.org/wiki/Haversine_formula) for great-circle distance between lat/lon pairs).
- **Qt**: a `QMainWindow` app combining Widgets (table view, menus, dialogs), Qt Location/QML (the interactive map, embedded in a Widgets app via `QQuickWidget`), and Qt Charts (the profile chart) — three different Qt technologies that don't normally get used together, each with its own quirks.
- **Geospatial + real-world data**: because it reads standard GPX, it isn't limited to synthetic test data — export any activity from Strava, Garmin Connect, Apple Health, or a GPS watch and open it directly. Real tracks expose real problems (missing elevation, missing timestamps, noisy GPS data) that a toy dataset never would.

## Features

- **Open any GPX file** (`File > Open`, or `Cmd+O`) and see its track points in a sortable table (`#`, Lat, Lon, Elevation, Time).
- **Interactive map** (OpenStreetMap tiles via Qt Location) with the route drawn as a polyline, auto-fit to the trail's bounding box. Full pan/zoom support: click-drag, trackpad two-finger scroll, pinch-to-zoom, mouse wheel, and on-screen `+`/`−` buttons.
- **Elevation and speed profile**, toggled with a compact tab strip, both plotted against cumulative distance.
- **Status bar** summary: total point count and trail distance (Haversine sum over every consecutive pair).
- Graceful handling of incomplete data — elevation and timestamps are optional per the GPX spec, and the app doesn't break when they're missing (a chart just reports "no data" instead of crashing or misleading you).

## Speed smoothing

Speed isn't in the GPX file — it's derived, per segment, as `distance / time` between consecutive points. That math is very sensitive to GPS noise: a few meters of ordinary position jitter divided by a ~1 second interval can read as *tens* of km/h, and a couple of back-to-back short/noisy intervals can spike into the hundreds. Real fitness-tracker exports hit this constantly.

The chart handles it in two steps, applied before anything gets plotted:

1. **Reject implausible samples.** Segments under 1 second are dropped outright (too short an interval for the distance measurement to mean anything), and anything still reading above 120 km/h — clearly not human-powered speed for a hike/run/ride — is discarded as noise rather than smoothed.
2. **Smooth the rest.** The surviving samples go through a 5-point centered moving average, which knocks down the remaining small-scale jitter without flattening real speed changes (accelerating into a descent, slowing for a corner, etc).

The elevation chart doesn't need this treatment — elevation readings are direct measurements, not divided differences, so they're far less noise-amplified.

## Building

Requires [Homebrew](https://brew.sh) Qt 6 and CMake (no Qt Creator needed):

```
brew install qt cmake
cmake -B build -DCMAKE_PREFIX_PATH=$(brew --prefix qt)
cmake --build build
./build/qt-tracker
```

## Testing

```
cd build && ctest --output-on-failure
```

Unit tests cover GPX parsing (valid files, missing files, malformed XML, missing track points, optional elevation/timestamp) and the Haversine distance math.

## Project structure

```
src/gpx/    GpxPoint, GpxParser (QXmlStreamReader), Geo (Haversine) — no Qt GUI dependency
src/ui/     MainWindow, TrailTableModel, MapView (Qt Location/QML), ProfileChart (Qt Charts)
resources/  MapView.qml, bundled into the binary via qml.qrc
tests/      Qt Test unit tests for the gpx/ layer
sample_data/  A small synthetic trail plus a real ride, for manual testing
```

See [`PLAN.md`](PLAN.md) for how this was built in phases (data layer → table UI → map → charts) and the commit history for the story behind each one — notably a detour into why the map defaulted to a paid, API-key-gated tile provider, and why Qt6's `Map` type needed pan/zoom wired up by hand.

## Map tiles

Tiles are [CartoDB Positron](https://carto.com/basemaps), chosen deliberately for its minimal, light styling so the trail polyline stands out — attribution (`© CARTO, © OpenStreetMap contributors`) is shown in the map's bottom-right corner.
