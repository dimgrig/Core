#ifndef TEST_MODBUS_REGISTERS_EDITOR_H
#define TEST_MODBUS_REGISTERS_EDITOR_H

#include <QObject>
#include <QtTest>

class TestModbusRegistersEditor : public QObject
{
    Q_OBJECT
private slots:
    void testModelSortingTypeNormalizationAndAutoLength();
    void testModelInsertRemoveAndSave();
    void testTableViewAndWidgetCsvJsonRoundtrip();
};

#endif // TEST_MODBUS_REGISTERS_EDITOR_H
