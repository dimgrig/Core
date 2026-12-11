#include "LocalJournalDataSource.h"

#include <QFileInfo>
#include <QMetaObject>

#include <core-lib/CoreConfig.h>

#include "Journal.h"

LocalJournalDataSource::LocalJournalDataSource(Journal* journal, QObject* parent)
    : JournalDataSource(parent)
    , m_journal(journal)
{
    if (m_journal) {
        connect(m_journal, &Journal::entryAdded, this, [this](const JournalEntryDTO& entry) {
            if (entry.id > m_lastKnownId) {
                m_lastKnownId = entry.id;
            }
            emit entryPushed(entry);
        }, Qt::QueuedConnection);
    }

    const QString dbPath  = CoreConfig::databaseFile();
    const QString walPath = dbPath + QStringLiteral("-wal");
    const QString dirPath = QFileInfo(dbPath).absolutePath();

    if (QFileInfo::exists(dbPath))  m_watcher.addPath(dbPath);
    if (QFileInfo::exists(walPath)) m_watcher.addPath(walPath);
    if (QFileInfo::exists(dirPath)) m_watcher.addPath(dirPath);

    m_debounceTimer.setSingleShot(true);
    m_debounceTimer.setInterval(250);
    connect(&m_debounceTimer, &QTimer::timeout, this, &LocalJournalDataSource::checkExternalEntries);

    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, &LocalJournalDataSource::onDatabaseFileChanged);
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, &LocalJournalDataSource::onDatabaseFileChanged);
}

void LocalJournalDataSource::fetchJournal(int limit, int offset, const JournalFilter& filter) {
    if (!m_journal) {
        QMetaObject::invokeMethod(this, [this]() {
            emit entriesReceived({}, 0);
        }, Qt::QueuedConnection);
        return;
    }

    int total = -1;
    const auto entries = m_journal->fetchEntries(limit, offset, filter, &total);

    if (!entries.isEmpty() && entries.first().id > m_lastKnownId) {
        m_lastKnownId = entries.first().id;
    }

    QMetaObject::invokeMethod(this, [this, entries, total]() {
        emit entriesReceived(entries, total);
    }, Qt::QueuedConnection);
}

void LocalJournalDataSource::fetchCategories() {
    if (!m_journal) {
        QMetaObject::invokeMethod(this, [this]() {
            emit categoriesReceived({});
        }, Qt::QueuedConnection);
        return;
    }

    const auto categories = m_journal->fetchCategories();

    QMetaObject::invokeMethod(this, [this, categories]() {
        emit categoriesReceived(categories);
    }, Qt::QueuedConnection);
}

void LocalJournalDataSource::fetchAllForExport(const JournalFilter& filter, ExportCallback callback)
{
    if (!callback) return;

    if (!m_journal) { // замените на ваше имя поля (например, _journal или DataBase)
        callback({}, QStringLiteral("База данных журнала недоступна"));
        return;
    }

    // Вызываем метод выборки из SQLite с большим лимитом (например, 100 000 записей)
    // Адаптируйте вызов под сигнатуру вашего метода чтения в LocalJournalDataSource::fetchJournal
    int total = 0;
    const QList<JournalEntryDTO> entries = m_journal->fetchEntries(100000, 0, filter, &total);
    callback(entries, QString());
}

void LocalJournalDataSource::onDatabaseFileChanged() {
    const QString dbPath  = CoreConfig::databaseFile();
    const QString walPath = dbPath + QStringLiteral("-wal");
    if (QFileInfo::exists(dbPath) && !m_watcher.files().contains(dbPath))
        m_watcher.addPath(dbPath);
    if (QFileInfo::exists(walPath) && !m_watcher.files().contains(walPath))
        m_watcher.addPath(walPath);

    if (!m_debounceTimer.isActive()) {
        m_debounceTimer.start();
    }
}

void LocalJournalDataSource::checkExternalEntries() {
    if (!m_journal || m_lastKnownId <= 0)
        return;

    const auto newEntries = m_journal->fetchEntriesAfterId(m_lastKnownId);
    for (const auto& entry : newEntries) {
        if (entry.id > m_lastKnownId) {
            m_lastKnownId = entry.id;
            emit entryPushed(entry);
        }
    }
}
