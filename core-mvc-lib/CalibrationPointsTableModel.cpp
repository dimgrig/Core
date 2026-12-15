#include "CalibrationPointsTableModel.h"

#include <cmath>

CalibrationPointsTableModel::CalibrationPointsTableModel(QObject* parent)
    : BaseVirtualTableModel(parent)
{
    m_isEditable = true;
}

QVariant CalibrationPointsTableModel::realData(int row, int realColumn, int role) const
{
    if (role != Qt::DisplayRole && role != Qt::EditRole)
        return QVariant();
    if (row < 0 || row >= static_cast<int>(m_points.size()))
        return QVariant();

    const auto& p = m_points.at(row);
    switch (realColumn) {
    case CalPointIdColumn:            return p.id;
    case CalPointMainIdColumn:        return p.mainId;
    case CalPointYColumn:             return p.y;
    case CalPointXColumn:             return p.x;
    case CalPointSkoColumn:           return p.sko;
    case CalPointSkoPercentageColumn: return p.skoPercentage;
    case CalPointEnableColumn:        return p.enable;
    case CalPointCommentColumn:       return p.comment;
    default:                          return QVariant();
    }
}

QVariant CalibrationPointsTableModel::virtualData(int row, int virtualColumn, int role) const
{
    Q_UNUSED(row);
    Q_UNUSED(virtualColumn);
    Q_UNUSED(role);
    return QVariant();
}

bool CalibrationPointsTableModel::setData(const QModelIndex& index, const QVariant& value, int role)
{
    if (!index.isValid() || (role != Qt::EditRole && role != Qt::DisplayRole))
        return false;

    const int row = index.row();
    const int col = index.column();
    if (row < 0 || row >= static_cast<int>(m_points.size()))
        return false;

    auto& p = m_points[row];
    bool changed = false;

    switch (col) {
    case CalPointIdColumn:
        if (p.id != value.toInt()) { p.id = value.toInt(); rebuildIndex(); changed = true; }
        break;
    case CalPointMainIdColumn:
        if (p.mainId != value.toLongLong()) { p.mainId = value.toLongLong(); changed = true; }
        break;
    case CalPointYColumn:
        if (!qFuzzyCompare(p.y + 1.0, value.toDouble() + 1.0)) { p.y = value.toDouble(); changed = true; }
        break;
    case CalPointXColumn:
        if (!qFuzzyCompare(p.x + 1.0, value.toDouble() + 1.0)) { p.x = value.toDouble(); changed = true; }
        break;
    case CalPointSkoColumn:
        if (!qFuzzyCompare(p.sko + 1.0, value.toDouble() + 1.0)) { p.sko = value.toDouble(); changed = true; }
        break;
    case CalPointSkoPercentageColumn:
        if (!qFuzzyCompare(p.skoPercentage + 1.0, value.toDouble() + 1.0)) { p.skoPercentage = value.toDouble(); changed = true; }
        break;
    case CalPointEnableColumn:
        if (p.enable != value.toBool()) { p.enable = value.toBool(); changed = true; }
        break;
    case CalPointCommentColumn:
        if (p.comment != value.toString()) { p.comment = value.toString(); changed = true; }
        break;
    default:
        return false;
    }

    if (changed) {
        set_modified(true);
        emit dataChanged(index, index, {role});
        emit pointsChanged();
    }
    return changed;
}

bool CalibrationPointsTableModel::insertRows(int row, int count, const QModelIndex& parent)
{
    if (count <= 0 || row < 0 || row > static_cast<int>(m_points.size()))
        return false;

    beginInsertRows(parent, row, row + count - 1);
    for (int i = 0; i < count; ++i) {
        CalibrationPoint pt;
        pt.id     = m_nextTempId--;
        pt.enable = true;
        m_points.insert(row + i, pt);
    }
    rebuildIndex();
    endInsertRows();

    set_modified(true);
    emit pointsChanged();
    return true;
}

bool CalibrationPointsTableModel::removeRows(int row, int count, const QModelIndex& parent)
{
    if (count <= 0 || row < 0 || row + count > static_cast<int>(m_points.size()))
        return false;

    beginRemoveRows(parent, row, row + count - 1);
    for (int i = 0; i < count; ++i) {
        m_points.removeAt(row);
    }
    rebuildIndex();
    endRemoveRows();

    set_modified(true);
    emit pointsChanged();
    return true;
}

void CalibrationPointsTableModel::rebuildIndex()
{
    QList<int> ids;
    ids.reserve(static_cast<int>(m_points.size()));
    for (const auto& p : m_points) {
        ids.append(p.id);
    }
    rebuildIdIndex(ids);
}

void CalibrationPointsTableModel::setPoints(const QList<CalibrationPoint>& points)
{
    beginResetModel();
    m_points = points;
    rebuildIndex();
    endResetModel();
    set_modified(false);
    emit pointsChanged();
}

void CalibrationPointsTableModel::recalculateSko(const std::vector<double>& polynom)
{
    if (polynom.empty() || m_points.isEmpty())
        return;

    for (int row = 0; row < static_cast<int>(m_points.size()); ++row) {
        auto& p = m_points[row];
        double yCalc = 0.0;
        for (size_t j = 0; j < polynom.size(); ++j) {
            yCalc += std::pow(p.x, static_cast<double>(j)) * polynom[j];
        }
        p.sko = std::abs(p.y - yCalc);
        p.skoPercentage = (std::abs(p.y) > 1e-12) ? (p.sko / std::abs(p.y)) * 100.0 : 0.0;
    }

    emit dataChanged(index(0, CalPointSkoColumn),
                     index(static_cast<int>(m_points.size()) - 1, CalPointSkoPercentageColumn),
                     {Qt::DisplayRole, Qt::EditRole});
    emit pointsChanged();
}
