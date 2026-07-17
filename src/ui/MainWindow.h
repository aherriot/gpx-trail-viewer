#pragma once

#include <QMainWindow>

class QTableView;
class TrailTableModel;
class MapView;
class ElevationChart;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void openFile();

private:
    void loadGpxFile(const QString &filePath);

    TrailTableModel *m_model;
    QTableView *m_tableView;
    MapView *m_mapView;
    ElevationChart *m_elevationChart;
};
