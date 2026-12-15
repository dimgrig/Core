#ifndef CORE_CALIBRATION_RANGES_DIALOG_H
#define CORE_CALIBRATION_RANGES_DIALOG_H

#include <QAbstractItemModel>
#include <QDialog>
#include <QTableView>

#include "CalibrationRange.h"
#include "StringIdProxyModel.h"
#include "core-mvc-lib-global.h"

class CORE_MVC_LIB_EXPORT CalibrationRangesDialog : public QDialog {
    Q_OBJECT
public:
    explicit CalibrationRangesDialog(QAbstractItemModel* rangesModel,
                                     bool fetchAllRows = false,
                                     QWidget* parent = nullptr);
    ~CalibrationRangesDialog() override = default;

    bool isResetSelected() const { return _reset_selected; }
    void setUniqueId(const QString& uniqueId);
    void setSelectedCalibrationRange(const QString& calibrationRangeComment,
                                     const QString& calibrationRangePolynom);

public slots:
    int get_selected_calibration_id() const;
    QString get_selected_polynom_str() const;

private:
    QAbstractItemModel* _calibration_ranges_model = nullptr;
    StringIdProxyModel* _calibration_ranges_proxy_model = nullptr;
    QTableView*         _calibration_ranges_table_view = nullptr;

    mutable bool _reset_selected = false;
};

#endif // CORE_CALIBRATION_RANGES_DIALOG_H
