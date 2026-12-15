#include "BaseSqlRelationalTableModel.h"

#include <QSqlDriver>
#include <QSqlError>
#include <QSqlField>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QTimer>
#include <QThread>

#include <QRegularExpression>

#include <core-lib/CoreConfig.h>
#include <core-lib/Logger.h>
#include <core-lib/Profiler.h>
#include <core-widgets-lib/aqp.h>

#include "Categories.h"
#include "JournalAccess.h"

BaseSqlRelationalTableModel::BaseSqlRelationalTableModel(QObject *parent)
    : BaseSqlRelationalTableModel(parent, QSqlDatabase())
{

}

BaseSqlRelationalTableModel::BaseSqlRelationalTableModel(QObject *parent,
                                                         const QSqlDatabase &db)
    : QSqlRelationalTableModel(parent, db)
{
    _parent = parent;
    connect(this, &QAbstractTableModel::dataChanged, this, &BaseSqlRelationalTableModel::data_changed);
    connect(this, &QAbstractTableModel::rowsInserted, this, &BaseSqlRelationalTableModel::mark_as_modified);
    connect(this, &QAbstractTableModel::rowsRemoved, this, &BaseSqlRelationalTableModel::mark_as_modified);
}

bool BaseSqlRelationalTableModel::save() {
    //Profiler pr2("BaseSqlRelationalTableModel::save()");
    this->database().transaction();

    //qCDebug(logDebug) << "save table=" << tableName() << "conn=" << database().connectionName() << "allConns=" << QSqlDatabase::connectionNames();

    if (this->submitAll()) {
        this->database().commit();
        if (_autoReload) {
            this->select(); // Важно: обновляем данные модели
        } else {
            // только пересортировать данные в памяти, не трогая БД
            sort(_sortColumn, _sortOrder);
        }
        this->set_modified(false);
        //qCDebug(logDebug()) << "Изменения успешно сохранены!";

        emit saved();

        return true;
    } else {
        this->database().rollback();
        //qCDebug(logDebug()) << "Ошибка, не удалось сохранить изменения: " + this->lastError().text();
        AQP::warning(nullptr, tr("Внимание"), tr("Не удалось сохранить изменения: ") + this->lastError().text(), 0, 10000);
        if (auto* j = JournalAccess::journal())
            j->warning(Category::Database, QString("Не удалось сохранить изменения : %1").arg(this->lastError().text()));

        // qCDebug(logDebug) << "DB error:" << this->lastError().databaseText()
        //                   << "| Driver error:" << this->lastError().driverText()
        //                   << "| Native code:" << this->lastError().nativeErrorCode();
    }

    return false;
}

bool BaseSqlRelationalTableModel::setVirtualData(int, int, const QVariant&)
{
    return false;
}

QVariant BaseSqlRelationalTableModel::virtualData(int, int, int) const
{
    return QVariant();
}

int BaseSqlRelationalTableModel::findRowByKey(const QVariant& keyValue, const int column) const
{
    // По умолчанию предполагаем, что первичный ключ в колонке 0
    for (int row = 0; row < rowCount(); ++row) {
        if (data(index(row, column)) == keyValue)
            return row;
    }
    return -1;
}


bool BaseSqlRelationalTableModel::isVirtualColumn(int column) const {
    return column >= QSqlRelationalTableModel::columnCount() &&
           column < columnCount();
}

int BaseSqlRelationalTableModel::virtualColumnIndex(int column) const {
    return column - QSqlRelationalTableModel::columnCount();
}

int BaseSqlRelationalTableModel::virtualColumnAbsoluteIndex(int virtualColumnIndex) const {
    return QSqlRelationalTableModel::columnCount() + virtualColumnIndex;
}

void BaseSqlRelationalTableModel::set_modified(bool is_modified) {
    _is_modified = is_modified;
    emit modified(_is_modified);
}

void BaseSqlRelationalTableModel::set_editable(bool is_editable) {
    _is_editable = is_editable;
}

void BaseSqlRelationalTableModel::setSort(int column, Qt::SortOrder order) {
    _sortColumn = column;
    _sortOrder = order;
    QSqlRelationalTableModel::setSort(column, order);
}

Qt::ItemFlags BaseSqlRelationalTableModel::flags(const QModelIndex& index) const {
    Qt::ItemFlags default_flags = QSqlRelationalTableModel::flags(index);

    if (!is_editable()) {
        default_flags &= ~Qt::ItemIsEditable;
    }

    return default_flags;
}

