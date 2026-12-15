#include "CalibrationRangesTableModel.h"

#include <QDate>
#include <core-utils-lib/functions.h>

CalibrationRangesTableModel::CalibrationRangesTableModel(QObject* parent)
    : BaseVirtualTableModel(parent)
{
    m_isEditable = true;
}

QVariant CalibrationRangesTableModel::realData(int row, int realColumn, int role) const
{
    if (role != Qt::DisplayRole && role != Qt::EditRole)
        return QVariant();
    if (row < 0 || row >= static_cast<int>(m_ranges.size()))
        return QVariant();

    const auto& r = m_ranges.at(row);
    switch (realColumn) {
    case CalRangeIdColumn:       return r.id;
    case CalRangeOwnerIdColumn:  return r.ownerId;
    case CalRangeDateColumn:     return r.date;
    case CalRangeMinColumn:      return r.min;
    case CalRangeMaxColumn:      return r.max;
    case CalRangeCommentColumn:  return r.comment;
    case CalRangePolynomColumn:  return r.polynom;
    default:                     return QVariant();
    }
}

QVariant CalibrationRangesTableModel::virtualData(int row, int virtualColumn, int role) const
{
    if (role != Qt::DisplayRole && role != Qt::EditRole)
        return QVariant();
    if (row < 0 || row >= static_cast<int>(m_ranges.size()))
        return QVariant();

    const int id = m_ranges.at(row).id;
    const auto it = m_virtualCache.constFind(id);
    if (it == m_virtualCache.constEnd())
        return QVariant();

    switch (virtualColumn) {
    case 0: return it->rawValue;        // CalRangeRawValueColumn - CalRangeBaseColumnCount
    case 1: return it->calibratedValue; // CalRangeCalibratedValueColumn - CalRangeBaseColumnCount
    default: return QVariant();
    }
}

bool CalibrationRangesTableModel::setData(const QModelIndex& index, const QVariant& value, int role)
{
    if (!index.isValid() || (role != Qt::EditRole && role != Qt::DisplayRole))
        return false;

    const int row = index.row();
    const int col = index.column();
    if (row < 0 || row >= static_cast<int>(m_ranges.size()) || isVirtualColumn(col))
        return false;

    auto& r = m_ranges[row];
    bool changed = false;

    switch (col) {
    case CalRangeIdColumn:
        if (r.id != value.toInt()) { r.id = value.toInt(); rebuildIndex(); changed = true; }
        break;
    case CalRangeOwnerIdColumn:
        if (r.ownerId != value.toString()) { r.ownerId = value.toString(); changed = true; }
        break;
    case CalRangeDateColumn:
        if (r.date != value.toString()) { r.date = value.toString(); changed = true; }
        break;
    case CalRangeMinColumn:
        if (!qFuzzyCompare(r.min + 1.0, value.toDouble() + 1.0)) { r.min = value.toDouble(); changed = true; }
        break;
    case CalRangeMaxColumn:
        if (!qFuzzyCompare(r.max + 1.0, value.toDouble() + 1.0)) { r.max = value.toDouble(); changed = true; }
        break;
    case CalRangeCommentColumn:
        if (r.comment != value.toString()) { r.comment = value.toString(); changed = true; }
        break;
    case CalRangePolynomColumn:
        if (r.polynom != value.toString()) { r.polynom = value.toString(); changed = true; }
        break;
    default:
        return false;
    }

    if (changed) {
        set_modified(true);
        emit dataChanged(index, index, {role});
        emit rangesChanged();
    }
    return changed;
}

bool CalibrationRangesTableModel::insertRows(int row, int count, const QModelIndex& parent)
{
    if (count <= 0 || row < 0 || row > static_cast<int>(m_ranges.size()))
        return false;

    beginInsertRows(parent, row, row + count - 1);
    for (int i = 0; i < count; ++i) {
        CalibrationRange r;
        r.id   = m_nextTempId--;
        r.date = QDate::currentDate().toString(QStringLiteral("dd.MM.yyyy"));
        m_ranges.insert(row + i, r);
    }
    rebuildIndex();
    endInsertRows();

    set_modified(true);
    emit rangesChanged();
    return true;
}

bool CalibrationRangesTableModel::removeRows(int row, int count, const QModelIndex& parent)
{
    if (count <= 0 || row < 0 || row + count > static_cast<int>(m_ranges.size()))
        return false;

    beginRemoveRows(parent, row, row + count - 1);
    for (int i = 0; i < count; ++i) {
        m_virtualCache.remove(m_ranges.at(row).id);
        m_ranges.removeAt(row);
    }
    rebuildIndex();
    endRemoveRows();

    set_modified(true);
    emit rangesChanged();
    return true;
}

void CalibrationRangesTableModel::rebuildIndex()
{
    QList<int> ids;
    ids.reserve(static_cast<int>(m_ranges.size()));
    for (const auto& r : m_ranges) {
        ids.append(r.id);
    }
    rebuildIdIndex(ids);
}

void CalibrationRangesTableModel::setRanges(const QList<CalibrationRange>& ranges)
{
    beginResetModel();
    m_ranges = ranges;
    rebuildIndex();
    endResetModel();
    set_modified(false);
    emit rangesChanged();
}

void CalibrationRangesTableModel::updateLiveValueByOwnerId(const QString& ownerId, double rawValue)
{
    if (ownerId.isEmpty()) return;

    for (const auto& r : m_ranges) {
        if (r.ownerId != ownerId) continue;

        auto& cache = m_virtualCache[r.id];
        cache.rawValue = static_cast<float>(rawValue);

        if (!r.polynom.trimmed().isEmpty()) {
            double cal = rawValue;
            calculate(cal, r.polynom);
            cache.calibratedValue = static_cast<float>(cal);
        } else {
            cache.calibratedValue = static_cast<float>(rawValue);
        }

        emitVirtualDataChanged(r.id, CalRangeRawValueColumn);
        emitVirtualDataChanged(r.id, CalRangeCalibratedValueColumn);
    }
}

void CalibrationRangesTableModel::updateVirtualData(int row, const QVariant& value)
{
    if (row < 0 || row >= static_cast<int>(m_ranges.size()))
        return;

    const auto& r = m_ranges.at(row);
    const double rawValue = value.toDouble();

    auto& cache = m_virtualCache[r.id];
    cache.rawValue = static_cast<float>(rawValue);

    if (!r.polynom.trimmed().isEmpty()) {
        double cal = rawValue;
        calculate(cal, r.polynom);
        cache.calibratedValue = static_cast<float>(cal);
    } else {
        cache.calibratedValue = static_cast<float>(rawValue);
    }

    emitVirtualDataChanged(r.id, CalRangeRawValueColumn);
    emitVirtualDataChanged(r.id, CalRangeCalibratedValueColumn);
}
