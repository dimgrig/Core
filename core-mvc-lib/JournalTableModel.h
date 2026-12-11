#ifndef JOURNALTABLEMODEL_H
#define JOURNALTABLEMODEL_H

#include <QList>
#include <QStringList>
#include <QVariant>

#include <core-journal-lib/JournalTypes.h>
#include <core-journal-lib/JournalDataSource.h>
#include <core-mvc-lib/BaseVirtualTableModel.h>

#include "core-mvc-lib-global.h"

class CORE_MVC_LIB_EXPORT JournalTableModel : public BaseVirtualTableModel {
    Q_OBJECT
public:
    explicit JournalTableModel(QObject* parent = nullptr);

    enum JournalVirtualColumns { JournalVirtualColumnCount = 0 };

    // ── Контракт BaseRemoteTableModel ──
    int baseColumnCount() const override { return 5; }
    int virtualColumnCount() const override { return JournalVirtualColumnCount; }
    QStringList columnHeaders() const override;
    int entityCount() const override;
    QVariant realData(int row, int realColumn, int role) const override;
    QVariant virtualData(int row, int virtualColumn, int role) const override;

    // ── Данные ──
    void setEntries(const QList<JournalEntryDTO>& entries);
    int appendEntries(const QList<JournalEntryDTO>& entries);
    void prependEntries(const QList<JournalEntryDTO>& entries);
    void clearEntries();
    int findRowByEntryId(int entryId) const;

    /// Возвращает запись по индексу строки (для проверки id в контроллере).
    const JournalEntryDTO& entryAt(int row) const;

    // ── Пагинация ( Qt-механизм lazy load ) ──
    bool canFetchMore(const QModelIndex& parent) const override;
    void fetchMore(const QModelIndex& parent) override;

    void setHasMore(bool hasMore);
    bool hasMore() const { return m_hasMore; }
    void setFetching(bool fetching);
    bool isFetching() const { return m_fetching; }

signals:
    /// Представление доскроллило до конца — нужна следующая страница.
    void moreDataRequested();
    void exportAllRequested(JournalDataSource::ExportCallback callback);
private:
    QList<JournalEntryDTO> m_entries;
    bool m_hasMore  = true;
    bool m_fetching = false;   // защита от шторма запросов при async-загрузке
};

#endif // JOURNALTABLEMODEL_H
