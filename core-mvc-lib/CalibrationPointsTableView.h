#ifndef CORE_CALIBRATION_POINTS_TABLE_VIEW_H
#define CORE_CALIBRATION_POINTS_TABLE_VIEW_H

#include <vector>
#include "BaseEditTableView.h"
#include "CalibrationPoint.h"
#include "core-mvc-lib-global.h"

class CORE_MVC_LIB_EXPORT CalibrationPointsTableView : public BaseEditTableView {
    Q_OBJECT
public:
    explicit CalibrationPointsTableView(QWidget *parent = nullptr);
    ~CalibrationPointsTableView() override = default;

    TableType get_table_type() override { return TableType_Calibration; }
    void set_table_title() override { this->_table_title = QStringLiteral("Калибровка"); }
    void set_table_subtitle() override { this->_table_subtitle = QString(); }

    void check_calibration_range_id();

    long long get_selected_calibration_range_id() const { return this->_selected_calibration_range_id; }
    void set_selected_calibration_range_id(long long id) { this->_selected_calibration_range_id = id; }

    void setDecimals(int decimals) { m_decimals = decimals; }
    int decimals() const { return m_decimals; }

public slots:
    void get_calibration_table(QVector<QVector<QString>> &table_data) const;
    void get_calibration_vectors(std::vector<double> &x_v, std::vector<double> &y_v) const;

protected:
    void onRowAdded(int row) override;
    void onRowsInsertedByUser() override { check_calibration_range_id(); }

    QString entityNameAccusative() const override { return tr("калибровочную точку"); }
    QPair<QString, QString> entityNameDeletionForms() const override {
        return { tr("калибровочную точку"), tr("калибровочные точки") };
    }
    bool showExportInContextMenu() const override { return true; }
    bool canShowColumn(int col) const override {
        return col != CalPointMainIdColumn && col != CalPointIdColumn;
    }
    void addCustomHeaderActions(QMenu* menu, int logicalIndex) override;

protected slots:
    void autoset_row_count();
    void autoset_y_value();

private:
    long long _selected_calibration_range_id = -1;
    int m_decimals = 4;
};

#endif // CORE_CALIBRATION_POINTS_TABLE_VIEW_H
