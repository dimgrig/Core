#ifndef CORE_CALIBRATION_RANGE_H
#define CORE_CALIBRATION_RANGE_H

#include <QList>
#include <QMetaType>
#include <QString>
#include <QStringList>

struct CalibrationRange {
    int id = 0;
    QString ownerId; // строковый ключ владельца (например, unique_id канала/датчика)
    QString date;
    double min = 0.0;
    double max = 0.0;
    QString comment;
    QString polynom;
};

enum CalibrationRangeColumns {
    CalRangeIdColumn = 0,
    CalRangeOwnerIdColumn,
    CalRangeDateColumn,
    CalRangeMinColumn,
    CalRangeMaxColumn,
    CalRangeCommentColumn,
    CalRangePolynomColumn,
    CalRangeBaseColumnCount
};

enum CalibrationRangeVirtualColumns {
    CalRangeRawValueColumn = CalRangeBaseColumnCount,
    CalRangeCalibratedValueColumn,
    CalRangeTotalColumnCount
};

inline const QStringList CalibrationRangeColumnHeaders = {
    QStringLiteral("ID"),
    QStringLiteral("Владелец"),
    QStringLiteral("Дата"),
    QStringLiteral("Мин"),
    QStringLiteral("Макс"),
    QStringLiteral("Комментарий"),
    QStringLiteral("Полином"),
    QStringLiteral("Некалибр. знач."),
    QStringLiteral("Калибр. знач.")
};

Q_DECLARE_METATYPE(CalibrationRange)

#endif // CORE_CALIBRATION_RANGE_H
