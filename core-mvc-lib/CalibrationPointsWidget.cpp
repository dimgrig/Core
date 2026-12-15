#include "CalibrationPointsWidget.h"

#include <QGridLayout>
#include <QHeaderView>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

#include <core-lib/Approximation.h>
#include <core-lib/Logger.h>
#include <core-utils-lib/functions.h>
#include <core-widgets-lib/aqp.h>

#include "TableShortcutHandler.h"

CalibrationPointsWidget::CalibrationPointsWidget(const QString& plotSettingsPrefix, QWidget* parent)
    : QWidget(parent)
{
    m_model     = new CalibrationPointsTableModel(this);
    m_delegate  = new CalibrationPointsItemDelegate(this);
    m_tableView = new CalibrationPointsTableView(this);
    m_editBar   = new EditBar(this);
    m_sbPolynom = new QSpinBox(this);
    m_tbCalc    = new QToolButton(this);
    m_plot      = new CustomPlotCalibration(plotSettingsPrefix, this);
    m_splitter  = new QSplitter(Qt::Horizontal, this);

    setupUI();
    connectSignals();
}

CalibrationPointsWidget::~CalibrationPointsWidget()
{
    if (m_tableView) {
        m_tableView->close();
    }
}

void CalibrationPointsWidget::setDecimals(int decimals)
{
    m_decimals = decimals;
    if (m_delegate)  m_delegate->setDecimals(decimals);
    if (m_tableView) m_tableView->setDecimals(decimals);
}

void CalibrationPointsWidget::setEditable(bool editable)
{
    if (m_model)     m_model->set_editable(editable);
    if (m_tableView) m_tableView->set_editable(editable);
    if (m_editBar)   m_editBar->setEnabled(editable);
    if (m_tbCalc)    m_tbCalc->setEnabled(editable);
}

void CalibrationPointsWidget::setPoints(const QList<CalibrationPoint>& points)
{
    m_model->setPoints(points);
}

void CalibrationPointsWidget::setPolynomString(const QString& polynomStr)
{
    m_polynomStr = polynomStr;
    if (polynomStr.trimmed().isEmpty()) {
        clearPlot();
        return;
    }

    const int order = determine_polynom_order(polynomStr.toStdString().c_str());
    if (order < 1) {
        clearPlot();
        return;
    }

    m_sbPolynom->setValue(order);

    std::vector<double> x_v, y_v;
    m_tableView->get_calibration_vectors(x_v, y_v);
    if (x_v.empty() || y_v.empty()) {
        clearPlot();
        return;
    }

    calculate();
}

void CalibrationPointsWidget::clearPlot()
{
    if (m_plot) {
        m_plot->set_cp_data({}, {});
        m_plot->rescale();
    }
}

void CalibrationPointsWidget::setupUI()
{
    m_editBar->setButtonVisible(EditBar::Button::Add, true);
    m_editBar->setButtonVisible(EditBar::Button::AddBefore, true);
    m_editBar->setButtonVisible(EditBar::Button::AddAfter, true);
    m_editBar->setButtonVisible(EditBar::Button::Copy, true);
    m_editBar->setButtonVisible(EditBar::Button::Cut, true);
    m_editBar->setButtonVisible(EditBar::Button::Paste, true);
    m_editBar->setButtonVisible(EditBar::Button::PasteBefore, true);
    m_editBar->setButtonVisible(EditBar::Button::PasteAfter, true);
    m_editBar->setButtonVisible(EditBar::Button::Delete, true);
    m_editBar->setButtonVisible(EditBar::Button::Save, true);
    m_editBar->setButtonVisible(EditBar::Button::Print, false);
    m_editBar->setButtonVisible(EditBar::Button::Export, false);
    m_editBar->setButtonVisible(EditBar::Button::Cancel, false);
    m_editBar->setButtonVisible(EditBar::Button::Ok, false);
    m_editBar->setButtonVisible(EditBar::Button::Custom1, false);
    m_editBar->setButtonVisible(EditBar::Button::Custom2, false);
    m_editBar->setButtonVisible(EditBar::Button::Custom3, false);
    m_editBar->tb_save->setEnabled(false);

    // Левая панель: выбор степени полинома + график
    QWidget* plotPanel = new QWidget(this);
    QGridLayout* plotLayout = new QGridLayout(plotPanel);
    m_sbPolynom->setMinimum(1);
    m_sbPolynom->setMaximum(20);
    m_sbPolynom->setPrefix(tr("Степень полинома  "));
    m_sbPolynom->setValue(1);
    m_polynomOrder = 2;

    m_tbCalc->setText(tr("Рассчитать"));

    plotLayout->addWidget(m_sbPolynom, 0, 0);
    plotLayout->addWidget(m_tbCalc, 0, 2);
    plotLayout->addWidget(m_plot, 1, 0, 1, 3);

    // Правая панель: панель редактирования + таблица точек
    QWidget* tablePanel = new QWidget(this);
    QVBoxLayout* tableLayout = new QVBoxLayout(tablePanel);
    tableLayout->setContentsMargins(0, 0, 0, 0);
    tableLayout->addWidget(m_editBar);
    tableLayout->addWidget(m_tableView);

    m_tableView->setObjectName("calibration_points_table_view");
    m_tableView->setModel(m_model);
    m_tableView->setColumnHidden(CalPointIdColumn, true);
    m_tableView->setColumnHidden(CalPointMainIdColumn, true);
    m_tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableView->setItemDelegate(m_delegate);
    m_tableView->setEditTriggers(QAbstractItemView::AllEditTriggers);
    m_tableView->horizontalHeader()->setStretchLastSection(true);
    m_tableView->resizeColumnsToContents();

    tsh.registerTableView(m_tableView);
    m_tableView->set_editable(true);

    m_splitter->addWidget(plotPanel);
    m_splitter->addWidget(tablePanel);

    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->addWidget(m_splitter);
    setLayout(mainLayout);
}

