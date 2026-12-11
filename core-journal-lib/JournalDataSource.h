#ifndef CORE_JOURNAL_DATA_SOURCE_H
#define CORE_JOURNAL_DATA_SOURCE_H

#include <QObject>
#include <QList>

#include <functional>

#include "JournalTypes.h"
#include "core-journal-lib-global.h"

class CORE_JOURNAL_LIB_EXPORT JournalDataSource : public QObject {
    Q_OBJECT
public:
    explicit JournalDataSource(QObject* parent = nullptr) : QObject(parent) {}
    ~JournalDataSource() override = default;

    virtual void fetchJournal(int limit, int offset, const JournalFilter& filter = {}) = 0;
    virtual void fetchCategories() = 0;

    using ExportCallback = std::function<void(const QList<JournalEntryDTO>& entries, const QString& error)>;

    virtual void fetchAllForExport(const JournalFilter& filter, ExportCallback callback)
    {
        Q_UNUSED(filter);
        if (callback) {
            callback({}, QStringLiteral("fetchAllForExport not implemented"));
        }
    }

signals:
    void entriesReceived(const QList<JournalEntryDTO>& entries, int total);
    void categoriesReceived(const QList<JournalCategoryDTO>& categories);
    void entryPushed(const JournalEntryDTO& entry);
    void errorOccurred(const QString& error);
    void connected();
};

#endif // CORE_JOURNAL_DATA_SOURCE_H
