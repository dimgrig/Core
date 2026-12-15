#ifndef CORE_CALIBRATION_POINT_H
#define CORE_CALIBRATION_POINT_H

#include <QList>
#include <QMetaType>
#include <QString>
#include <QStringList>

struct CalibrationPoint {
    int id = 0;
    long long mainId = 0;
    double y = 0.0;
    double x = 0.0;
    double sko = 0.0;
    double skoPercentage = 0.0;
    bool enable = true;
    QString comment;
};

enum CalibrationPointColumns {
    CalPointIdColumn = 0,
    CalPointMainIdColumn,
    CalPointYColumn,
    CalPointXColumn,
    CalPointSkoColumn,
    CalPointSkoPercentageColumn,
    CalPointEnableColumn,
    CalPointCommentColumn,
    CalPointColumnCount
};

inline const QStringList CalibrationPointColumnHeaders = {
    QStringLiteral("ID"),
    QStringLiteral("RangeID"),
    QStringLiteral("Эталон (Y)"),
    QStringLiteral("Измеренное (X)"),
    QStringLiteral("СКО"),
    QStringLiteral("СКО, %"),
    QStringLiteral("Вкл"),
    QStringLiteral("Комментарий")
};

Q_DECLARE_METATYPE(CalibrationPoint)

#endif // CORE_CALIBRATION_POINT_H
