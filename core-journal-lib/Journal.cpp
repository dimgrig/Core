#include "Journal.h"

#include <QPointer>
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QThread>

#include <core-lib/CoreConfig.h>
#include <core-lib/Logger.h>
#include <core-journal-lib/Categories.h>
#include <core-journal-lib/JournalDataSource.h>

Journal::Journal(QObject* parent)
    : QObject(parent)
    , JournalBase()
{
    this->loadCategoriesFromModel();
    m_generalCat = registerCategory(Category::General);
}

Journal::~Journal() {
    QMutexLocker locker(&m_mutex);
    for (const QString& connName : std::as_const(m_connectionNames)) {
        if (QSqlDatabase::contains(connName)) {
            QSqlDatabase db = QSqlDatabase::database(connName, false);
            if (db.isOpen()) {
                db.close();
            }
        }
        QSqlDatabase::removeDatabase(connName);
    }
    m_connectionNames.clear();
}

QSqlDatabase Journal::threadDb() {
    QThread* currentThr = QThread::currentThread();
    const QString connName = QStringLiteral("saks_journal_%1_%2")
                                 .arg(reinterpret_cast<quintptr>(this), 0, 16)
                                 .arg(reinterpret_cast<quintptr>(QThread::currentThreadId()), 0, 16);

    QSqlDatabase db = QSqlDatabase::contains(connName)
                          ? QSqlDatabase::database(connName, false)
                          : QSqlDatabase::addDatabase("QSQLITE", connName);

    if (!db.isOpen()) {
        db.setDatabaseName(CoreConfig::databaseFile());
        if (!db.open()) {
            qCWarning(logWarning) << "Journal: не удалось открыть БД:"
                                  << db.lastError().text();
            return QSqlDatabase();
        }
        QSqlQuery p(db);
        p.exec("PRAGMA journal_mode = WAL;");
        p.exec("PRAGMA synchronous = NORMAL;");
        p.exec("PRAGMA busy_timeout = 5000;");
        p.exec("PRAGMA foreign_keys = ON;");

        m_connectionNames.insert(connName);

        // Рабочий поток сам закрывает своё соединение при завершении
        if (currentThr && currentThr != this->thread()) {
            connect(currentThr, &QThread::finished, currentThr, [this, connName]() {
                {
                    QMutexLocker locker(&m_mutex);
                    m_connectionNames.remove(connName);
                }
                if (QSqlDatabase::contains(connName)) {
                    {
                        QSqlDatabase tdb = QSqlDatabase::database(connName, false);
                        if (tdb.isOpen()) {
                            tdb.close();
                        }
                    }
                    QSqlDatabase::removeDatabase(connName);
                }
            }, Qt::DirectConnection);
        }
    }
    return db;
}

void Journal::loadCategoriesFromModel() {
    QMutexLocker locker(&m_mutex);

    QSqlDatabase db = threadDb();
    if (!db.isOpen())
        return;

    QSqlQuery q(db);
    if (q.exec("SELECT " + m_schema.categoriesIdCol + ", " + m_schema.categoriesNameCol +
               " FROM " + m_schema.categoriesTable)) {
        while (q.next()) {
            const CategoryId id = static_cast<CategoryId>(q.value(0).toUInt());
            const QString name = q.value(1).toString();
            this->addCategoryToCache(id, name);
        }
    } else {
        qCWarning(logWarning) << "Journal: не удалось загрузить категории:"
                              << q.lastError().text();
    }
}

CategoryId Journal::insertCategory(const QString& name) {
    QMutexLocker locker(&m_mutex);

    QSqlDatabase db = threadDb();
    if (!db.isOpen())
        return 0;

    QSqlQuery ins(db);
    ins.prepare("INSERT OR IGNORE INTO " + m_schema.categoriesTable +
                " (" + m_schema.categoriesNameCol + ") VALUES (:name)");
    ins.bindValue(":name", name);
    if (!ins.exec()) {
        qCWarning(logWarning) << "Journal: не удалось создать категорию:"
                              << ins.lastError().text();
        return 0;
    }

    CategoryId newId = 0;
    QSqlQuery sel(db);
    sel.prepare("SELECT " + m_schema.categoriesIdCol + " FROM " + m_schema.categoriesTable +
                " WHERE " + m_schema.categoriesNameCol + " = :name");
    sel.bindValue(":name", name);
    if (sel.exec() && sel.next())
        newId = static_cast<CategoryId>(sel.value(0).toUInt());
    else
        qCWarning(logWarning) << "Journal: не удалось получить id категории:"
                              << sel.lastError().text();

    return newId;
}

