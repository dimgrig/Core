#ifndef CORE_CALIBRATION_RANGES_MODEL_H
#define CORE_CALIBRATION_RANGES_MODEL_H

#include <QHash>
#include <QList>
#include <QStringList>
#include <QVariant>

#include "BaseVirtualTableModel.h"
#include "CalibrationRange.h"
#include "core-mvc-lib-global.h"

class CORE_MVC_LIB_EXPORT CalibrationRangesTableModel : public BaseVirtualTableModel {
    Q_OBJECT
public:
    explicit CalibrationRangesTableModel(QObject* parent = nullptr);
    ~CalibrationRangesTableModel() override = default;

    // ── Контракт BaseVirtualTableModel ──
    int         baseColumnCount()    const override { return CalRangeBaseColumnCount; }
    int         virtualColumnCount() const override { return CalRangeTotalColumnCount - CalRangeBaseColumnCount; }
    QStringList columnHeaders()      const override { return CalibrationRangeColumnHeaders; }
    int         entityCount()        const override { return static_cast<int>(m_ranges.size()); }
    QVariant    realData(int row, int realColumn, int role) const override;
    QVariant    virtualData(int row, int virtualColumn, int role) const override;

    bool setData(const QModelIndex& index, const QVariant& value, int role = Qt::EditRole) override;
    bool insertRows(int row, int count, const QModelIndex& parent = QModelIndex()) override;
    bool removeRows(int row, int count, const QModelIndex& parent = QModelIndex()) override;

    // ── Работа с данными и виртуальными значениями ──
    void setRanges(const QList<CalibrationRange>& ranges);
    const QList<CalibrationRange>& ranges() const { return m_ranges; }
    void updateLiveValueByOwnerId(const QString& ownerId, double rawValue);
    void updateVirtualData(int row, const QVariant& value);
signals:
    void rangesChanged();

private:
    void rebuildIndex();

    struct VirtualCache {
        QVariant rawValue;
        QVariant calibratedValue;
    };

    QList<CalibrationRange>  m_ranges;
    QHash<int, VirtualCache> m_virtualCache;
    int                      m_nextTempId = -1;
};

#endif // CORE_CALIBRATION_RANGES_MODEL_H