int BaseSqlRelationalTableModel::findRowById(int id, int column) const
{
    for (int row = 0; row < this->rowCount(); ++row) {
        QSqlRecord record = this->record(row);
        if (record.value(column).toInt() == id) {
            return row;
        }
    }
    return -1;
}

void BaseSqlRelationalTableModel::setRawFilterColumn(int column) {
    _rawFilterColumns.insert(column);
}

void BaseSqlRelationalTableModel::filter_changed(int column, const QString &text) {
    QApplication::setOverrideCursor(Qt::WaitCursor);

    //QSqlDriver* driver = this->database().driver();

    _filters[column] = text;

    // Список условий для фильтра
    QStringList conditions;

    for (auto it = _filters.begin(); it != _filters.end(); ++it) {
        int col = it.key();
        QString value = it.value();

        if (value.isEmpty()) continue;

        // Получаем имя поля в БД для столбца
        QString fieldName = this->record().fieldName(col);

        if (_rawFilterColumns.contains(col)) {
            // Получаем оригинальное имя поля из схемы БД
            QSqlRecord rec = database().record(tableName());
            QString actualFieldName = (col >= 0 && col < rec.count())
                                          ? rec.fieldName(col)
                                          : record().fieldName(col); // запасной вариант
            conditions << QString("%1 %2").arg(actualFieldName, value);
            continue;
        }

        // Обработка реляционных столбцов
        if (this->relation(col).isValid()) {
            QSqlRelation relation = this->relation(col);
            QSqlTableModel* relation_model = this->relationModel(col);

            // Получаем имя поля в БД для столбца
            QString relation_field_name = this->record().fieldName(col);

            // Экранируем значение
            //QString relation_escaped_value = driver->escapeIdentifier(value, QSqlDriver::FieldName);
            QString relation_escaped_value = "%" + value + "%";

            // Ищем ID по отображаемому значению
            QString relation_filter = QString("%1 LIKE '%2'").arg(relation_field_name).arg(relation_escaped_value); //'%%2%'
            relation_model->setFilter(relation_filter);
            relation_model->select();

            QStringList ids;
            for (int i = 0; i < relation_model->rowCount(); ++i) {
                ids << relation_model->data(relation_model->index(i, 0)).toString();
            }

            if (!ids.isEmpty()) {
                //conditions << QString("%1 IN (%2)").arg(relation.indexColumn()).arg(ids.join(","));
                //conditions << QString("%1 IN (%2)").arg(relation_field_name).arg(ids.join(","));
                conditions << relation_filter;
            }

            //qCDebug(logDebug) << relation_filter << ids.size();
        } else {
            // Экранируем значение
            //QString escapedValue = driver->escapeIdentifier(value, QSqlDriver::FieldName);
            QString escapedValue = "%" + value + "%";

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
            const int typeId = this->record().field(col).metaType().id();
            const bool typeIsInt    = (typeId == QMetaType::Int);
            const bool typeIsDouble = (typeId == QMetaType::Double);
#else
            const QVariant::Type type = this->record().field(col).type();
            const bool typeIsInt    = (type == QVariant::Int);
            const bool typeIsDouble = (type == QVariant::Double);
#endif

            QString fieldNameLower = fieldName.toLower();

            if (fieldNameLower.contains("date")) {
                //date field
                //qCDebug(logDebug) << "date field";
                //conditions << QString("%1 = %2").arg(fieldName).arg(value);
                conditions << QString("%1 %2").arg(fieldName).arg(value);
            } else if (fieldNameLower.contains("timestamp")) {
                QString condition = buildTimestampCondition(fieldName, value);
                if (!condition.isEmpty())
                    conditions << condition;
            } else {
                // Формируем условие в зависимости от типа данных
                if (typeIsInt) {
                    int num = value.toInt();
                    conditions << QString("%1 = %2").arg(fieldName).arg(num);
                } else if (typeIsDouble) {
                    double num = value.toDouble();
                    conditions << QString("%1 = %2").arg(fieldName).arg(num);
                } else {
                    conditions << QString("%1 LIKE '%2'").arg(fieldName).arg(escapedValue);
                }
            }
        }
    }

    // Объединяем условия через AND
    QString fullFilter = conditions.join(" AND ");
    _fullFilter = fullFilter;

    //qCDebug(logDebug) << column << text << filter << this->record().field(column).type();

    // Применяем фильтр
    //qCDebug(logDebug()) << "setFilter start" << _fullFilter;
    this->setFilter(_fullFilter);
    this->select();
    //qCDebug(logDebug()) << "setFilter end" << _fullFilter;

    emit filterChanged(_fullFilter);

    //qCDebug(logDebug()) << "emit filterChanged end";

    QApplication::restoreOverrideCursor();
}

