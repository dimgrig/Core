#include "CalibrationRangesTableView.h"

#include <QAction>
#include <QDate>
#include <QMenu>
#include <QTimer>

#include <core-lib/CoreConfig.h>

CalibrationRangesTableView::CalibrationRangesTableView(QWidget *parent)
    : BaseEditTableView(parent)
{
    addAutoIncrementColumn(CalRangeIdColumn);
}

void CalibrationRangesTableView::check_unique_id()
{
    if (!this->model()) return;
    for (int row = 0; row < this->model()->rowCount(); ++row) {
        const QString uniqueId = this->model()->data(this->model()->index(row, CalRangeOwnerIdColumn), Qt::DisplayRole).toString();
        if (uniqueId.isEmpty() || uniqueId != _selected_unique_id) {
            this->model()->setData(this->model()->index(row, CalRangeOwnerIdColumn), _selected_unique_id, Qt::EditRole);
        }
    }
}

long long CalibrationRangesTableView::get_selected_calibration_range_id() const
{
    const QVariant val = this->selectedRowValue(CalRangeIdColumn);
    return val.isValid() ? val.toLongLong() : -1;
}

void CalibrationRangesTableView::slotAddAfter()
{
    this->clearSelection();
    BaseEditTableView::slotAddAfter();
    QTimer::singleShot(0, this, [this]() {
        if (this->model() && this->model()->rowCount() > 0) {
            this->selectRow(this->model()->rowCount() - 1);
        }
    });
}

void CalibrationRangesTableView::slotInsert(int row, const QVector<QStringList> &rows_v)
{
    if (!this->model()) return;
    for (const auto &_row : rows_v) {
        int col = 0;
        for (const auto &cell : _row) {
            if (this->get_table_type() == TableType_CalibrationRanges && col == CalRangeIdColumn) {
                this->model()->setData(this->model()->index(row, col), QVariant(), Qt::EditRole);
                ++col;
                continue;
            }
            this->model()->setData(this->model()->index(row, col), cell, Qt::EditRole);
            ++col;
        }
        ++row;
    }
    this->view_repaint();
}

void CalibrationRangesTableView::slotSelectionChanged(const QItemSelection &selected, const QItemSelection &deselected)
{
    Q_UNUSED(deselected);
    if (!selected.indexes().empty()) {
        const int row = selected.indexes().front().row();
        const int calibration_main_id = this->model()->data(this->model()->index(row, CalRangeIdColumn)).toInt();
        emit this->selection_changed(calibration_main_id);
    } else {
        emit this->selection_changed(-999);
    }
}

void CalibrationRangesTableView::set_polynom_str(const QString &polynom_str)
{
    if (!this->selectedIndexes().empty() && this->model()) {
        const int row = this->selectedIndexes().front().row();
        this->model()->setData(this->model()->index(row, CalRangePolynomColumn), polynom_str);
    }
}

QString CalibrationRangesTableView::get_polynom_str() const
{
    if (!this->selectedIndexes().empty() && this->model()) {
        const int row = this->selectedIndexes().front().row();
        return this->model()->data(this->model()->index(row, CalRangePolynomColumn)).toString();
    }
    return QString();
}

QStringList CalibrationRangesTableView::get_selected_calibration_range_sl() const
{
    QStringList res;
    if (!this->selectedIndexes().empty() && this->model()) {
        const int row = this->selectedIndexes().front().row();
        for (int col = 0; col < this->model()->columnCount(); ++col) {
            if (col == CalRangeDateColumn) {
                const QDate date = this->model()->data(this->model()->index(row, col)).toDate();
                res << (date.isValid() ? date.toString(DATE_FORMAT)
                                       : this->model()->data(this->model()->index(row, col)).toString());
            } else {
                res << this->model()->data(this->model()->index(row, col)).toString();
            }
        }
    }
    return res;
}

long long CalibrationRangesTableView::get_selected_id_from_row(int row) const
{
    if (this->model() && row >= 0 && row < this->model()->rowCount()) {
        return this->model()->data(this->model()->index(row, CalRangeIdColumn)).toInt();
    }
    return 0;
}

void CalibrationRangesTableView::onRowAdded(int row)
{
    if (!this->model()) return;
    this->model()->setData(this->model()->index(row, CalRangeOwnerIdColumn), _selected_unique_id, Qt::EditRole);
    this->model()->setData(this->model()->index(row, CalRangePolynomColumn), QString(), Qt::EditRole);
}

void CalibrationRangesTableView::addCustomContextMenuActions(QMenu* menu, bool hasSelection)
{
    if (hasSelection) {
        QAction* cutAct = new QAction(tr("Вырезать"), menu);
        QAction* delAct = new QAction(tr("Удалить"), menu);
        connect(cutAct, &QAction::triggered, this, &CalibrationRangesTableView::slotCut);
        connect(delAct, &QAction::triggered, this, &CalibrationRangesTableView::slotDelete);
        menu->addAction(cutAct);
        menu->addAction(delAct);
    }
}
