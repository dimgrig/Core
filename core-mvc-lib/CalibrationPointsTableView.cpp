#include "CalibrationPointsTableView.h"

#include <QAction>
#include <QMenu>
#include <QPointer>
#include <cfloat>

#include <core-widgets-lib/aqp.h>

CalibrationPointsTableView::CalibrationPointsTableView(QWidget *parent)
    : BaseEditTableView(parent)
{
}

void CalibrationPointsTableView::check_calibration_range_id()
{
    if (!this->model()) return;
    for (int row = 0; row < this->model()->rowCount(); ++row) {
        const long long rangeId = this->model()->data(this->model()->index(row, CalPointMainIdColumn), Qt::DisplayRole).toLongLong();
        if ((rangeId <= 0) || (rangeId != this->_selected_calibration_range_id)) {
            this->model()->setData(this->model()->index(row, CalPointMainIdColumn), this->_selected_calibration_range_id, Qt::EditRole);
        }
    }
}

void CalibrationPointsTableView::get_calibration_table(QVector<QVector<QString>>& table_data) const
{
    get_table_data(table_data,
                   { CalPointIdColumn, CalPointMainIdColumn, CalPointEnableColumn, CalPointCommentColumn },
                   CalPointEnableColumn);
}

void CalibrationPointsTableView::get_calibration_vectors(std::vector<double>& x_v, std::vector<double>& y_v) const
{
    get_column_vectors(CalPointXColumn, CalPointYColumn, x_v, y_v, CalPointEnableColumn);
}

void CalibrationPointsTableView::onRowAdded(int row)
{
    if (!this->model()) return;
    this->model()->setData(this->model()->index(row, CalPointMainIdColumn), this->_selected_calibration_range_id, Qt::EditRole);
    this->model()->setData(this->model()->index(row, CalPointEnableColumn), true, Qt::EditRole);
}

void CalibrationPointsTableView::addCustomHeaderActions(QMenu* menu, int logicalIndex)
{
    QAction* countAct = new QAction(tr("Задать количество точек"), menu);
    countAct->setData(-1);
    menu->addAction(countAct);
    connect(countAct, &QAction::triggered, this, &CalibrationPointsTableView::autoset_row_count);

    if (logicalIndex == CalPointYColumn) {
        QAction* yAct = new QAction(tr("Задать значения"), menu);
        yAct->setData(-1);
        menu->addAction(yAct);
        connect(yAct, &QAction::triggered, this, &CalibrationPointsTableView::autoset_y_value);
    }
}

void CalibrationPointsTableView::autoset_row_count()
{
    this->fetch_model();
    if (!this->model()) return;
    const int current_row_count = this->model()->rowCount();

    QPointer<CalibrationPointsTableView> self(this);
    AQP::getIntAsync(this, tr("Задание количества точек"), tr("Введите количество точек:"),
                     5, 0, 100, 1,
                     [self, current_row_count](int desired_row_count, bool ok) {
                         if (!self || !ok || !self->model() || desired_row_count <= current_row_count) return;

                         const int rows_to_add = desired_row_count - current_row_count;
                         if (self->model()->insertRows(current_row_count, rows_to_add)) {
                             for (int row = current_row_count; row < self->model()->rowCount(); ++row) {
                                 self->model()->setData(self->model()->index(row, CalPointMainIdColumn), self->_selected_calibration_range_id, Qt::EditRole);
                                 self->model()->setData(self->model()->index(row, CalPointEnableColumn), true, Qt::EditRole);
                                 self->model()->setData(self->model()->index(row, CalPointYColumn), 0.0, Qt::EditRole);
                                 self->model()->setData(self->model()->index(row, CalPointXColumn), 0.0, Qt::EditRole);
                                 self->model()->setData(self->model()->index(row, CalPointSkoColumn), 0.0, Qt::EditRole);
                                 self->model()->setData(self->model()->index(row, CalPointSkoPercentageColumn), 0.0, Qt::EditRole);
                             }
                         }
                     });
}

void CalibrationPointsTableView::autoset_y_value()
{
    this->fetch_model();
    if (!this->model()) return;

    QAction* action = qobject_cast<QAction*>(sender());
    if (!action) return;

    const int i = action->data().toInt();
    const int rowCount = this->model()->rowCount();
    if (i == -1) {
        QPointer<CalibrationPointsTableView> self(this);
        AQP::getDoubleAsync(this,
                            tr("Задание значений"),
                            tr("Выбор начального значения:"),
                            1.0,
                            -DBL_MAX,
                            DBL_MAX,
                            m_decimals,
                            [self, rowCount](double value_init, bool ok) {
                                if (!self || !ok || !self->model()) return;

                                AQP::getDoubleAsync(self,
                                                    tr("Задание значений"),
                                                    tr("Выбор шага задания:"),
                                                    1.0,
                                                    -DBL_MAX,
                                                    DBL_MAX,
                                                    self->m_decimals,
                                                    [self, rowCount, value_init](double value_step, bool ok2) {
                                                        if (!self || !ok2 || !self->model()) return;

                                                        const int rows = qMin(rowCount, self->model()->rowCount());
                                                        for (int row = 0; row < rows; ++row) {
                                                            const double value = value_init + row * value_step;
                                                            self->model()->setData(self->model()->index(row, CalPointYColumn), value, Qt::EditRole);
                                                        }
                                                        self->view_repaint();
                                                    });
                            });
    }
}
