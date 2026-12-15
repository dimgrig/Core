#include "ModbusRegistersItemDelegate.h"

#include <QComboBox>
#include <QLineEdit>
#include <QSpinBox>

#include <core-modbus-lib/ModbusBase.h>
#include <core-modbus-lib/ModbusRegister.h>

void ModbusRegistersItemDelegate::paint(QPainter *painter,
                             const QStyleOptionViewItem &option,
                             const QModelIndex &index) const
{
    QStyledItemDelegate::paint(painter, option, index);
}

QWidget *ModbusRegistersItemDelegate::createEditor(QWidget *parent,
                                        const QStyleOptionViewItem &option,
                                        const QModelIndex &index) const
{
    const int col = index.column();
    if (col == ModbusRegister::MC_RegisterName ||
        col == ModbusRegister::MC_Scale ||
        col == ModbusRegister::MC_TransactionGroup ||
        col == ModbusRegister::MC_Comment) {
        return new QLineEdit(parent);
    }

    if (col == ModbusRegister::MC_RegisterType) {
        auto *editor = new QComboBox(parent);
        editor->addItems(ModbusRegisterTypes);
        connect(editor, QOverload<int>::of(&QComboBox::activated), this, [editor](int) {
            editor->clearFocus();
        });
        return editor;
    }

    if (col == ModbusRegister::MC_RegisterDataType) {
        auto *editor = new QComboBox(parent);
        editor->addItems(ModbusRegisterDataTypes);
        connect(editor, QOverload<int>::of(&QComboBox::activated), this, [editor](int) {
            editor->clearFocus();
        });
        return editor;
    }

    if (col == ModbusRegister::MC_Access) {
        auto *editor = new QComboBox(parent);
        editor->addItems({ QStringLiteral("ReadWrite"), QStringLiteral("ReadOnly") });
        connect(editor, QOverload<int>::of(&QComboBox::activated), this, [editor](int) {
            editor->clearFocus();
        });
        return editor;
    }

    if (col == ModbusRegister::MC_Address) {
        auto *editor = new QSpinBox(parent);
        editor->setMinimum(0);
        editor->setMaximum(65535);
        return editor;
    }

    if (col == ModbusRegister::MC_DataLength) {
        auto *editor = new QSpinBox(parent);
        editor->setMinimum(1);
        editor->setMaximum(125);
        return editor;
    }

    return QStyledItemDelegate::createEditor(parent, option, index);
}

void ModbusRegistersItemDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
    const int col = index.column();
    if (col == ModbusRegister::MC_RegisterName ||
        col == ModbusRegister::MC_Scale ||
        col == ModbusRegister::MC_TransactionGroup ||
        col == ModbusRegister::MC_Comment) {
        if (auto *le = qobject_cast<QLineEdit*>(editor)) {
            le->setText(index.model()->data(index, Qt::EditRole).toString());
        }
        return;
    }

    if (col == ModbusRegister::MC_RegisterType ||
        col == ModbusRegister::MC_RegisterDataType ||
        col == ModbusRegister::MC_Access) {
        if (auto *comboBox = qobject_cast<QComboBox*>(editor)) {
            const QString val = index.model()->data(index, Qt::EditRole).toString();
            const int idx = comboBox->findText(val, Qt::MatchFixedString);
            if (idx >= 0) {
                comboBox->setCurrentIndex(idx);
            } else {
                comboBox->setCurrentText(val);
            }
        }
        return;
    }

    if (col == ModbusRegister::MC_Address ||
        col == ModbusRegister::MC_DataLength) {
        if (auto *spinBox = qobject_cast<QSpinBox*>(editor)) {
            spinBox->setValue(index.model()->data(index, Qt::EditRole).toInt());
        }
        return;
    }

    QStyledItemDelegate::setEditorData(editor, index);
}

void ModbusRegistersItemDelegate::setModelData(QWidget *editor, QAbstractItemModel *model, const QModelIndex &index) const
{
    const int col = index.column();
    if (col == ModbusRegister::MC_RegisterName ||
        col == ModbusRegister::MC_Scale ||
        col == ModbusRegister::MC_TransactionGroup ||
        col == ModbusRegister::MC_Comment) {
        if (auto *le = qobject_cast<QLineEdit*>(editor)) {
            model->setData(index, le->text(), Qt::EditRole);
        }
        return;
    }

    if (col == ModbusRegister::MC_RegisterType ||
        col == ModbusRegister::MC_RegisterDataType ||
        col == ModbusRegister::MC_Access) {
        if (auto *comboBox = qobject_cast<QComboBox*>(editor)) {
            comboBox->setSizeAdjustPolicy(QComboBox::AdjustToContents);
            model->setData(index, comboBox->currentText(), Qt::EditRole);
        }
        return;
    }

    if (col == ModbusRegister::MC_Address ||
        col == ModbusRegister::MC_DataLength) {
        if (auto *spinBox = qobject_cast<QSpinBox*>(editor)) {
            model->setData(index, spinBox->value(), Qt::EditRole);
        }
        return;
    }

    QStyledItemDelegate::setModelData(editor, model, index);
}

void ModbusRegistersItemDelegate::updateEditorGeometry(QWidget *editor, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    Q_UNUSED(index);
    editor->setGeometry(option.rect);
}

bool ModbusRegistersItemDelegate::editorEvent(QEvent *event, QAbstractItemModel *model, const QStyleOptionViewItem &option, const QModelIndex &index)
{
    return QStyledItemDelegate::editorEvent(event, model, option, index);
}
