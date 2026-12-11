#ifndef JOURNAL_H
#define JOURNAL_H

#include <QObject>
#include <QSqlDatabase>
#include <QMutex>
#include <QString>
#include <QSet>
#include <QList>

#include <core-journal-lib/JournalBase.h>
#include "JournalTypes.h"

#include "core-journal-lib-global.h"

class CORE_JOURNAL_LIB_EXPORT Journal : public QObject, public JournalBase {
    Q_OBJECT
public:
    explicit Journal(QObject* parent = nullptr);
    ~Journal() override;

    /// Постраничное чтение записей из SQLite (вызывается из LocalJournalDataSource)
    QList<JournalEntryDTO> fetchEntries(int limit, int offset,
                                        const JournalFilter& filter = {},
                                        int* totalCount = nullptr);
    QList<JournalCategoryDTO> fetchCategories();

    /// Возвращает все записи с id > afterId (в порядке возрастания id)
    QList<JournalEntryDTO> fetchEntriesAfterId(int afterId);

signals:
    /// Испускается после успешной записи в БД (может прийти из любого потока)
    void entryAdded(const JournalEntryDTO& entry);

protected:
    CategoryId insertCategory(const QString& name) override;
    void insertLogEntry(const QDateTime& timestamp, LOG_LEV level,
                        CategoryId categoryId, const QString& message) override;
    void loadCategoriesFromModel() override;

private:
    /// Потокобезопасное per-thread соединение с SQLite
    QSqlDatabase threadDb();

    QSet<QString> m_connectionNames;
    QMutex m_mutex;     // защита операций с БД
    JournalSchema m_schema;
};

#endif // JOURNAL_H
