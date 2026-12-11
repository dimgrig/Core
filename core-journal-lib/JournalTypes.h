#ifndef CORE_JOURNAL_TYPES_H
#define CORE_JOURNAL_TYPES_H

#include <QJsonObject>
#include <QList>
#include <QMetaType>
#include <QString>
#include <QStringList>
#include <QDateTime>
#include <QMap>
#include <QRegularExpression>

struct JournalEntryDTO {
    int id = 0;
    qint64 timestamp = 0;
    int level = 0;
    QString level_text;
    int category_id = 0;
    QString category;
    QString message;

    QJsonObject toJson() const {
        QJsonObject obj;
        obj["id"]          = id;
        obj["timestamp"]   = timestamp;
        obj["level"]       = level;
        obj["level_text"]  = level_text;
        obj["category_id"] = category_id;
        obj["category"]    = category;
        obj["message"]     = message;
        return obj;
    }

    static JournalEntryDTO fromJson(const QJsonObject& obj) {
        JournalEntryDTO dto;
        dto.id          = obj["id"].toInt();
        dto.timestamp   = obj["timestamp"].toVariant().toLongLong();
        dto.level       = obj["level"].toInt();
        dto.level_text  = obj["level_text"].toString();
        dto.category_id = obj["category_id"].toInt();
        dto.category    = obj["category"].toString();
        dto.message     = obj["message"].toString();
        return dto;
    }
};

struct JournalCategoryDTO {
    int id = 0;
    QString name;

    static JournalCategoryDTO fromJson(const QJsonObject& obj) {
        JournalCategoryDTO dto;
        dto.id   = obj["id"].toInt();
        dto.name = obj["name"].toString();
        return dto;
    }
};

struct JournalFilter {
    qint64 startSecs = 0;
    qint64 endSecs   = 0;
    QList<int> levels;
    QList<int> categoryIds;
    QString messageContains;

    bool isEmpty() const {
        return startSecs <= 0 && endSecs <= 0 &&
               levels.isEmpty() && categoryIds.isEmpty() &&
               messageContains.isEmpty();
    }

    bool matches(const JournalEntryDTO& entry) const {
        if (startSecs > 0 && entry.timestamp < startSecs) return false;
        if (endSecs > 0 && entry.timestamp > endSecs) return false;
        if (!levels.isEmpty() && !levels.contains(entry.level)) return false;
        if (!categoryIds.isEmpty() && !categoryIds.contains(entry.category_id)) return false;
        if (!messageContains.isEmpty() &&
            !entry.message.contains(messageContains, Qt::CaseInsensitive)) {
            return false;
        }
        return true;
    }
};

enum JournalColumns {
    JournalIdColumn = 0,
    JournalTimestampColumn,
    JournalLevelColumn,
    JournalCategoryColumn,
    JournalMessageColumn,
    JournalColumnCount
};

inline const QStringList JournalColumnHeaders = {
    QStringLiteral("ID"),
    QStringLiteral("Время"),
    QStringLiteral("Тип"),
    QStringLiteral("Категория"),
    QStringLiteral("Сообщение")
};

struct JournalSchema {
    QString journalTable         = QStringLiteral("JournalTable");
    QString journalIdCol         = QStringLiteral("JournalID");
    QString journalTimestampCol  = QStringLiteral("JournalTimestamp");
    QString journalLevelCol      = QStringLiteral("JournalLevel");
    QString journalCategoryCol   = QStringLiteral("JournalCategory");
    QString journalMessageCol    = QStringLiteral("JournalMessage");

    QString categoriesTable      = QStringLiteral("JournalCategoriesTable");
    QString categoriesIdCol      = QStringLiteral("JournalCategoriesID");
    QString categoriesNameCol    = QStringLiteral("JournalCategoriesName");
};

enum JournalCategoriesColumns {
    JournalCategoriesIdColumn = 0,
    JournalCategoriesNameColumn
};

inline const QStringList JournalCategoriesColumnHeaders = {
    QStringLiteral("ID"),
    QStringLiteral("Наименование")
};

static JournalFilter fromHeaderFilters(const QMap<int, QString>& rawFilters,
                                       int timestampCol,
                                       int levelCol,
                                       int categoryCol,
                                       int messageCol,
                                       const QString& dateTimeFormat)
{
    JournalFilter f;

    // 1. Временной диапазон
    if (rawFilters.contains(timestampCol)) {
        const QString expr = rawFilters.value(timestampCol);
        const QRegularExpression re(QStringLiteral("(>=|<=|>|<|=)\\s*'([^']+)'"));
        auto it = re.globalMatch(expr);
        while (it.hasNext()) {
            const auto m = it.next();
            const QString op = m.captured(1);
            const QDateTime dt = QDateTime::fromString(m.captured(2), dateTimeFormat);
            if (dt.isValid()) {
                const qint64 secs = dt.toSecsSinceEpoch();
                if (op == QLatin1String(">=") || op == QLatin1String(">"))
                    f.startSecs = secs;
                else if (op == QLatin1String("<=") || op == QLatin1String("<"))
                    f.endSecs = secs;
            }
        }
    }

    // 2. Уровни логирования: IN (1, 2, 3)
    auto parseInClause = [](const QString& expr) -> QList<int> {
        QList<int> ids;
        const QRegularExpression re(QStringLiteral("IN\\s*\\(([^)]+)\\)"),
                                    QRegularExpression::CaseInsensitiveOption);
        const auto m = re.match(expr);
        if (m.hasMatch()) {
            for (const QString& part : m.captured(1).split(',', Qt::SkipEmptyParts)) {
                bool ok = false;
                const int v = part.trimmed().toInt(&ok);
                if (ok) ids.append(v);
            }
        }
        return ids;
    };

    if (rawFilters.contains(levelCol))
        f.levels = parseInClause(rawFilters.value(levelCol));

    if (rawFilters.contains(categoryCol))
        f.categoryIds = parseInClause(rawFilters.value(categoryCol));

    // 3. Поиск по тексту сообщения
    if (rawFilters.contains(messageCol)) {
        QString expr = rawFilters.value(messageCol).trimmed();
        const QRegularExpression likeRe(QStringLiteral("LIKE\\s*'%?([^%']*)%?'"),
                                        QRegularExpression::CaseInsensitiveOption);
        const auto m = likeRe.match(expr);
        if (m.hasMatch()) {
            f.messageContains = m.captured(1);
        } else {
            expr.remove('\'');
            expr.remove('%');
            f.messageContains = expr;
        }
    }

    return f;
}

Q_DECLARE_METATYPE(JournalEntryDTO)
Q_DECLARE_METATYPE(JournalCategoryDTO)
Q_DECLARE_METATYPE(JournalFilter)

#endif // CORE_JOURNAL_TYPES_H
