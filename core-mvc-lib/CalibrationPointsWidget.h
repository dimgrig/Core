#ifndef CORE_CALIBRATION_POINTS_WIDGET_H
#define CORE_CALIBRATION_POINTS_WIDGET_H

#include <QWidget>
#include <QSpinBox>
#include <QSplitter>
#include <QToolButton>
#include <vector>

#include <core-plot-lib/CustomPlotCalibration.h>
#include "CalibrationPoint.h"
#include "CalibrationPointsItemDelegate.h"
#include "CalibrationPointsTableModel.h"
#include "CalibrationPointsTableView.h"
#include "EditBar.h"
#include "core-mvc-lib-global.h"

class CORE_MVC_LIB_EXPORT CalibrationPointsWidget : public QWidget {
    Q_OBJECT
public:
    explicit CalibrationPointsWidget(const QString& plotSettingsPrefix = QStringLiteral("CalibrationPoints_"),
                                     QWidget* parent = nullptr);
    ~CalibrationPointsWidget() override;

    void setDecimals(int decimals);
    int decimals() const { return m_decimals; }

    void setEditable(bool editable);
    void setPoints(const QList<CalibrationPoint>& points);
    const QList<CalibrationPoint>& points() const { return m_model->points(); }

    void setPolynomString(const QString& polynomStr);
    QString polynomString() const { return m_polynomStr; }

    CalibrationPointsTableModel* model() const { return m_model; }
    CalibrationPointsTableView* tableView() const { return m_tableView; }
    EditBar* editBar() const { return m_editBar; }
    CustomPlotCalibration* plot() const { return m_plot; }

public slots:
    void calculate();
    void clearPlot();

signals:
    void polynomCalculated(const QString& polynomStr, const std::vector<double>& coeffs);
    void saveRequested();
    void pointsModified(bool modified);

private:
    void setupUI();
    void connectSignals();
    void updatePlot(const std::vector<double>& x_v,
                    const std::vector<double>& y_v,
                    const std::vector<double>& polynom_v);

    CalibrationPointsTableModel*        m_model     = nullptr;
    CalibrationPointsItemDelegate* m_delegate  = nullptr;
    CalibrationPointsTableView*    m_tableView = nullptr;
    EditBar*                       m_editBar   = nullptr;
    QSpinBox*                      m_sbPolynom = nullptr;
    QToolButton*                   m_tbCalc    = nullptr;
    CustomPlotCalibration*         m_plot      = nullptr;
    QSplitter*                     m_splitter  = nullptr;

    QString m_polynomStr;
    int m_polynomOrder = 1; // количество коэффициентов (степень + 1)
    int m_decimals = 4;
};

#endif // CORE_CALIBRATION_POINTS_WIDGET_H
