#ifndef LOCALJOURNALDATASOURCE_H
#define LOCALJOURNALDATASOURCE_H

#include <QFileSystemWatcher>
#include <QTimer>

#include "JournalDataSource.h"
#include "core-journal-lib-global.h"

class Journal;

class CORE_JOURNAL_LIB_EXPORT LocalJournalDataSource : public JournalDataSource {
    Q_OBJECT
public:
    explicit LocalJournalDataSource(Journal* journal, QObject* parent = nullptr);

    void fetchJournal(int limit, int offset, const JournalFilter& filter = {}) override;
    void fetchCategories() override;

    void fetchAllForExport(const JournalFilter& filter, ExportCallback callback) override;
private slots:
    void onDatabaseFileChanged();
    void checkExternalEntries();

private:
    Journal*           m_journal = nullptr;
    QFileSystemWatcher m_watcher;
    QTimer             m_debounceTimer;
    int                m_lastKnownId = 0;
};

#endif // LOCALJOURNALDATASOURCE_H
