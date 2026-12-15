#include "CalibrationPointsItemDelegate.h"

#include <QApplication>
#include <QCheckBox>
#include <QDoubleSpinBox>
#include <QLineEdit>
#include <cfloat>

#include <core-mvc-lib/CalibrationPoint.h>

#include <core-widgets-lib/functions_widgets.h>

void CalibrationPointsItemDelegate::paint(QPainter *painter,
                                          const QStyleOptionViewItem &option,
                                          const QModelIndex &index) const
{
    if (index.column() == CalPointEnableColumn) {
        const bool data = index.data(Qt::DisplayRole).toBool();

        QStyleOptionButton checkboxStyle;
        const QRect checkboxRect = QApplication::style()->subElementRect(QStyle::SE_CheckBoxIndicator, &checkboxStyle);

        checkboxStyle.rect = option.rect;
        checkboxStyle.rect.setLeft(option.rect.x() + option.rect.width() / 2 - checkboxRect.width() / 2);
        checkboxStyle.state = (data ? QStyle::State_On : QStyle::State_Off) | QStyle::State_Enabled;

        QStyleOptionViewItem opt(option);
        initStyleOption(&opt, index);
        delegate_selection_paint(painter, option, opt, index);

        QApplication::style()->drawControl(QStyle::CE_CheckBox, &checkboxStyle, painter);
    } else {
        QStyledItemDelegate::paint(painter, option, index);
    }
}

QWidget *CalibrationPointsItemDelegate::createEditor(QWidget *parent,
                                                     const QStyleOptionViewItem &option,
                                                     const QModelIndex &index) const
{
    const int col = index.column();
    if (col == CalPointYColumn ||
        col == CalPointXColumn ||
        col == CalPointSkoColumn ||
        col == CalPointSkoPercentageColumn) {
        auto *editor = new QDoubleSpinBox(parent);
        editor->setDecimals(m_decimals);
        editor->setMaximum(DBL_MAX);
        editor->setMinimum(-DBL_MAX);
        return editor;
    }
    if (col == CalPointEnableColumn) {
        auto *editor = new QCheckBox(parent);
        connect(editor, &QCheckBox::clicked, this, [editor]() {
            editor->clearFocus();
        });
        return editor;
    }
    if (col == CalPointCommentColumn) {
        return new QLineEdit(parent);
    }
    return QStyledItemDelegate::createEditor(parent, option, index);
}

void CalibrationPointsItemDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
    const int col = index.column();
    if (col == CalPointYColumn ||
        col == CalPointXColumn ||
        col == CalPointSkoColumn ||
        col == CalPointSkoPercentageColumn) {
        if (auto *dsb = qobject_cast<QDoubleSpinBox*>(editor)) {
            dsb->setValue(index.model()->data(index, Qt::EditRole).toDouble());
        }
        return;
    }
    if (col == CalPointEnableColumn) {
        if (auto *cb = qobject_cast<QCheckBox*>(editor)) {
            cb->setChecked(index.model()->data(index, Qt::EditRole).toBool());
        }
        return;
    }
    QStyledItemDelegate::setEditorData(editor, index);
}

void CalibrationPointsItemDelegate::setModelData(QWidget *editor, QAbstractItemModel *model, const QModelIndex &index) const
{
    const int col = index.column();
    if (col == CalPointYColumn ||
        col == CalPointXColumn ||
        col == CalPointSkoColumn ||
        col == CalPointSkoPercentageColumn) {
        if (auto *dsb = qobject_cast<QDoubleSpinBox*>(editor)) {
            model->setData(index, dsb->value(), Qt::EditRole);
        }
        return;
    }
    if (col == CalPointEnableColumn) {
        if (auto *cb = qobject_cast<QCheckBox*>(editor)) {
            model->setData(index, cb->isChecked(), Qt::EditRole);
        }
        return;
    }
    QStyledItemDelegate::setModelData(editor, model, index);
}

void CalibrationPointsItemDelegate::updateEditorGeometry(QWidget *editor,
                                                         const QStyleOptionViewItem &option,
                                                         const QModelIndex &index) const
{
    if (index.column() == CalPointEnableColumn) {
        QStyleOptionButton checkboxStyle;
        const QRect checkboxRect = QApplication::style()->subElementRect(QStyle::SE_CheckBoxIndicator, &checkboxStyle);
        checkboxStyle.rect = option.rect;
        checkboxStyle.rect.setLeft(option.rect.x() + option.rect.width() / 2 - checkboxRect.width() / 2);
        editor->setGeometry(checkboxStyle.rect);
    } else {
        editor->setGeometry(option.rect);
    }
}
