#include "TestTableViews.h"

#include <QApplication>
#include <QClipboard>
#include <QStandardItemModel>
#include <QSignalSpy>
#include <QTextStream>

#include <core-lib/CoreConfig.h>
#include <core-mvc-lib/BaseEditTableView.h>

namespace {

class TestableBaseTableView : public BaseTableView
{
public:
    explicit TestableBaseTableView(QWidget* parent = nullptr) : BaseTableView(parent) {}
    TableType get_table_type() override { return TableType_Default; }
    void set_table_title() override { _table_title = QStringLiteral("Тестовая таблица"); }
    void set_table_subtitle() override { _table_subtitle = QStringLiteral("Подзаголовок"); }
};

// Тестовый наследник BaseEditTableView для проверки хуков и шаблонных методов
class DummyEditTableView : public BaseEditTableView {
public:
    explicit DummyEditTableView(QWidget* parent = nullptr)
        : BaseEditTableView(parent)
    {
        set_editable(true);
        set_confrim_deletion(false); // отключаем модальный диалог в тестах
        addAutoIncrementColumn(0);   // колонка 0 — ID
    }

    TableType get_table_type() override { return TableType_Journal; }
    void set_table_title() override { _table_title = "Тестовая таблица"; }
    void set_table_subtitle() override { _table_subtitle = "Подзаголовок"; }

    int addedHookCalls    = 0;
    int lastAddedRow      = -1;
    int insertedHookCalls = 0;

protected:
    void onRowAdded(int row) override {
        addedHookCalls++;
        lastAddedRow = row;
        if (model()) {
            model()->setData(model()->index(row, 1), QString("AutoInit_%1").arg(row));
        }
    }

    void onRowsInsertedByUser() override {
        insertedHookCalls++;
    }
};

void populateSampleModel(QStandardItemModel& model)
{
    model.setColumnCount(4);
    model.setHorizontalHeaderLabels({"ID", "Name", "Value", "Enabled"});

    // Строка 0 (Enabled = true)
    model.appendRow({
        new QStandardItem("10"),
        new QStandardItem("Alpha"),
        new QStandardItem("1.5"),
        new QStandardItem()
    });
    model.setData(model.index(0, 3), true);

    // Строка 1 (Enabled = false)
    model.appendRow({
        new QStandardItem("20"),
        new QStandardItem("Beta"),
        new QStandardItem("2.5"),
        new QStandardItem()
    });
    model.setData(model.index(1, 3), false);

    // Строка 2 (Enabled = true)
    model.appendRow({
        new QStandardItem("30"),
        new QStandardItem("Gamma"),
        new QStandardItem("3.5"),
        new QStandardItem()
    });
    model.setData(model.index(2, 3), true);
}

} // namespace

void TestTableViews::testBaseTableViewExportAndColumns()
{
    QStandardItemModel model(2, 3);
    model.setHorizontalHeaderLabels({QStringLiteral("ID"), QStringLiteral("Имя"), QStringLiteral("Значение")});
    model.setData(model.index(0, 0), 1);
    model.setData(model.index(0, 1), QStringLiteral("Датчик 1"));
    model.setData(model.index(0, 2), 12.5);

    model.setData(model.index(1, 0), 2);
    model.setData(model.index(1, 1), QStringLiteral("Датчик 2"));
    model.setData(model.index(1, 2), 25.0);

    TestableBaseTableView view;
    view.setObjectName(QStringLiteral("TestBaseTableView_Unit"));
    view.set_table_title();
    view.set_table_subtitle();
    view.setModel(&model);

    QString csvOut;
    QTextStream csvStream(&csvOut);
    view.get_csv_stream(csvStream);
    QVERIFY(csvOut.contains(QStringLiteral("Датчик 1")));
    QVERIFY(csvOut.contains(QStringLiteral("Датчик 2")));
    QVERIFY(csvOut.contains(QStringLiteral("12.5")));

    QString htmlOut;
    QTextStream htmlStream(&htmlOut);
    view.get_html_stream(htmlStream);
    QVERIFY(htmlOut.contains(QStringLiteral("<table")));
    QVERIFY(htmlOut.contains(QStringLiteral("Датчик 1")));
    QVERIFY(htmlOut.contains(QStringLiteral("25")));

    view.setColumnHidden(0, true);
    QVERIFY(view.isColumnHidden(0));
    QVERIFY(!view.isColumnHidden(1));
}

void TestTableViews::testSelectedRowValue()
{
    QStandardItemModel model;
    populateSampleModel(model);

    DummyEditTableView view;
    view.setModel(&model);

    // Без выделения возвращается невалидный QVariant
    QVERIFY(!view.selectedRowValue(1).isValid());

    // Выделяем строку 1 ("Beta", ID=20)
    view.selectRow(1);
    QCOMPARE(view.selectedRowValue(0).toInt(), 20);
    QCOMPARE(view.selectedRowValue(1).toString(), QString("Beta"));
}

