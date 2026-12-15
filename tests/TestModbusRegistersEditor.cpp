#include "TestModbusRegistersEditor.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QTemporaryFile>

#include <core-modbus-lib/ModbusCsvImporter.h>
#include <core-modbus-lib/ModbusRegister.h>
#include <core-modbus-lib/ModbusRegisterSerializer.h>
#include <core-mvc-lib/ModbusRegistersTableView.h>
#include <core-mvc-lib/ModbusRegistersTableModel.h>
#include <core-mvc-lib/ModbusRegistersWidget.h>

void TestModbusRegistersEditor::testModelSortingTypeNormalizationAndAutoLength()
{
    ModbusRegistersTableModel model;
    QCOMPARE(model.columnCount(), int(ModbusRegister::MC_ColumnCount));
    QCOMPARE(model.rowCount(), 0);

    // Подаём регистры вперемешку по адресам и с типами в нижнем/промышленном регистре
    const QString rawJson = QStringLiteral(R"({
        "mdum": [
            {
                "RegisterName": "RegHigh",
                "RegisterType": "HoldingRegister",
                "RegisterDataType": "real",
                "Address": 20,
                "DataLength": 2,
                "Access": "ReadOnly",
                "Scale": "0.1",
                "Comment": "Давление"
            },
            {
                "RegisterName": "RegLow",
                "RegisterType": "InputRegister",
                "RegisterDataType": "word",
                "Address": 4,
                "DataLength": 1
            }
        ]
    })");

    QVERIFY(model.setJson(rawJson));
    QCOMPARE(model.rowCount(), 2);
    QVERIFY(!model.is_modified());

    // 1. Проверяем сортировку по возрастанию Address (4 перед 20)
    QCOMPARE(model.data(model.index(0, ModbusRegister::MC_Address)).toInt(), 4);
    QCOMPARE(model.data(model.index(0, ModbusRegister::MC_RegisterName)).toString(), QStringLiteral("RegLow"));
    QCOMPARE(model.data(model.index(1, ModbusRegister::MC_Address)).toInt(), 20);
    QCOMPARE(model.data(model.index(1, ModbusRegister::MC_RegisterName)).toString(), QStringLiteral("RegHigh"));

    // 2. Проверяем нормализацию типов к PascalCase (word -> UShort, real -> Float)
    QCOMPARE(model.data(model.index(0, ModbusRegister::MC_RegisterDataType)).toString(), QStringLiteral("UShort"));
    QCOMPARE(model.data(model.index(1, ModbusRegister::MC_RegisterDataType)).toString(), QStringLiteral("Float"));

    // 3. Проверяем сохранность расширенных полей (Access, Scale, Comment)
    QCOMPARE(model.data(model.index(1, ModbusRegister::MC_Access)).toString(), QStringLiteral("ReadOnly"));
    QCOMPARE(model.data(model.index(1, ModbusRegister::MC_Scale)).toString(), QStringLiteral("0.1"));
    QCOMPARE(model.data(model.index(1, ModbusRegister::MC_Comment)).toString(), QStringLiteral("Давление"));

    // 4. Проверяем автопересчёт DataLength при смене типа данных
    model.set_editable(true);
    QVERIFY(model.setData(model.index(0, ModbusRegister::MC_RegisterDataType), QStringLiteral("Double"), Qt::EditRole));
    QCOMPARE(model.data(model.index(0, ModbusRegister::MC_DataLength)).toInt(), 4);
    QVERIFY(model.is_modified());

    // Для String ручная длина (например, 10 регистров) не сбрасывается при выборе String
    QVERIFY(model.setData(model.index(0, ModbusRegister::MC_DataLength), 10, Qt::EditRole));
    QVERIFY(model.setData(model.index(0, ModbusRegister::MC_RegisterDataType), QStringLiteral("String"), Qt::EditRole));
    QCOMPARE(model.data(model.index(0, ModbusRegister::MC_DataLength)).toInt(), 10);
}

