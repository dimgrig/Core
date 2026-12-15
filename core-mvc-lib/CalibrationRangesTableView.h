#ifndef CORE_CALIBRATION_RANGES_TABLE_VIEW_H
#define CORE_CALIBRATION_RANGES_TABLE_VIEW_H

#include "BaseEditTableView.h"
#include "CalibrationRange.h"
#include "core-mvc-lib-global.h"

class CORE_MVC_LIB_EXPORT CalibrationRangesTableView : public BaseEditTableView {
    Q_OBJECT
public:
    explicit CalibrationRangesTableView(QWidget *parent = nullptr);
    ~CalibrationRangesTableView() override = default;

    TableType get_table_type() override { return TableType_CalibrationRanges; }
    void set_table_title() override { this->_table_title = QStringLiteral("Калибровки"); }
    void set_table_subtitle() override { this->_table_subtitle = QString(); }

    void check_unique_id();
    long long get_selected_calibration_range_id() const;

    void set_selected_unique_id(const QString& selected_unique_id) { this->_selected_unique_id = selected_unique_id; }
    QString selected_unique_id() const { return this->_selected_unique_id; }

signals:
    void selection_changed(int calibration_main_id);

public slots:
    void slotAddAfter() override;
    void slotSelectionChanged(const QItemSelection &selected, const QItemSelection &deselected);
    void set_polynom_str(const QString &polynom_str);
    QString get_polynom_str() const;
    QStringList get_selected_calibration_range_sl() const;
    long long get_selected_id_from_row(int row) const;

protected:
    void onRowAdded(int row) override;
    void onRowsInsertedByUser() override { check_unique_id(); }

    QPair<QString, QString> entityNameDeletionForms() const override {
        return { tr("калибровку"), tr("калибровки") };
    }
    QString rowDeletionDisplayText(int row) const override {
        return model()->data(model()->index(row, CalRangeCommentColumn)).toString();
    }

    bool showExportInContextMenu() const override { return true; }
    bool showEditActionsInContextMenu() const override { return false; }
    bool canShowColumn(int col) const override { return col >= CalRangeDateColumn; }
    void addCustomContextMenuActions(QMenu* menu, bool hasSelection) override;

protected slots:
    void slotInsert(int row, const QVector<QStringList> &rows_v) override;

private:
    QString _selected_unique_id;
};

#endif // CORE_CALIBRATION_RANGES_TABLE_VIEW_H
