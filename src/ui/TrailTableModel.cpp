#include "TrailTableModel.h"

TrailTableModel::TrailTableModel(QObject *parent)
    : QAbstractTableModel(parent)
{
}

void TrailTableModel::setPoints(std::vector<GpxPoint> points)
{
    beginResetModel();
    m_points = std::move(points);
    endResetModel();
}

int TrailTableModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid())
        return 0;
    return static_cast<int>(m_points.size());
}

int TrailTableModel::columnCount(const QModelIndex &parent) const
{
    if (parent.isValid())
        return 0;
    return ColumnCount;
}

QVariant TrailTableModel::data(const QModelIndex &index, int role) const
{
    if (role != Qt::DisplayRole || !index.isValid())
        return {};

    const GpxPoint &point = m_points.at(static_cast<std::size_t>(index.row()));

    switch (index.column())
    {
    case IndexColumn:
        return index.row() + 1;
    case LatColumn:
        return QString::number(point.lat, 'f', 6);
    case LonColumn:
        return QString::number(point.lon, 'f', 6);
    case ElevationColumn:
        return point.hasElevation() ? QString::number(point.elevation, 'f', 1) : QStringLiteral("—");
    case TimeColumn:
        return point.hasTimestamp() ? point.timestamp.toString(Qt::ISODate) : QStringLiteral("—");
    default:
        return {};
    }
}

QVariant TrailTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (role != Qt::DisplayRole || orientation != Qt::Horizontal)
        return QAbstractTableModel::headerData(section, orientation, role);

    switch (section)
    {
    case IndexColumn:
        return QStringLiteral("#");
    case LatColumn:
        return QStringLiteral("Lat");
    case LonColumn:
        return QStringLiteral("Lon");
    case ElevationColumn:
        return QStringLiteral("Elevation (m)");
    case TimeColumn:
        return QStringLiteral("Time");
    default:
        return {};
    }
}