void TestTableViews::testGetTableDataAndColumnVectors()
{
    QStandardItemModel model;
    populateSampleModel(model);

    DummyEditTableView view;
    view.setModel(&model);

    // 1. Выгрузка таблицы без ID (col 0) и Enabled (col 3), только активные строки (col 3 == true)
    QVector<QVector<QString>> tableData;
    view.get_table_data(tableData, {0, 3}, 3);

    // Ожидаем: 1 строка заголовков + 2 активные строки ("Alpha" и "Gamma")
    QCOMPARE(tableData.size(), 3);
    QCOMPARE(tableData.at(0), (QVector<QString>{"Name", "Value"}));
    QCOMPARE(tableData.at(1), (QVector<QString>{"Alpha", "1.5"}));
    QCOMPARE(tableData.at(2), (QVector<QString>{"Gamma", "3.5"}));

    // 2. Выгрузка числовых векторов X (col 0) и Y (col 2) только для активных строк
    std::vector<double> x_v, y_v;
    view.get_column_vectors(0, 2, x_v, y_v, 3);

    QCOMPARE(x_v.size(), size_t(2));
    QCOMPARE(x_v[0], 10.0);
    QCOMPARE(x_v[1], 30.0);
    QCOMPARE(y_v[0], 1.5);
    QCOMPARE(y_v[1], 3.5);
}

void TestTableViews::testAddRowAndHook()
{
    QStandardItemModel model;
    populateSampleModel(model);

    DummyEditTableView view;
    view.setModel(&model);

    // Добавляем строку после выделенной (row 0 -> вставка на row 1)
    view.selectRow(0);
    view.slotAddAfter();

    QCOMPARE(model.rowCount(), 4);
    QCOMPARE(view.addedHookCalls, 1);
    QCOMPARE(view.lastAddedRow, 1);
    QCOMPARE(model.data(model.index(1, 1)).toString(), QString("AutoInit_1"));

    // Добавляем строку перед выделенной (row 1 -> вставка на row 1)
    view.selectRow(1);
    view.slotAddBefore();

    QCOMPARE(model.rowCount(), 5);
    QCOMPARE(view.addedHookCalls, 2);
    QCOMPARE(view.lastAddedRow, 1);
}

void TestTableViews::testPasteInsertAndHook()
{
    QStandardItemModel model;
    populateSampleModel(model);

    DummyEditTableView view;
    view.setModel(&model);

    // Используем проектный разделитель ячеек ELEMENTS_DELIMETER
    const QString clipRow = QStringList{"999", "PastedName", "9.9", "1"}.join(ELEMENTS_DELIMETER);
    QApplication::clipboard()->setText(clipRow);

    // 1. Вставка с заменой на строку 0 (ID в колонке 0 должен остаться прежним = 10!)
    view.selectRow(0);
    view.slotPaste();

    QCOMPARE(view.insertedHookCalls, 1);
    QCOMPARE(model.data(model.index(0, 0)).toInt(), 10); // ID защищён от перезаписи!
    QCOMPARE(model.data(model.index(0, 1)).toString(), QString("PastedName"));

    // 2. Вставка новой строки после выделенной (slotInsertAfter)
    view.selectRow(0);
    view.slotInsertAfter();

    QCOMPARE(model.rowCount(), 4);
    QCOMPARE(view.insertedHookCalls, 2);
    QCOMPARE(model.data(model.index(1, 1)).toString(), QString("PastedName"));
}

void TestTableViews::testDeleteAndEditableGuard()
{
    QStandardItemModel model;
    populateSampleModel(model);

    DummyEditTableView view;
    view.setModel(&model);
    QSignalSpy saveSpy(&view, &BaseEditTableView::save);

    // 1. При _is_editable == false удаление заблокировано
    view.set_editable(false);
    view.selectRow(0);
    view.slotDelete();
    QCOMPARE(model.rowCount(), 3);
    QCOMPARE(saveSpy.count(), 0);

    // 2. При _is_editable == true строка удаляется и эмитится save()
    view.set_editable(true);
    view.selectRow(1); // удаляем "Beta"
    view.slotDelete();

    QCOMPARE(model.rowCount(), 2);
    QCOMPARE(saveSpy.count(), 1);
    QCOMPARE(model.data(model.index(0, 1)).toString(), QString("Alpha"));
    QCOMPARE(model.data(model.index(1, 1)).toString(), QString("Gamma"));
}

void TestTableViews::testJournalExportStreams()
{
    QStandardItemModel model;
    populateSampleModel(model);

    DummyEditTableView view;
    view.setModel(&model);
    view.setColumnHidden(0, true); // скрываем ID

    // Проверяем, что экспорт для TableType_Journal (ветка default:) формирует непустой CSV и HTML
    QString csv;
    QTextStream csvStream(&csv);
    view.get_csv_stream(csvStream);

    QVERIFY(csv.contains("Name"));
    QVERIFY(csv.contains("Alpha"));
    QVERIFY(!csv.contains("\"10\"")); // скрытый столбец ID не попал в экспорт

    QString html;
    QTextStream htmlStream(&html);
    view.get_html_stream(htmlStream);

    QVERIFY(html.contains("<table"));
    QVERIFY(html.contains("Gamma"));
}
