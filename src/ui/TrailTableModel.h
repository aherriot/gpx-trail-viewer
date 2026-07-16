#pragma once

#include <vector>

#include <QAbstractTableModel>

#include "GpxPoint.h"

class TrailTableModel : public QAbstractTableModel
{
    Q_OBJECT

public:
    enum Column
    {
        IndexColumn = 0,
        LatColumn,
        LonColumn,
        ElevationColumn,
        TimeColumn,
        ColumnCount
    };

    explicit TrailTableModel(QObject *parent = nullptr);

    void setPoints(std::vector<GpxPoint> points);
    const std::vector<GpxPoint> &points() const { return m_points; }

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

private:
    std::vector<GpxPoint> m_points;
};