void TestModbusRegistersEditor::testModelInsertRemoveAndSave()
{
    ModbusRegistersTableModel model;
    model.set_editable(true);

    QVERIFY(model.insertRows(0, 2));
    QCOMPARE(model.rowCount(), 2);
    QVERIFY(model.is_modified());

    model.setData(model.index(0, ModbusRegister::MC_RegisterName), QStringLiteral("Temp"), Qt::EditRole);
    model.setData(model.index(0, ModbusRegister::MC_Address), 100, Qt::EditRole);

    QSignalSpy savedJsonSpy(&model, &ModbusRegistersTableModel::Json);
    model.save();
    QCOMPARE(savedJsonSpy.count(), 1);
    QVERIFY(!model.is_modified());

    const QJsonDocument doc = QJsonDocument::fromJson(savedJsonSpy.last().at(0).toString().toUtf8());
    QCOMPARE(doc.object()[QStringLiteral("mdum")].toArray().size(), 2);

    QVERIFY(model.removeRows(1, 1));
    QCOMPARE(model.rowCount(), 1);
}

void TestModbusRegistersEditor::testTableViewAndWidgetCsvJsonRoundtrip()
{
    // 1. Проверяем представление ModbusRegTableView
    ModbusRegistersTableModel model;
    model.set_editable(true);

    ModbusRegistersTableView view;
    view.setModel(&model);
    view.set_editable(true);
    view.slotAddAfter();
    QCOMPARE(model.rowCount(), 1);
    QCOMPARE(model.data(model.index(0, ModbusRegister::MC_RegisterType)).toString(), QStringLiteral("HoldingRegister"));

    // 2. Проверяем сквозной round-trip CSV -> ModbusRegisterMap -> JSON -> ModbusRegistersWidget -> CSV
    const QString sampleCsv = QStringLiteral(
        "\"Name\";\"Region\";\"Address\";\"DataTypeDevice\";\"DataTypeScada\";\"Access\";\"TypeString\";\"LengthString\";\"Scale\";\"Comment\"\n"
        "\"RegB\";\"HOLDING_REGISTERS\";\"12\";\"REAL\";\"REAL\";\"ReadWrite\";\"\";\"\";\"0.01\";\"Второй по адресу\"\n"
        "\"RegA\";\"INPUT_REGISTERS\";\"2\";\"WORD\";\"WORD\";\"ReadOnly\";\"\";\"\";\"\";\"Первый по адресу\"\n");

    bool ok = false;
    QString err;
    QStringList warnings;
    const ModbusRegisterMap importedMap = ModbusCsvImporter::loadFromText(1, sampleCsv, &ok, &err, &warnings);
    QVERIFY2(ok, qPrintable(err));
    QVERIFY(warnings.isEmpty());

    const QJsonObject jsonObj = ModbusRegisterSerializer::toJsonObject(1, importedMap);

    ModbusRegistersWidget widget;
    widget.tableModel()->setJson(jsonObj[QStringLiteral("mdum")].toArray());

    // В виджете строки должны быть отсортированы по адресу (2 -> RegA, 12 -> RegB)
    QCOMPARE(widget.tableModel()->rowCount(), 2);
    QCOMPARE(widget.tableModel()->data(widget.tableModel()->index(0, ModbusRegister::MC_RegisterName)).toString(), QStringLiteral("RegA"));
    QCOMPARE(widget.tableModel()->data(widget.tableModel()->index(1, ModbusRegister::MC_RegisterName)).toString(), QStringLiteral("RegB"));

    // Обратный экспорт из модели виджета в CSV сохраняет порядок по адресу и все поля
    QJsonObject exportRoot;
    exportRoot[QStringLiteral("mdum")] = widget.tableModel()->getJsonArray();
    const ModbusRegisterMap exportMap = ModbusRegisterSerializer::fromJsonObject(1, exportRoot);

    QTemporaryFile outFile;
    QVERIFY(outFile.open());
    const QString outPath = outFile.fileName();
    outFile.close();

    QVERIFY2(ModbusCsvImporter::saveFile(1, outPath, exportMap, &err), qPrintable(err));

    bool reloadOk = false;
    const auto reloadedEntries = ModbusCsvImporter::parse(outPath, &reloadOk, &err);
    QVERIFY2(reloadOk, qPrintable(err));
    QCOMPARE(reloadedEntries.size(), 2);
    QCOMPARE(reloadedEntries[0].name, QStringLiteral("RegA"));
    QCOMPARE(reloadedEntries[0].address, 2);
    QCOMPARE(reloadedEntries[1].name, QStringLiteral("RegB"));
    QCOMPARE(reloadedEntries[1].address, 12);
    QCOMPARE(reloadedEntries[1].scale, QStringLiteral("0.01"));
    QCOMPARE(reloadedEntries[1].comment, QStringLiteral("Второй по адресу"));
}
