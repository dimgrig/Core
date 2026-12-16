#ifndef CORE_MODBUS_REG_TABLE_VIEW_H
#define CORE_MODBUS_REG_TABLE_VIEW_H

#include <core-modbus-lib/ModbusRegister.h>
#include "BaseEditTableView.h"
#include "core-mvc-lib-global.h"

class CORE_MVC_LIB_EXPORT ModbusRegistersTableView : public BaseEditTableView {
    Q_OBJECT
public:
    explicit ModbusRegistersTableView(QWidget *parent = nullptr);
    ~ModbusRegistersTableView() override = default;

    TableType get_table_type() override { return TableType_ModbusRegisters; }
    void set_table_title() override { this->_table_title = QStringLiteral("Регистры"); }
    void set_table_subtitle() override { this->_table_subtitle = QString(); }

protected:
    void onRowAdded(int row) override;
    QString entityNameAccusative() const override { return tr("регистр"); }
    QPair<QString, QString> entityNameDeletionForms() const override {
        return { tr("регистр"), tr("регистры") };
    }
    QString rowDeletionDisplayText(int row) const override {
        return model()->data(model()->index(row, ModbusRegister::MC_RegisterName), Qt::DisplayRole).toString();
    }
    bool performRowDeletion(const QModelIndexList& selectedRows) override;
    bool canShowColumn(int col) const override { Q_UNUSED(col); return true; }
};

#endif // CORE_MODBUS_REG_TABLE_VIEW_H
