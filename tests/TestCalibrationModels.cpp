#include "TestCalibrationModels.h"

#include <cmath>
#include <core-mvc-lib/CalibrationPointsTableModel.h>
#include <core-mvc-lib/CalibrationRangesTableModel.h>

void TestCalibrationModels::testCalibrationPointsModelCrudAndSko()
{
    CalibrationPointsTableModel model;
    QCOMPARE(model.columnCount(), int(CalPointColumnCount));
    QCOMPARE(model.rowCount(), 0);
    QVERIFY(!model.is_modified());

    // 1. Загружаем начальные точки (y = 2*x + 1 с небольшим отклонением в одной точке)
    CalibrationPoint p1{1, 100, 1.0, 0.0, 0.0, 0.0, true,  QStringLiteral("Точка 1")};
    CalibrationPoint p2{2, 100, 3.0, 1.0, 0.0, 0.0, true,  QStringLiteral("Точка 2")};
    CalibrationPoint p3{3, 100, 5.5, 2.0, 0.0, 0.0, true,  QStringLiteral("Точка 3")};

    model.setPoints({p1, p2, p3});
    QCOMPARE(model.rowCount(), 3);
    QVERIFY(!model.is_modified());
    QCOMPARE(model.findRowById(2), 1);

    // 2. Пересчитываем СКО по полиному y = 1.0 + 2.0 * x
    // Для p3 (x = 2.0, y = 5.5): yCalc = 5.0 -> sko = 0.5, sko% = (0.5 / 5.5) * 100 ≈ 9.0909%
    model.recalculateSko({1.0, 2.0});
    QVERIFY(std::abs(model.data(model.index(0, CalPointSkoColumn)).toDouble() - 0.0) < 1e-6);
    QVERIFY(std::abs(model.data(model.index(2, CalPointSkoColumn)).toDouble() - 0.5) < 1e-6);
    QVERIFY(std::abs(model.data(model.index(2, CalPointSkoPercentageColumn)).toDouble() - (0.5 / 5.5 * 100.0)) < 1e-4);

    // 3. Редактирование ячейки через setData
    QVERIFY(model.setData(model.index(2, CalPointCommentColumn), QStringLiteral("Обновлено"), Qt::EditRole));
    QVERIFY(model.is_modified());
    QCOMPARE(model.data(model.index(2, CalPointCommentColumn)).toString(), QStringLiteral("Обновлено"));

    // 4. Вставка и удаление строки
    QVERIFY(model.insertRows(3, 1));
    QCOMPARE(model.rowCount(), 4);
    QVERIFY(model.data(model.index(3, CalPointIdColumn)).toInt() < 0); // временный отрицательный ID
    QCOMPARE(model.data(model.index(3, CalPointEnableColumn)).toBool(), true);

    QVERIFY(model.removeRows(1, 1));
    QCOMPARE(model.rowCount(), 3);
    QCOMPARE(model.findRowById(2), -1);
}

void TestCalibrationModels::testCalibrationRangesModelCrudAndVirtualValues()
{
    CalibrationRangesTableModel model;
    QCOMPARE(model.baseColumnCount(), int(CalRangeBaseColumnCount));
    QCOMPARE(model.columnCount(), int(CalRangeTotalColumnCount));
    QVERIFY(model.isVirtualColumn(CalRangeRawValueColumn));
    QVERIFY(model.isVirtualColumn(CalRangeCalibratedValueColumn));

    CalibrationRange r1{10, QStringLiteral("ch_1"), QStringLiteral("14.12.2026"), 0.0, 100.0,
                        QStringLiteral("Диапазон 1"), QStringLiteral("2,5*X + 1,0")};
    CalibrationRange r2{20, QStringLiteral("ch_2"), QStringLiteral("14.12.2026"), 0.0, 50.0,
                        QStringLiteral("Диапазон 2"), QString()};

    model.setRanges({r1, r2});
    QCOMPARE(model.rowCount(), 2);
    QVERIFY(!model.is_modified());

    // Обновление виртуальных полей по ownerId ("ch_1"): raw = 4.0 -> cal = 2.5 * 4.0 + 1.0 = 11.0
    model.updateLiveValueByOwnerId(QStringLiteral("ch_1"), 4.0);
    QVERIFY(std::abs(model.data(model.index(0, CalRangeRawValueColumn)).toDouble() - 4.0) < 1e-4);
    QVERIFY(std::abs(model.data(model.index(0, CalRangeCalibratedValueColumn)).toDouble() - 11.0) < 1e-4);

    // Обновление виртуальных полей по индексу строки через update_virtual_data (без полинома -> cal == raw)
    model.updateVirtualData(1, 7.25);
    QVERIFY(std::abs(model.data(model.index(1, CalRangeRawValueColumn)).toDouble() - 7.25) < 1e-4);
    QVERIFY(std::abs(model.data(model.index(1, CalRangeCalibratedValueColumn)).toDouble() - 7.25) < 1e-4);

    // Виртуальные колонки не редактируются через setData
    QVERIFY(!model.setData(model.index(0, CalRangeCalibratedValueColumn), 99.0, Qt::EditRole));

    // Вставка и удаление диапазона
    QVERIFY(model.insertRows(2, 1));
    QCOMPARE(model.rowCount(), 3);
    QVERIFY(model.is_modified());
    QVERIFY(model.removeRows(2, 1));
    QCOMPARE(model.rowCount(), 2);
}

void TestCalibrationModels::testPersistenceHandlersSelectAndSave()
{
    CalibrationPointsTableModel ptsModel;
    int selectCalls = 0;
    int saveCalls   = 0;

    ptsModel.setPersistenceHandlers(
        [&]() {
            ++selectCalls;
            ptsModel.setPoints({CalibrationPoint{5, 1, 10.0, 2.0, 0.0, 0.0, true, QStringLiteral("Loaded")}});
        },
        [&]() -> bool {
            ++saveCalls;
            return true;
        });

    ptsModel.select();
    QCOMPARE(selectCalls, 1);
    QCOMPARE(ptsModel.rowCount(), 1);
    QCOMPARE(ptsModel.data(ptsModel.index(0, CalPointCommentColumn)).toString(), QStringLiteral("Loaded"));

    ptsModel.set_modified(true);
    QVERIFY(ptsModel.save());
    QCOMPARE(saveCalls, 1);
    QVERIFY(!ptsModel.is_modified());
}
