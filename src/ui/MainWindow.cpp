#include "MainWindow.h"

#include <QAction>
#include <QFileDialog>
#include <QHeaderView>
#include <QMenuBar>
#include <QMessageBox>
#include <QSplitter>
#include <QStatusBar>
#include <QTableView>

#include "Geo.h"
#include "GpxParser.h"
#include "MapView.h"
#include "TrailTableModel.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_model(new TrailTableModel(this))
    , m_tableView(new QTableView(this))
    , m_mapView(new MapView(this))
{
    setWindowTitle(QStringLiteral("GPX Trail Viewer"));
    resize(1100, 600);

    m_tableView->setModel(m_model);
    m_tableView->horizontalHeader()->setStretchLastSection(true);

    m_mapView->setMinimumWidth(200);

    auto *splitter = new QSplitter(this);
    splitter->addWidget(m_tableView);
    splitter->addWidget(m_mapView);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 2);
    splitter->setSizes({400, 700});
    setCentralWidget(splitter);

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
    m_model->setPoints(std::move(points));

    statusBar()->showMessage(QStringLiteral("%1 points, %2 km")
                                  .arg(m_model->rowCount())
                                  .arg(distanceMeters / 1000.0, 0, 'f', 2));
}
