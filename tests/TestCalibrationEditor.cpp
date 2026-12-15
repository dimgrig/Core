#include "TestCalibrationEditor.h"

#include <QCheckBox>
#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QLineEdit>
#include <QSignalSpy>
#include <QStandardItemModel>
#include <QStyleOptionViewItem>
#include <QTableView>
#include <QToolButton>
#include <cmath>

#include <core-mvc-lib/CalibrationDelegate.h>
#include <core-mvc-lib/CalibrationPointsItemDelegate.h>
#include <core-mvc-lib/CalibrationPointsTableModel.h>
#include <core-mvc-lib/CalibrationPointsTableView.h>
#include <core-mvc-lib/CalibrationPointsWidget.h>
#include <core-mvc-lib/CalibrationRangesDialog.h>
#include <core-mvc-lib/CalibrationRangesItemDelegate.h>
#include <core-mvc-lib/CalibrationRangesTableModel.h>
#include <core-mvc-lib/CalibrationRangesTableView.h>

void TestCalibrationEditor::testCalibrationPointsViewAndDelegate()
{
    CalibrationPointsTableModel model;
    CalibrationPointsTableView view;
    CalibrationPointsItemDelegate delegate;
    delegate.setDecimals(3);

    view.setModel(&model);
    view.setItemDelegate(&delegate);
    view.set_editable(true);
    view.set_selected_calibration_range_id(42);

    // 1. Добавляем 3 точки через представление
    view.slotAddAfter();
    view.slotAddAfter();
    view.slotAddAfter();
    QCOMPARE(model.rowCount(), 3);

    // Проверяем автопривязку mainId == 42 и enable == true
    for (int r = 0; r < 3; ++r) {
        QCOMPARE(model.data(model.index(r, CalPointMainIdColumn)).toLongLong(), 42LL);
        QCOMPARE(model.data(model.index(r, CalPointEnableColumn)).toBool(), true);
    }

    // Заполняем координаты (вторую точку отключаем)
    model.setData(model.index(0, CalPointXColumn), 1.0, Qt::EditRole);
    model.setData(model.index(0, CalPointYColumn), 2.5, Qt::EditRole);

    model.setData(model.index(1, CalPointXColumn), 5.0, Qt::EditRole);
    model.setData(model.index(1, CalPointYColumn), 99.0, Qt::EditRole);
    model.setData(model.index(1, CalPointEnableColumn), false, Qt::EditRole);

    model.setData(model.index(2, CalPointXColumn), 3.0, Qt::EditRole);
    model.setData(model.index(2, CalPointYColumn), 7.5, Qt::EditRole);

    // 2. get_calibration_vectors должен вернуть только 2 включённые точки
    std::vector<double> xv, yv;
    view.get_calibration_vectors(xv, yv);
    QCOMPARE(xv.size(), size_t(2));
    QCOMPARE(yv.size(), size_t(2));
    QVERIFY(std::abs(xv[0] - 1.0) < 1e-6);
    QVERIFY(std::abs(yv[0] - 2.5) < 1e-6);
    QVERIFY(std::abs(xv[1] - 3.0) < 1e-6);
    QVERIFY(std::abs(yv[1] - 7.5) < 1e-6);

    // 3. Проверяем работу CalibrationPointsItemDelegate (X, Enable, Comment)
    QStyleOptionViewItem opt;
    QWidget dummyParent;

    QWidget* xEditor = delegate.createEditor(&dummyParent, opt, model.index(0, CalPointXColumn));
    auto* dsb = qobject_cast<QDoubleSpinBox*>(xEditor);
    QVERIFY(dsb != nullptr);
    QCOMPARE(dsb->decimals(), 3);
    delegate.setEditorData(dsb, model.index(0, CalPointXColumn));
    QVERIFY(std::abs(dsb->value() - 1.0) < 1e-6);
    dsb->setValue(1.75);
    delegate.setModelData(dsb, &model, model.index(0, CalPointXColumn));
    QVERIFY(std::abs(model.data(model.index(0, CalPointXColumn)).toDouble() - 1.75) < 1e-6);

    QWidget* enEditor = delegate.createEditor(&dummyParent, opt, model.index(1, CalPointEnableColumn));
    auto* cb = qobject_cast<QCheckBox*>(enEditor);
    QVERIFY(cb != nullptr);
    delegate.setEditorData(cb, model.index(1, CalPointEnableColumn));
    QCOMPARE(cb->isChecked(), false);
    cb->setChecked(true);
    delegate.setModelData(cb, &model, model.index(1, CalPointEnableColumn));
    QCOMPARE(model.data(model.index(1, CalPointEnableColumn)).toBool(), true);

    QWidget* cmtEditor = delegate.createEditor(&dummyParent, opt, model.index(0, CalPointCommentColumn));
    auto* le = qobject_cast<QLineEdit*>(cmtEditor);
    QVERIFY(le != nullptr);
    le->setText(QStringLiteral("Точка А"));
    delegate.setModelData(le, &model, model.index(0, CalPointCommentColumn));
    QCOMPARE(model.data(model.index(0, CalPointCommentColumn)).toString(), QStringLiteral("Точка А"));
}

