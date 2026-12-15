#ifndef CORE_MODBUS_REGISTERS_WIDGET_H
#define CORE_MODBUS_REGISTERS_WIDGET_H

#include <QWidget>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QPushButton>

#include "ModbusRegistersTableModel.h"
#include "ModbusRegistersItemDelegate.h"
#include "ModbusRegistersTableView.h"
#include "JsonEditorWidget.h"
#include "EditBar.h"
#include "core-mvc-lib-global.h"

class CORE_MVC_LIB_EXPORT ModbusRegistersWidget : public QWidget {
    Q_OBJECT
public:
    explicit ModbusRegistersWidget(QWidget *parent = nullptr);
    ~ModbusRegistersWidget() override;

    void setupUI();
    void connect_signal_slot();

    ModbusRegistersTableModel* tableModel() const { return _modbus_registers_table_model; }
    JsonEditorWidget* jsonEditor() const { return _json_editor; }

public slots:
    void importRegisters();
    void exportRegisters();

private:
    void applyImportedContent(const QString& fileName, const QByteArray& content);

    ModbusRegistersTableModel *_modbus_registers_table_model = nullptr;
    ModbusRegistersItemDelegate *_modbus_registers_delegate = nullptr;
    ModbusRegistersTableView *_modbus_registers_table_view = nullptr;
    JsonEditorWidget *_json_editor = nullptr;
    EditBar *_modbus_registers_edit_bar = nullptr;
};

#endif // CORE_MODBUS_REGISTERS_WIDGET_H