void Journal::insertLogEntry(const QDateTime& timestamp, LOG_LEV level,
                             CategoryId categoryId, const QString& message) {
    JournalEntryDTO dto;
    bool inserted = false;

    {
        QMutexLocker locker(&m_mutex);

        QSqlDatabase db = threadDb();
        if (!db.isOpen())
            return;

        const qint64 tsSecs = timestamp.toSecsSinceEpoch();

        QSqlQuery q(db);
        q.prepare("INSERT INTO " + m_schema.journalTable +
                  " (" + m_schema.journalTimestampCol + ", " + m_schema.journalLevelCol + ", "
                  + m_schema.journalCategoryCol + ", " + m_schema.journalMessageCol + ")"
                  " VALUES (:ts, :level, :cat, :msg)");
        q.bindValue(":ts",    tsSecs);
        q.bindValue(":level", static_cast<int>(level));
        q.bindValue(":cat",   static_cast<int>(categoryId));
        q.bindValue(":msg",   message);

        if (!q.exec()) {
            qCWarning(logWarning) << "Journal: не удалось записать событие:"
                                  << q.lastError().text();
            return;
        }

        dto.id          = q.lastInsertId().toInt();
        dto.timestamp   = tsSecs;
        dto.level       = static_cast<int>(level);
        dto.level_text  = logLevelToString(level);
        dto.category_id = static_cast<int>(categoryId);
        dto.category    = this->categoryName(categoryId);
        dto.message     = message;
        inserted      = true;
    }

    // Сигнал испускаем строго ПОСЛЕ освобождения m_mutex
    if (inserted) {
        emit entryAdded(dto);
    }
}

QList<JournalEntryDTO> Journal::fetchEntries(int limit, int offset,
                                                      const JournalFilter& filter,
                                                      int* totalCount)
{
    QMutexLocker locker(&m_mutex);
    QList<JournalEntryDTO> result;

    QSqlDatabase db = threadDb();
    if (!db.isOpen())
        return result;

    // ── Формируем параметризованное условие WHERE ─────────────
    QStringList conditions;
    if (filter.startSecs > 0) conditions << "j." + m_schema.journalTimestampCol + " >= :startSecs";
    if (filter.endSecs > 0)   conditions << "j." + m_schema.journalTimestampCol + " <= :endSecs";

    if (!filter.levels.isEmpty()) {
        QStringList ph;
        for (int i = 0; i < filter.levels.size(); ++i)
            ph << QString(":lvl%1").arg(i);
        conditions << QString("j." + m_schema.journalLevelCol + " IN (%1)").arg(ph.join(','));
    }
    if (!filter.categoryIds.isEmpty()) {
        QStringList ph;
        for (int i = 0; i < filter.categoryIds.size(); ++i)
            ph << QString(":cat%1").arg(i);
        conditions << QString("j." + m_schema.journalCategoryCol + " IN (%1)").arg(ph.join(','));
    }
    if (!filter.messageContains.isEmpty()) {
        conditions << "j." + m_schema.journalMessageCol + " LIKE :msgPattern";
    }

    const QString whereClause = conditions.isEmpty()
                                    ? QString()
                                    : QString("WHERE ") + conditions.join(" AND ") + QString(" ");

    auto bindFilters = [&filter](QSqlQuery& q) {
        if (filter.startSecs > 0) q.bindValue(":startSecs", filter.startSecs);
        if (filter.endSecs > 0)   q.bindValue(":endSecs", filter.endSecs);
        for (int i = 0; i < filter.levels.size(); ++i)
            q.bindValue(QString(":lvl%1").arg(i), filter.levels.at(i));
        for (int i = 0; i < filter.categoryIds.size(); ++i)
            q.bindValue(QString(":cat%1").arg(i), filter.categoryIds.at(i));
        if (!filter.messageContains.isEmpty())
            q.bindValue(":msgPattern", QString("%") + filter.messageContains + QString("%"));
    };

    if (totalCount) {
        QSqlQuery cntQ(db);
        cntQ.prepare("SELECT COUNT(*) FROM " + m_schema.journalTable + " j " + whereClause);
        bindFilters(cntQ);
        if (cntQ.exec() && cntQ.next()) {
            *totalCount = cntQ.value(0).toInt();
        }
    }

    QSqlQuery q(db);
    q.prepare("SELECT j." + m_schema.journalIdCol + ", j." + m_schema.journalTimestampCol + ", j." + m_schema.journalLevelCol + ", "
              "j." + m_schema.journalCategoryCol + ", "
              "COALESCE(c." + m_schema.categoriesNameCol + ", CAST(j." + m_schema.journalCategoryCol + " AS TEXT)), "
              "j." + m_schema.journalMessageCol + " "
              "FROM " + m_schema.journalTable + " j "
              "LEFT JOIN " + m_schema.categoriesTable + " c "
              "ON j." + m_schema.journalCategoryCol + " = c." + m_schema.categoriesIdCol + " "
              + whereClause +
              "ORDER BY j." + m_schema.journalIdCol + " DESC "
              "LIMIT :limit OFFSET :offset");
    bindFilters(q);
    q.bindValue(":limit", limit);
    q.bindValue(":offset", offset);

    if (!q.exec()) {
        qCWarning(logWarning) << "Journal::fetchEntries error:" << q.lastError().text();
        return result;
    }

    result.reserve(limit);
    while (q.next()) {
        JournalEntryDTO dto;
        dto.id          = q.value(0).toInt();
        dto.timestamp   = q.value(1).toLongLong();
        dto.level       = q.value(2).toInt();
        dto.level_text  = logLevelToString(static_cast<LOG_LEV>(dto.level));
        dto.category_id = q.value(3).toInt();
        dto.category    = q.value(4).toString();
        dto.message     = q.value(5).toString();
        result.append(dto);
    }
    return result;
}

