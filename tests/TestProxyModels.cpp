#include "TestProxyModels.h"

#include <QStandardItemModel>
#include <core-mvc-lib/NumericIdProxyModel.h>
#include <core-mvc-lib/StringIdProxyModel.h>
#include <core-mvc-lib/TextFilterProxyModel.h>

void TestProxyModels::testNumericIdProxyModel()
{
    QStandardItemModel src(4, 2);
    src.setData(src.index(0, 0), 10); src.setData(src.index(0, 1), QStringLiteral("Dev10_A"));
    src.setData(src.index(1, 0), 20); src.setData(src.index(1, 1), QStringLiteral("Dev20_A"));
    src.setData(src.index(2, 0), 10); src.setData(src.index(2, 1), QStringLiteral("Dev10_B"));
    src.setData(src.index(3, 0), 0);  src.setData(src.index(3, 1), QStringLiteral("NewUnsaved"));

    NumericIdProxyModel proxy(0);
    proxy.setSourceModel(&src);

    // По умолчанию id == -1: проходит только строка с rowId == 0
    QCOMPARE(proxy.rowCount(), 1);
    QCOMPARE(proxy.data(proxy.index(0, 1)).toString(), QStringLiteral("NewUnsaved"));

    // Фильтр по ID = 10 (проходят 10 и 0)
    QSignalSpy idSpy(&proxy, &NumericIdProxyModel::idChanged);
    proxy.setId(10);
    QCOMPARE(idSpy.count(), 1);
    QCOMPARE(proxy.getId(), 10LL);
    QCOMPARE(proxy.rowCount(), 3);
    QCOMPARE(proxy.headerData(0, Qt::Vertical).toInt(), 1);
    QCOMPARE(proxy.headerData(2, Qt::Vertical).toInt(), 3);

    // Фильтр по набору ID = {20} (строго из набора, без 0)
    proxy.setIds({20});
    QCOMPARE(proxy.getIds().size(), 1);
    QCOMPARE(proxy.rowCount(), 1);
    QCOMPARE(proxy.data(proxy.index(0, 1)).toString(), QStringLiteral("Dev20_A"));

    // Динамическое обновление при изменении ID в исходной модели
    src.setData(src.index(0, 0), 20);
    QCOMPARE(proxy.rowCount(), 2);
}

void TestProxyModels::testStringIdProxyModel()
{
    QStandardItemModel src(4, 2);
    src.setData(src.index(0, 0), QStringLiteral("ch_1")); src.setData(src.index(0, 1), QStringLiteral("Cal1"));
    src.setData(src.index(1, 0), QStringLiteral("ch_2")); src.setData(src.index(1, 1), QStringLiteral("Cal2"));
    src.setData(src.index(2, 0), QStringLiteral("ch_1")); src.setData(src.index(2, 1), QStringLiteral("Cal3"));
    src.setData(src.index(3, 0), QString());               src.setData(src.index(3, 1), QStringLiteral("NewCal"));

    StringIdProxyModel proxy(0);
    proxy.setSourceModel(&src);

    // По умолчанию id == "-1": проходит только пустой ownerId
    QCOMPARE(proxy.rowCount(), 1);
    QCOMPARE(proxy.data(proxy.index(0, 1)).toString(), QStringLiteral("NewCal"));

    // Фильтр по "ch_1" (проходят "ch_1" и пустые)
    QSignalSpy idSpy(&proxy, &StringIdProxyModel::idChanged);
    proxy.setId(QStringLiteral("ch_1"));
    QCOMPARE(idSpy.count(), 1);
    QCOMPARE(proxy.getId(), QStringLiteral("ch_1"));
    QCOMPARE(proxy.rowCount(), 3);

    // Фильтр по множеству {"ch_2"}
    proxy.setIds({QStringLiteral("ch_2")});
    QCOMPARE(proxy.rowCount(), 1);
    QCOMPARE(proxy.data(proxy.index(0, 1)).toString(), QStringLiteral("Cal2"));
}

void TestProxyModels::testTextFilterProxyModel()
{
    QStandardItemModel src(3, 3);
    src.setData(src.index(0, 0), QStringLiteral("Sensor_NO3"));
    src.setData(src.index(0, 1), QStringLiteral("HoldingRegister"));
    src.setData(src.index(0, 2), QStringLiteral("Нитраты"));

    src.setData(src.index(1, 0), QStringLiteral("Sensor_pH"));
    src.setData(src.index(1, 1), QStringLiteral("InputRegister"));
    src.setData(src.index(1, 2), QStringLiteral("Кислотность"));

    src.setData(src.index(2, 0), QStringLiteral("Pump_Main"));
    src.setData(src.index(2, 1), QStringLiteral("Coil"));
    src.setData(src.index(2, 2), QStringLiteral("Насос промывки"));

    TextFilterProxyModel proxy(-1);
    proxy.setSourceModel(&src);
    QCOMPARE(proxy.rowCount(), 3);

    // Поиск по всем колонкам (без учёта регистра)
    proxy.setFilterText(QStringLiteral("sensor"));
    QCOMPARE(proxy.rowCount(), 2);

    // Поиск с учётом регистра
    proxy.setCaseSensitivity(Qt::CaseSensitive);
    QCOMPARE(proxy.rowCount(), 0);
    proxy.setFilterText(QStringLiteral("Sensor"));
    QCOMPARE(proxy.rowCount(), 2);
    proxy.setCaseSensitivity(Qt::CaseInsensitive);

    // Поиск только по колонке комментария (колонка 2)
    proxy.setFilterColumn(2);
    proxy.setFilterText(QStringLiteral("промывки"));
    QCOMPARE(proxy.rowCount(), 1);
    QCOMPARE(proxy.data(proxy.index(0, 0)).toString(), QStringLiteral("Pump_Main"));

    // Поиск по списку колонок {0, 2}
    proxy.setFilterColumns({0, 2});
    proxy.setFilterText(QStringLiteral("input")); // слово "InputRegister" в колонке 1 — не должно найтись
    QCOMPARE(proxy.rowCount(), 0);
    proxy.setFilterText(QStringLiteral("кислот"));
    QCOMPARE(proxy.rowCount(), 1);

    // Сброс фильтра
    proxy.clearFilter();
    QCOMPARE(proxy.rowCount(), 3);
}
