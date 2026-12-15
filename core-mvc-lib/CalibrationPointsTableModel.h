#ifndef CORE_CALIBRATION_POINTS_MODEL_H
#define CORE_CALIBRATION_POINTS_MODEL_H

#include <QList>
#include <QStringList>
#include <QVariant>
#include <vector>

#include "BaseVirtualTableModel.h"
#include "CalibrationPoint.h"
#include "core-mvc-lib-global.h"

class CORE_MVC_LIB_EXPORT CalibrationPointsTableModel : public BaseVirtualTableModel {
    Q_OBJECT
public:
    explicit CalibrationPointsTableModel(QObject* parent = nullptr);
    ~CalibrationPointsTableModel() override = default;

    // ── Контракт BaseVirtualTableModel ──
    int         baseColumnCount()    const override { return CalPointColumnCount; }
    int         virtualColumnCount() const override { return 0; }
    QStringList columnHeaders()      const override { return CalibrationPointColumnHeaders; }
    int         entityCount()        const override { return static_cast<int>(m_points.size()); }
    QVariant    realData(int row, int realColumn, int role) const override;
    QVariant    virtualData(int row, int virtualColumn, int role) const override;

    bool setData(const QModelIndex& index, const QVariant& value, int role = Qt::EditRole) override;
    bool insertRows(int row, int count, const QModelIndex& parent = QModelIndex()) override;
    bool removeRows(int row, int count, const QModelIndex& parent = QModelIndex()) override;

    // ── Работа с точками и пересчёт СКО ──
    void setPoints(const QList<CalibrationPoint>& points);
    const QList<CalibrationPoint>& points() const { return m_points; }
    void recalculateSko(const std::vector<double>& polynom);

signals:
    void pointsChanged();

private:
    void rebuildIndex();

    QList<CalibrationPoint> m_points;
    int m_nextTempId = -1;
};

#endif // CORE_CALIBRATION_POINTS_MODEL_H