void BaseSqlRelationalTableModel::data_changed(const QModelIndex &topLeft, const QModelIndex &bottomRight) {
    Q_UNUSED(topLeft);
    Q_UNUSED(bottomRight);
    if (!isVirtualColumn(topLeft.column())) {
        _is_modified = true;
        emit modified(_is_modified);
    }
}

void BaseSqlRelationalTableModel::mark_as_modified() {
    _is_modified = true;
    emit modified(_is_modified);
}

void BaseSqlRelationalTableModel::setRelation(int column, const QSqlRelation &relation) {
    this->_relation_column_s.insert(column);
    QSqlRelationalTableModel::setRelation(column, relation);
}

void BaseSqlRelationalTableModel::updateRelations() {
    for (int _column : this->_relation_column_s) {
        QSqlTableModel* relModel = relationModel(_column);

        // ПРИНУДИТЕЛЬНАЯ ПОЛНАЯ ЗАГРУЗКА
        relModel->select();
        while (relModel->canFetchMore()) {
            relModel->fetchMore();
        }
    }
}

void BaseSqlRelationalTableModel::updateRelations(int column) {
    for (int _column : this->_relation_column_s) {
        if (column == _column) {
            QSqlTableModel* relModel = relationModel(_column);

            // ПРИНУДИТЕЛЬНАЯ ПОЛНАЯ ЗАГРУЗКА
            relModel->select();
            while (relModel->canFetchMore()) {
                relModel->fetchMore();
            }
        }
    }
}

QString BaseSqlRelationalTableModel::buildTimestampCondition(const QString& fieldName, const QString& filterExpr)
{
    // Формат даты-времени, используемый в FilterHeader
    const QString datetimeFormat = DATE_TIME_FORMAT_WITHOUT_MS;

    // Если фильтр пустой – ничего не делаем
    if (filterExpr.isEmpty())
        return QString();

    // Парсим выражение
    QRegularExpression betweenRe("BETWEEN\\s+'([^']+)'\\s+AND\\s+'([^']+)'", QRegularExpression::CaseInsensitiveOption);
    QRegularExpression geRe(">=\\s+'([^']+)'", QRegularExpression::CaseInsensitiveOption);
    QRegularExpression leRe("<=\\s+'([^']+)'", QRegularExpression::CaseInsensitiveOption);
    QRegularExpression eqRe("=\\s+'([^']+)'", QRegularExpression::CaseInsensitiveOption);

    QDateTime start, end;
    QString op;

    if (auto match = betweenRe.match(filterExpr); match.hasMatch()) {
        start = QDateTime::fromString(match.captured(1), datetimeFormat);
        end = QDateTime::fromString(match.captured(2), datetimeFormat);
        op = "BETWEEN";
    } else if (auto match = geRe.match(filterExpr); match.hasMatch()) {
        start = QDateTime::fromString(match.captured(1), datetimeFormat);
        end = QDateTime();
        op = ">=";
    } else if (auto match = leRe.match(filterExpr); match.hasMatch()) {
        start = QDateTime();
        end = QDateTime::fromString(match.captured(1), datetimeFormat);
        op = "<=";
    } else if (auto match = eqRe.match(filterExpr); match.hasMatch()) {
        start = end = QDateTime::fromString(match.captured(1), datetimeFormat);
        end = QDateTime();
        op = "=";
    } else {
        // Неизвестный формат – логируем и игнорируем
        start = QDateTime();
        end = QDateTime();
        qCDebug(logWarning()) << "Unknown timestamp filter format:" << filterExpr;
        return QString();
    }

    // Преобразуем локальное время в UTC Unix timestamp
    // Предполагаем, что FilterHeader отправляет время в локальном поясе,
    // а в БД хранится UTC.
    auto toUtcSecs = [](const QDateTime& localDt) -> qint64 {
        if (!localDt.isValid()) return 0;
        QDateTime utcDt = localDt.toUTC();
        return utcDt.toSecsSinceEpoch();
    };

    _timestampOp = op;
    _startSecs = toUtcSecs(start);
    _endSecs = toUtcSecs(end);

    // Формируем условие в зависимости от оператора
    if (op == "BETWEEN") {
        if (start.isValid() && end.isValid()) {
            return QString("%1 BETWEEN %2 AND %3").arg(fieldName).arg(_startSecs).arg(_endSecs);
        }
    } else if (op == ">=") {
        if (start.isValid()) {
            return QString("%1 >= %2").arg(fieldName).arg(_startSecs);
        }
    } else if (op == "<=") {
        if (end.isValid()) {
            return QString("%1 <= %2").arg(fieldName).arg(_endSecs);
        }
    } else if (op == "=") {
        if (start.isValid()) {
            // Для точного равенства по дате-времени можно сделать диапазон
            // Например, если пользователь выбрал конкретный момент
            return QString("%1 = %2").arg(fieldName).arg(_startSecs);
        }
    }

    return QString();
}