QList<JournalCategoryDTO> Journal::fetchCategories()
{
    QMutexLocker locker(&m_mutex);
    QList<JournalCategoryDTO> result;

    QSqlDatabase db = threadDb();
    if (!db.isOpen())
        return result;

    QSqlQuery q(db);
    if (!q.exec("SELECT " + m_schema.categoriesIdCol + ", " + m_schema.categoriesNameCol+
                " FROM " + m_schema.categoriesTable +
                " ORDER BY " + m_schema.categoriesNameCol)) {
        qCWarning(logWarning) << "Journal::fetchCategories error:" << q.lastError().text();
        return result;
    }

    while (q.next()) {
        JournalCategoryDTO cat;
        cat.id   = q.value(0).toInt();
        cat.name = q.value(1).toString();
        result.append(cat);
    }
    return result;
}

QList<JournalEntryDTO> Journal::fetchEntriesAfterId(int afterId) {
    QMutexLocker locker(&m_mutex);
    QList<JournalEntryDTO> result;

    QSqlDatabase db = threadDb();
    if (!db.isOpen())
        return result;

    QSqlQuery q(db);
    q.prepare("SELECT j." + m_schema.journalIdCol + ", j." + m_schema.journalTimestampCol + ", j." + m_schema.journalLevelCol + ", "
              "j." + m_schema.journalCategoryCol + ", "
              "COALESCE(c." + m_schema.categoriesNameCol + ", CAST(j." + m_schema.journalCategoryCol + " AS TEXT)), "
              "j." + m_schema.journalMessageCol + " "
              "FROM " + m_schema.journalTable + " j "
              "LEFT JOIN " + m_schema.categoriesTable + " c "
              "ON j." + m_schema.journalCategoryCol + " = c." + m_schema.categoriesIdCol + " "
              "WHERE j." + m_schema.journalIdCol + " > :afterId "
              "ORDER BY j." + m_schema.journalIdCol + " ASC");
    q.bindValue(":afterId", afterId);

    if (!q.exec()) {
        qCWarning(logWarning) << "Journal::fetchEntriesAfterId error:" << q.lastError().text();
        return result;
    }

    while (q.next()) {
        JournalEntryDTO dto;
        dto.id          = q.value(0).toInt();
        dto.timestamp   = q.value(1).toLongLong();
        dto.level       = q.value(2).toInt();
        dto.level_text  = logLevelToString(static_cast<LOG_LEV>(dto.level));
        dto.category_id = q.value(3).toInt();
        dto.category    = q.value(4).toString();
        dto.message     = q.value(5).toString();
        result.append(dto);
    }
    return result;
}

