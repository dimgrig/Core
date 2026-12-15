#include "ModbusRegistersTableView.h"

#include <core-widgets-lib/aqp.h>
#include "ModbusRegistersTableModel.h"

ModbusRegistersTableView::ModbusRegistersTableView(QWidget *parent)
    : BaseEditTableView(parent)
{
}

void ModbusRegistersTableView::onRowAdded(int row)
{
    const QStringList items = ModbusRegister::get_new_modbus_register_settings();
    const int colCount = model() ? model()->columnCount() : 0;
    for (int col = 0; col < items.size() && col < colCount; ++col) {
        if (col == ModbusRegister::MC_Address || col == ModbusRegister::MC_DataLength) {
            model()->setData(model()->index(row, col), items.at(col).toInt(), Qt::EditRole);
        } else {
            model()->setData(model()->index(row, col), items.at(col), Qt::EditRole);
        }
    }
}

bool ModbusRegistersTableView::performRowDeletion(const QModelIndexList& selectedRows)
{
    auto *jsonModel = qobject_cast<ModbusRegistersTableModel*>(this->model());
    if (!jsonModel) return false;

    bool error = false;
    for (auto it = selectedRows.rbegin(); it != selectedRows.rend(); ++it) {
        if (!this->model()->removeRow(it->row(), it->parent())) {
            error = true;
            break;
        }
    }

    if (!error) {
        jsonModel->save();
        return true;
    }

    AQP::warning(this, tr("Внимание"), tr("Не удалось сохранить изменения."));
    return false;
}
