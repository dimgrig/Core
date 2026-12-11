#include "JournalTableModel.h"

#include <QDateTime>

#include <core-lib/CoreConfig.h>
#include <core-lib/Logger.h>

JournalTableModel::JournalTableModel(QObject* parent)
    : BaseVirtualTableModel(parent)
{
}

QStringList JournalTableModel::columnHeaders() const {
    return JournalColumnHeaders;   // тот же источник, что у host JournalTableModel
}

int JournalTableModel::entityCount() const {
    return static_cast<int>(m_entries.size());
}

QVariant JournalTableModel::realData(int row, int realColumn, int role) const {
    if (role != Qt::DisplayRole && role != Qt::EditRole) return QVariant();
    if (row < 0 || row >= static_cast<int>(m_entries.size())) return QVariant();

    const auto& e = m_entries.at(row);
    switch (realColumn) {
    case 0:                                   // JOURNAL_ID
        return e.id;
    case 1:                                   // JOURNAL_TIMESTAMP
        // EditRole — сырое число: DateTimeUTCDelegate::setEditorData читает toLongLong()
        if (role == Qt::EditRole) return e.timestamp;
        return QDateTime::fromSecsSinceEpoch(e.timestamp)
            .toString(DATE_TIME_FORMAT_WITHOUT_MS);
    case 2:                                   // JOURNAL_LEVEL
        // EditRole — int: LogLevelDelegate::paint читает toInt()
        if (role == Qt::EditRole) return e.level;
        return logLevelToString(static_cast<LOG_LEV>(e.level));
    case 3:                                   // JOURNAL_CATEGORY
        return e.category;
    case 4:                                   // JOURNAL_MESSAGE
        return e.message;
    default:
        return QVariant();
    }
}

QVariant JournalTableModel::virtualData(int row, int virtualColumn, int role) const {
    Q_UNUSED(row); Q_UNUSED(virtualColumn); Q_UNUSED(role);
    return QVariant();
}

void JournalTableModel::setEntries(const QList<JournalEntryDTO>& entries) {
    beginResetModel();
    m_entries = entries;
    QList<int> ids;
    ids.reserve(static_cast<int>(m_entries.size()));
    for (const auto& e : m_entries) ids.append(e.id);
    rebuildIdIndex(ids);
    endResetModel();
}

int JournalTableModel::appendEntries(const QList<JournalEntryDTO>& entries)
{
    if (entries.isEmpty())
        return 0;

    QList<JournalEntryDTO> uniqueEntries;
    uniqueEntries.reserve(entries.size());
    for (const auto& e : entries) {
        if (findRowById(e.id) < 0) {
            uniqueEntries.append(e);
        }
    }

    if (uniqueEntries.isEmpty())
        return 0;

    const int first = static_cast<int>(m_entries.size());
    const int last  = first + static_cast<int>(uniqueEntries.size()) - 1;
    beginInsertRows(QModelIndex(), first, last);
    m_entries.append(uniqueEntries);
    QList<int> ids;
    ids.reserve(static_cast<int>(m_entries.size()));
    for (const auto& e : m_entries) ids.append(e.id);
    rebuildIdIndex(ids);
    endInsertRows();

    return static_cast<int>(uniqueEntries.size());
}
void JournalTableModel::prependEntries(const QList<JournalEntryDTO>& entries)
{
    if (entries.isEmpty())
        return;

    for (const auto& entry : entries) {
        if (findRowById(entry.id) >= 0)
            continue;

        // Находим позицию вставки так, чтобы сохранялся порядок id по убыванию
        int insertPos = 0;
        while (insertPos < m_entries.size() && m_entries.at(insertPos).id > entry.id) {
            ++insertPos;
        }

        beginInsertRows(QModelIndex(), insertPos, insertPos);
        m_entries.insert(insertPos, entry);

        QList<int> ids;
        ids.reserve(static_cast<int>(m_entries.size()));
        for (const auto& e : m_entries) ids.append(e.id);
        rebuildIdIndex(ids);
        endInsertRows();
    }
}

void JournalTableModel::clearEntries() {
    beginResetModel();
    m_entries.clear();
    rebuildIdIndex(QList<int>{});
    endResetModel();
}

int JournalTableModel::findRowByEntryId(int entryId) const {
    return findRowById(entryId);
}

const JournalEntryDTO& JournalTableModel::entryAt(int row) const {
    static const JournalEntryDTO empty;
    if (row < 0 || row >= m_entries.size()) return empty;
    return m_entries.at(row);
}

bool JournalTableModel::canFetchMore(const QModelIndex& parent) const {
    if (parent.isValid()) return false;
    return m_hasMore && !m_fetching;
}

void JournalTableModel::fetchMore(const QModelIndex& parent) {
    if (!canFetchMore(parent)) return;
    m_fetching = true;              // снимаем контроллером после прихода данных
    emit moreDataRequested();
}

void JournalTableModel::setHasMore(bool hasMore) {
    m_hasMore = hasMore;
}

void JournalTableModel::setFetching(bool fetching) {
    m_fetching = fetching;
}
