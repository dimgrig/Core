#include "CalibrationRangesDialog.h"

#include <QCoreApplication>
#include <QHeaderView>
#include <QProgressDialog>
#include <QToolButton>
#include <QVBoxLayout>

#include <core-widgets-lib/IconManager.h>

#include "DoubleSpinBoxDelegate.h"
#include "EditBar.h"
#include "LineEditDelegate.h"

CalibrationRangesDialog::CalibrationRangesDialog(QAbstractItemModel* rangesModel,
                                                 bool fetchAllRows,
                                                 QWidget* parent)
    : QDialog(parent)
    , _calibration_ranges_model(rangesModel)
{
    this->setMinimumSize(QSize(1000, 480));
    this->setWindowTitle(tr("Выбор калибровки"));

    this->_calibration_ranges_proxy_model = new StringIdProxyModel(CalRangeOwnerIdColumn, this);
    this->_calibration_ranges_proxy_model->setSourceModel(this->_calibration_ranges_model);

    if (fetchAllRows && _calibration_ranges_model) {
        QProgressDialog progress(tr("Загрузка данных..."), tr("Отмена"), 0, 0, parent);
        progress.setWindowModality(Qt::WindowModal);
        progress.setValue(_calibration_ranges_model->rowCount());
        progress.show();

        while (_calibration_ranges_model->canFetchMore(QModelIndex())) {
            _calibration_ranges_model->fetchMore(QModelIndex());
            QCoreApplication::processEvents();
            progress.setValue(_calibration_ranges_model->rowCount());
            if (progress.wasCanceled()) break;
        }
    }

    _calibration_ranges_table_view = new QTableView(this);
    _calibration_ranges_table_view->setModel(this->_calibration_ranges_proxy_model);
    _calibration_ranges_table_view->setColumnHidden(CalRangeIdColumn, true);
    _calibration_ranges_table_view->setColumnHidden(CalRangeOwnerIdColumn, true);
    _calibration_ranges_table_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    _calibration_ranges_table_view->setSelectionMode(QAbstractItemView::SingleSelection);
    _calibration_ranges_table_view->resizeColumnsToContents();
    _calibration_ranges_table_view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    _calibration_ranges_table_view->horizontalHeader()->setStretchLastSection(true);
    _calibration_ranges_table_view->setContextMenuPolicy(Qt::CustomContextMenu);
    _calibration_ranges_table_view->horizontalHeader()->setContextMenuPolicy(Qt::CustomContextMenu);

    _calibration_ranges_table_view->setItemDelegateForColumn(CalRangeMinColumn,
                                                             new DoubleSpinBoxDelegate(_calibration_ranges_table_view));
    _calibration_ranges_table_view->setItemDelegateForColumn(CalRangeMaxColumn,
                                                             new DoubleSpinBoxDelegate(_calibration_ranges_table_view));
    _calibration_ranges_table_view->setItemDelegateForColumn(CalRangeCommentColumn,
                                                             new LineEditDelegate(_calibration_ranges_table_view));

    auto* edit_bar = new EditBar(this);
    edit_bar->setButtonVisible(EditBar::Button::Add, false);
    edit_bar->setButtonVisible(EditBar::Button::AddBefore, false);
    edit_bar->setButtonVisible(EditBar::Button::AddAfter, false);
    edit_bar->setButtonVisible(EditBar::Button::Copy, false);
    edit_bar->setButtonVisible(EditBar::Button::Cut, false);
    edit_bar->setButtonVisible(EditBar::Button::Paste, false);
    edit_bar->setButtonVisible(EditBar::Button::PasteBefore, false);
    edit_bar->setButtonVisible(EditBar::Button::PasteAfter, false);
    edit_bar->setButtonVisible(EditBar::Button::Delete, false);
    edit_bar->setButtonVisible(EditBar::Button::Save, false);
    edit_bar->setButtonVisible(EditBar::Button::Print, false);
    edit_bar->setButtonVisible(EditBar::Button::Export, false);
    edit_bar->setButtonVisible(EditBar::Button::Cancel, true);
    edit_bar->setButtonVisible(EditBar::Button::Ok, true);
    edit_bar->setButtonVisible(EditBar::Button::Custom1, true);
    edit_bar->setButtonVisible(EditBar::Button::Custom2, false);
    edit_bar->setButtonVisible(EditBar::Button::Custom3, false);
    edit_bar->disable_separators();

    edit_bar->tb_custom1->setText(tr("Очистить калибровку"));
    edit_bar->tb_custom1->setIcon(ICON_CLEAN);
    edit_bar->tb_custom1->setToolTip(tr("Очистить калибровку"));
    edit_bar->tb_save->setEnabled(false);

    auto* v_layout = new QVBoxLayout(this);
    v_layout->addWidget(edit_bar);
    v_layout->addWidget(_calibration_ranges_table_view);

    connect(edit_bar->tb_cancel, &QToolButton::clicked, this, &QDialog::reject);
    connect(edit_bar->tb_ok, &QToolButton::clicked, this, &QDialog::accept);
    connect(edit_bar->tb_custom1, &QToolButton::clicked, this, [this]() {
        this->_reset_selected = true;
        if (_calibration_ranges_table_view)
            _calibration_ranges_table_view->clearSelection();
        this->accept();
    });

    connect(_calibration_ranges_table_view, &QTableView::doubleClicked, this, &CalibrationRangesDialog::accept);
}

void CalibrationRangesDialog::setUniqueId(const QString& uniqueId)
{
    this->_calibration_ranges_proxy_model->setId(uniqueId);
}

void CalibrationRangesDialog::setSelectedCalibrationRange(const QString& calibrationRangeComment,
                                                          const QString& calibrationRangePolynom)
{
    int selected_row = -1;
    for (int row = 0; row < this->_calibration_ranges_proxy_model->rowCount(); ++row) {
        const QString comment = this->_calibration_ranges_proxy_model->data(
                                                                         this->_calibration_ranges_proxy_model->index(row, CalRangeCommentColumn)).toString();
        const QString polynom = this->_calibration_ranges_proxy_model->data(
                                                                         this->_calibration_ranges_proxy_model->index(row, CalRangePolynomColumn)).toString();
        if (calibrationRangeComment == comment && calibrationRangePolynom == polynom) {
            selected_row = row;
            break;
        }
    }

    if (selected_row != -1) {
        this->_calibration_ranges_table_view->selectRow(selected_row);
    }
}

int CalibrationRangesDialog::get_selected_calibration_id() const
{
    if (!_calibration_ranges_table_view || !_calibration_ranges_table_view->selectionModel()->hasSelection())
        return -999;

    const int selected_row = _calibration_ranges_table_view->currentIndex().row();
    return this->_calibration_ranges_proxy_model->data(
                                                    this->_calibration_ranges_proxy_model->index(selected_row, CalRangeIdColumn)).toInt();
}

QString CalibrationRangesDialog::get_selected_polynom_str() const
{
    if (!_calibration_ranges_table_view || !_calibration_ranges_table_view->selectionModel()->hasSelection())
        return QString();

    const int selected_row = _calibration_ranges_table_view->currentIndex().row();
    return this->_calibration_ranges_proxy_model->data(
                                                    this->_calibration_ranges_proxy_model->index(selected_row, CalRangePolynomColumn)).toString();
}
