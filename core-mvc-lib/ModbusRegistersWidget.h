#ifndef CORE_MODBUS_REGISTERS_WIDGET_H
#define CORE_MODBUS_REGISTERS_WIDGET_H

#include <QWidget>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QPushButton>

#include "JsonTableModel.h"
#include "JsonItemDelegate.h"
#include "ModbusRegTableView.h"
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

    JsonTableModel* tableModel() const { return _modbus_table_model; }
    JsonEditorWidget* jsonEditor() const { return _json_editor; }

public slots:
    void importRegisters();
    void exportRegisters();

private:
    void applyImportedContent(const QString& fileName, const QByteArray& content);

    JsonTableModel *_modbus_table_model = nullptr;
    JsonItemDelegate *_json_delegate = nullptr;
    ModbusRegTableView *_modbus_table_view = nullptr;
    JsonEditorWidget *_json_editor = nullptr;
    EditBar *_modbus_edit_bar = nullptr;

    QPushButton *_btnImport = nullptr;
    QPushButton *_btnExport = nullptr;
};

#endif // CORE_MODBUS_REGISTERS_WIDGET_H
