#include <core-mvc-lib/BaseVirtualTableModel.h>

BaseVirtualTableModel::BaseVirtualTableModel(QObject* parent)
    : QAbstractTableModel(parent)
{
}

int BaseVirtualTableModel::rowCount(const QModelIndex& parent) const {
    if (parent.isValid()) return 0;
    return entityCount();
}

int BaseVirtualTableModel::columnCount(const QModelIndex& parent) const {
    if (parent.isValid()) return 0;
    return baseColumnCount() + virtualColumnCount();
}

QVariant BaseVirtualTableModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid()) return QVariant();

    const int row = index.row();
    const int col = index.column();

    if (row < 0 || row >= entityCount()) return QVariant();
    if (col < 0 || col >= columnCount())  return QVariant();

    if (isVirtualColumn(col)) {
        return virtualData(row, virtualColumnIndex(col), role);
    }
    return realData(row, col, role);
}

QVariant BaseVirtualTableModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (orientation == Qt::Horizontal && role == Qt::DisplayRole) {
        const QStringList headers = columnHeaders();
        if (section >= 0 && section < static_cast<int>(headers.size())) {
            return headers.at(section);
        }
    }
    return QAbstractTableModel::headerData(section, orientation, role);
}

Qt::ItemFlags BaseVirtualTableModel::flags(const QModelIndex& index) const {
    if (!index.isValid()) return Qt::NoItemFlags;

    Qt::ItemFlags defaultFlags = QAbstractTableModel::flags(index);

    if (isVirtualColumn(index.column()) || !m_isEditable) {
        return (defaultFlags & ~Qt::ItemIsEditable) | Qt::ItemIsSelectable | Qt::ItemIsEnabled;
    }
    return defaultFlags | Qt::ItemIsEditable;
}


void BaseVirtualTableModel::set_modified(bool modified)
{
    if (m_isModified != modified) {
        m_isModified = modified;
        emit this->modified(m_isModified);
    }
}

bool BaseVirtualTableModel::isVirtualColumn(int column) const {
    const int base = baseColumnCount();
    return column >= base && column < base + virtualColumnCount();
}

int BaseVirtualTableModel::virtualColumnIndex(int column) const {
    return isVirtualColumn(column) ? column - baseColumnCount() : -1;
}

int BaseVirtualTableModel::virtualColumnAbsoluteIndex(int virtualColumn) const {
    if (virtualColumn < 0 || virtualColumn >= virtualColumnCount()) return -1;
    return baseColumnCount() + virtualColumn;
}

int BaseVirtualTableModel::findRowById(int entityId) const {
    return m_idToRow.value(entityId, -1);
}

void BaseVirtualTableModel::rebuildIdIndex(const QList<int>& orderedIds) {
    m_idToRow.clear();
    m_idToRow.reserve(orderedIds.size());
    for (int i = 0; i < static_cast<int>(orderedIds.size()); ++i) {
        m_idToRow.insert(orderedIds.at(i), i);
    }
}

void BaseVirtualTableModel::clearIdIndex() {
    m_idToRow.clear();
}

void BaseVirtualTableModel::emitVirtualDataChanged(int entityId, int virtualColumn) {
    const int row = findRowById(entityId);
    if (row < 0) return;

    const int col = virtualColumnAbsoluteIndex(virtualColumn);
    if (col < 0) return;

    const QModelIndex idx = index(row, col);
    emit dataChanged(idx, idx);
}