void CalibrationPointsWidget::connectSignals()
{
    connect(m_sbPolynom, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int val) {
        m_polynomOrder = val + 1;
    });
    connect(m_tbCalc, &QToolButton::clicked, this, &CalibrationPointsWidget::calculate);

    connect(m_editBar->tb_add, &QToolButton::clicked, m_tableView, &CalibrationPointsTableView::slotAddAfter);
    connect(m_editBar->tb_add_before, &QToolButton::clicked, m_tableView, &CalibrationPointsTableView::slotAddBefore);
    connect(m_editBar->tb_add_after, &QToolButton::clicked, m_tableView, &CalibrationPointsTableView::slotAddAfter);
    connect(m_editBar->tb_copy, &QToolButton::clicked, m_tableView, &CalibrationPointsTableView::slotCopy);
    connect(m_editBar->tb_cut, &QToolButton::clicked, m_tableView, &CalibrationPointsTableView::slotCut);
    connect(m_editBar->tb_paste, &QToolButton::clicked, m_tableView, &CalibrationPointsTableView::slotPaste);
    connect(m_editBar->tb_paste_before, &QToolButton::clicked, m_tableView, &CalibrationPointsTableView::slotInsertBefore);
    connect(m_editBar->tb_paste_after, &QToolButton::clicked, m_tableView, &CalibrationPointsTableView::slotInsertAfter);
    connect(m_editBar->tb_delete, &QToolButton::clicked, m_tableView, &CalibrationPointsTableView::slotDelete);

    connect(m_tableView->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, [this](const QItemSelection& selected, const QItemSelection&) {
                const bool hasSel = !selected.empty();
                m_editBar->tb_add_before->setEnabled(hasSel);
                m_editBar->tb_add_after->setEnabled(hasSel);
                m_editBar->tb_copy->setEnabled(hasSel);
                m_editBar->tb_cut->setEnabled(hasSel);
                m_editBar->tb_paste_before->setEnabled(hasSel);
                m_editBar->tb_paste_after->setEnabled(hasSel);
                m_editBar->tb_delete->setEnabled(hasSel);
            });

    connect(m_model, &BaseVirtualTableModel::modified, this, [this](bool mod) {
        m_editBar->tb_save->setEnabled(mod);
        emit pointsModified(mod);
    });

    connect(m_editBar->tb_save, &QToolButton::clicked, this, [this]() {
        m_model->set_modified(false);
        m_editBar->tb_save->setEnabled(false);
        emit saveRequested();
    });

    connect(m_tableView, &BaseEditTableView::save, this, [this]() {
        m_editBar->tb_save->setEnabled(true);
        m_editBar->tb_save->click();
    });
}

void CalibrationPointsWidget::calculate()
{
    std::vector<double> x_v, y_v, polynom_v;
    m_tableView->get_calibration_vectors(x_v, y_v);

    QString err;
    Approximation appr(m_polynomOrder - 1, x_v, y_v, &err);
    appr.get_polynom(polynom_v);

    if (polynom_v.empty() || polynom_v.size() != static_cast<size_t>(m_polynomOrder)) {
        if (!err.isEmpty()) {
            AQP::warning(this, tr("Ошибка расчёта"), err);
        }
        return;
    }

    QString polynomStr = QString::fromStdString(polynom_to_string(polynom_v, m_decimals));
    polynomStr.replace('.', ',');
    m_polynomStr = polynomStr;

    m_model->recalculateSko(polynom_v);
    updatePlot(x_v, y_v, polynom_v);

    emit polynomCalculated(m_polynomStr, polynom_v);
}

void CalibrationPointsWidget::updatePlot(const std::vector<double>& x_v,
                                         const std::vector<double>& y_v,
                                         const std::vector<double>& polynom_v)
{
    if (x_v.empty() || y_v.empty() || polynom_v.empty()) {
        clearPlot();
        return;
    }

    QCPDataContainer<QCPGraphData> pointsData;
    QCPDataContainer<QCPGraphData> curveData;

    for (size_t i = 0; i < x_v.size(); ++i) {
        QCPGraphData pt;
        pt.key = x_v[i];
        pt.value = y_v[i];
        pointsData.add(pt);
    }

    const int percentageGap = 25;
    const int scale = 1000;

    double maxVal = *std::max_element(x_v.begin(), x_v.end());
    double minVal = *std::min_element(x_v.begin(), x_v.end());

    if (maxVal > 0) maxVal += maxVal / percentageGap;
    else            maxVal -= minVal / percentageGap;

    if (minVal > 0) minVal -= maxVal / percentageGap;
    else            minVal += minVal / percentageGap;

    const int iMin = static_cast<int>(minVal * scale);
    const int iMax = static_cast<int>(maxVal * scale);
    const int step = std::max(1, (iMax - iMin) / 2000);

    for (int i = iMin; i < iMax; i += step) {
        QCPGraphData pt;
        pt.key = static_cast<double>(i) / scale;
        pt.value = 0.0;
        for (size_t j = 0; j < polynom_v.size(); ++j) {
            pt.value += std::pow(pt.key, static_cast<double>(j)) * polynom_v[j];
        }
        curveData.add(pt);
    }

    m_plot->set_cp_data(pointsData, curveData);
    m_plot->rescale();
}