void TestCalibrationEditor::testCalibrationRangesViewAndDelegate()
{
    CalibrationRangesTableModel model;
    CalibrationRangesTableView view;
    CalibrationRangesItemDelegate delegate;

    view.setModel(&model);
    view.setItemDelegate(&delegate);
    view.set_editable(true);
    view.set_selected_unique_id(QStringLiteral("dev1_ch2"));

    // 1. Добавляем диапазон и проверяем автопривязку ownerId
    model.insertRows(0, 1);
    view.check_unique_id();
    QCOMPARE(model.data(model.index(0, CalRangeOwnerIdColumn)).toString(), QStringLiteral("dev1_ch2"));

    // 2. Выделяем строку и проверяем запись/чтение полинома
    view.selectRow(0);
    view.set_polynom_str(QStringLiteral("1,5*X + 0,2"));
    QCOMPARE(view.get_polynom_str(), QStringLiteral("1,5*X + 0,2"));

    // 3. Проверяем делегат диапазонов (Min, Date, Comment)
    QStyleOptionViewItem opt;
    QWidget dummyParent;

    QWidget* minEditor = delegate.createEditor(&dummyParent, opt, model.index(0, CalRangeMinColumn));
    auto* dsb = qobject_cast<QDoubleSpinBox*>(minEditor);
    QVERIFY(dsb != nullptr);
    dsb->setValue(-10.5);
    delegate.setModelData(dsb, &model, model.index(0, CalRangeMinColumn));
    QVERIFY(std::abs(model.data(model.index(0, CalRangeMinColumn)).toDouble() - (-10.5)) < 1e-6);

    QWidget* dateEditor = delegate.createEditor(&dummyParent, opt, model.index(0, CalRangeDateColumn));
    auto* de = qobject_cast<QDateEdit*>(dateEditor);
    QVERIFY(de != nullptr);
    de->setDate(QDate(2026, 12, 15));
    delegate.setModelData(de, &model, model.index(0, CalRangeDateColumn));
    QCOMPARE(model.data(model.index(0, CalRangeDateColumn)).toString(), QStringLiteral("15.12.2026"));
}

void TestCalibrationEditor::testCalibrationRangesDialogSelectionAndReset()
{
    CalibrationRangesTableModel rangesModel;
    rangesModel.setRanges({
        CalibrationRange{10, QStringLiteral("owner_A"), QStringLiteral("01.12.2026"), 0.0, 50.0,
                         QStringLiteral("Калибровка A1"), QStringLiteral("2*X")},
        CalibrationRange{11, QStringLiteral("owner_A"), QStringLiteral("10.12.2026"), 0.0, 100.0,
                         QStringLiteral("Калибровка A2"), QStringLiteral("3*X + 1")},
        CalibrationRange{20, QStringLiteral("owner_B"), QStringLiteral("12.12.2026"), 0.0, 10.0,
                         QStringLiteral("Калибровка B1"), QStringLiteral("5*X")}
    });

    CalibrationRangesDialog dialog(&rangesModel, false);
    dialog.setUniqueId(QStringLiteral("owner_A"));
    dialog.setSelectedCalibrationRange(QStringLiteral("Калибровка A2"), QStringLiteral("3*X + 1"));

    QCOMPARE(dialog.get_selected_calibration_id(), 11);
    QCOMPARE(dialog.get_selected_polynom_str(), QStringLiteral("3*X + 1"));
    QVERIFY(!dialog.isResetSelected());

    // Проверяем кнопку «Очистить калибровку» (tb_custom1 в EditBar)
    auto* editBar = dialog.findChild<EditBar*>();
    QVERIFY(editBar != nullptr);
    QVERIFY(editBar->tb_custom1 != nullptr);
    editBar->tb_custom1->click();
    QVERIFY(dialog.isResetSelected());
    QCOMPARE(dialog.get_selected_calibration_id(), -999);
}

void TestCalibrationEditor::testCalibrationPointsWidgetCalculate()
{
    CalibrationPointsWidget widget(QStringLiteral("TestCalPointsPlot_"));
    widget.setDecimals(2);
    widget.setEditable(true);

    // Задаём 3 точки на прямой y = 2*x + 1
    widget.setPoints({
        CalibrationPoint{1, 1, 1.0, 0.0, 0.0, 0.0, true, QStringLiteral("P0")},
        CalibrationPoint{2, 1, 3.0, 1.0, 0.0, 0.0, true, QStringLiteral("P1")},
        CalibrationPoint{3, 1, 5.0, 2.0, 0.0, 0.0, true, QStringLiteral("P2")}
    });

    QSignalSpy calcSpy(&widget, &CalibrationPointsWidget::polynomCalculated);
    widget.calculate();

    QCOMPARE(calcSpy.count(), 1);
    const QString polyStr = calcSpy.last().at(0).toString();
    QVERIFY(!polyStr.isEmpty());
    QCOMPARE(widget.polynomString(), polyStr);

    // Проверяем, что СКО пересчиталось и равно 0 для идеальной прямой
    for (int r = 0; r < 3; ++r) {
        QVERIFY(std::abs(widget.model()->data(widget.model()->index(r, CalPointSkoColumn)).toDouble()) < 1e-6);
    }
}