// bool BaseSqlRelationalTableModel::cleanUpOldEntries(const QString& table, const QString& timestamp, int keepDays) {
//     QDateTime threshold = QDateTime::currentDateTimeUtc().addDays(-keepDays);
//     volatile qint64 thresholdSecs = threshold.toSecsSinceEpoch();

//     QSqlQuery query;
//     query.prepare(QString("DELETE FROM %1 WHERE %2 < :threshold").arg(table).arg(timestamp));
//     query.bindValue(":threshold", thresholdSecs);

//     if (query.exec()) {
//         return true;
//     }

//     if (auto* j = JournalAccess::journal())
//         j->warning(Category::Database, QString("Не удалось очистить старые данные : %1").arg(this->lastError().text()));

//     return false;
// }

int BaseSqlRelationalTableModel::cleanUpOldEntriesAsync(
    const QString& table, const QString& timestampField, int keepDays,
    std::function<void(int,int)> progressCallback, bool* cancelFlag)
{
    const int BATCH_SIZE = 50000;
    qint64 threshold = QDateTime::currentDateTimeUtc().addDays(-keepDays).toSecsSinceEpoch();

    QSqlDatabase db = QSqlDatabase::database();
    if (!db.isOpen()) {
        db = QSqlDatabase::addDatabase("QSQLITE", "cleanup_conn");
        db.setDatabaseName(CoreConfig::databaseFile());
        if (!db.open()) return -1;
    }

    // Подсчёт общего количества записей для удаления
    QSqlQuery countQuery(db);
    countQuery.prepare(QString("SELECT COUNT(*) FROM %1 WHERE %2 < :threshold").arg(table).arg(timestampField));
    countQuery.bindValue(":threshold", threshold);
    if (!countQuery.exec() || !countQuery.next()) {
        qCDebug(logWarning()) << "Count query failed:" << countQuery.lastError().text();
        return -1;
    }
    int total = countQuery.value(0).toInt();
    if (total == 0) {
        if (progressCallback) progressCallback(0, 0);
        return 0;
    }

    // Если записей мало – удаляем одним запросом
    if (total <= BATCH_SIZE) {
        QSqlQuery deleteQuery(db);
        deleteQuery.prepare(QString("DELETE FROM %1 WHERE %2 < :threshold").arg(table).arg(timestampField));
        deleteQuery.bindValue(":threshold", threshold);
        if (!deleteQuery.exec()) {
            qCDebug(logWarning()) << "Single delete failed:" << deleteQuery.lastError().text();
            return -1;
        }
        if (progressCallback) {
            progressCallback(total, total);
        }
        return total;
    }

    // Пакетное удаление
    int deleted = 0;
    bool success = true;

    while (deleted < total) {
        if (cancelFlag && *cancelFlag) {
            return -1; // прервано
        }

        QSqlQuery deleteQuery(db);
        QString queryStr = QString("DELETE FROM %1 WHERE %2 < :threshold LIMIT %3")
                               .arg(table).arg(timestampField).arg(BATCH_SIZE);
        deleteQuery.prepare(queryStr);
        deleteQuery.bindValue(":threshold", threshold);
        if (!deleteQuery.exec()) {
            qCDebug(logWarning()) << "Batch delete failed:" << deleteQuery.lastError().text();
            success = false;
            break;
        }

        int affected = deleteQuery.numRowsAffected();
        deleted += affected;

        if (progressCallback) {
            progressCallback(deleted, total);
        }
    }

    return success ? deleted : -1;
}
