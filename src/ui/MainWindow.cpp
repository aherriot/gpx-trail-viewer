#include "MainWindow.h"

#include <QAction>
#include <QFileDialog>
#include <QHeaderView>
#include <QMenuBar>
#include <QMessageBox>
#include <QSplitter>
#include <QStatusBar>
#include <QTableView>

#include "ElevationChart.h"
#include "Geo.h"
#include "GpxParser.h"
#include "MapView.h"
#include "TrailTableModel.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_model(new TrailTableModel(this))
    , m_tableView(new QTableView(this))
    , m_mapView(new MapView(this))
    , m_elevationChart(new ElevationChart(this))
{
    setWindowTitle(QStringLiteral("GPX Trail Viewer"));
    resize(1100, 750);

    m_tableView->setModel(m_model);
    m_tableView->horizontalHeader()->setStretchLastSection(true);

    m_mapView->setMinimumWidth(200);

    auto *topSplitter = new QSplitter(this);
    topSplitter->addWidget(m_tableView);
    topSplitter->addWidget(m_mapView);
    topSplitter->setStretchFactor(0, 1);
    topSplitter->setStretchFactor(1, 2);
    topSplitter->setSizes({400, 700});

    m_elevationChart->setMinimumHeight(150);

    auto *mainSplitter = new QSplitter(Qt::Vertical, this);
    mainSplitter->addWidget(topSplitter);
    mainSplitter->addWidget(m_elevationChart);
    mainSplitter->setStretchFactor(0, 3);
    mainSplitter->setStretchFactor(1, 1);
    mainSplitter->setSizes({500, 200});
    setCentralWidget(mainSplitter);

    QAction *openAction = menuBar()->addMenu(QStringLiteral("&File"))->addAction(QStringLiteral("&Open..."));
    openAction->setShortcut(QKeySequence::Open);
    connect(openAction, &QAction::triggered, this, &MainWindow::openFile);

    statusBar()->showMessage(QStringLiteral("Open a .gpx file to begin"));
}

void MainWindow::openFile()
{
    const QString filePath = QFileDialog::getOpenFileName(
        this, QStringLiteral("Open GPX File"), QString(), QStringLiteral("GPX Files (*.gpx)"));

    if (!filePath.isEmpty())
        loadGpxFile(filePath);
}

void MainWindow::loadGpxFile(const QString &filePath)
{
    QString error;
    std::vector<GpxPoint> points = GpxParser::parse(filePath, &error);

    if (!error.isEmpty())
    {
        QMessageBox::warning(this, QStringLiteral("Failed to load GPX file"), error);
        return;
    }

    const double distanceMeters = Geo::totalDistanceMeters(points);
    m_mapView->setTrail(points);
    m_elevationChart->setTrail(points);
    m_model->setPoints(std::move(points));

    statusBar()->showMessage(QStringLiteral("%1 points, %2 km")
                                  .arg(m_model->rowCount())
                                  .arg(distanceMeters / 1000.0, 0, 'f', 2));
}
