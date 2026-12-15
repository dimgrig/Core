#include "CalibrationRangesItemDelegate.h"

#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QLineEdit>
#include <cfloat>

#include "DateDelegate.h"
#include "DoubleSpinBoxDelegate.h"
#include "LineEditDelegate.h"

CalibrationRangesItemDelegate::CalibrationRangesItemDelegate(QObject* parent)
    : QStyledItemDelegate(parent)
{
}

QWidget* CalibrationRangesItemDelegate::createEditor(QWidget* parent,
                                                     const QStyleOptionViewItem& option,
                                                     const QModelIndex& index) const
{
    switch (index.column()) {
    case CalRangeDateColumn: {
        auto* editor = new QDateEdit(parent);
        editor->setCalendarPopup(true);
        editor->setDisplayFormat(QStringLiteral("dd.MM.yyyy"));
        return editor;
    }
    case CalRangeMinColumn:
    case CalRangeMaxColumn: {
        auto* editor = new QDoubleSpinBox(parent);
        editor->setDecimals(4);
        editor->setRange(-DBL_MAX, DBL_MAX);
        return editor;
    }
    case CalRangeCommentColumn:
    case CalRangePolynomColumn:
        return new QLineEdit(parent);
    default:
        return QStyledItemDelegate::createEditor(parent, option, index);
    }
}

void CalibrationRangesItemDelegate::setEditorData(QWidget* editor, const QModelIndex& index) const
{
    switch (index.column()) {
    case CalRangeDateColumn:
        if (auto* de = qobject_cast<QDateEdit*>(editor)) {
            const QDate d = QDate::fromString(index.data(Qt::EditRole).toString(), QStringLiteral("dd.MM.yyyy"));
            de->setDate(d.isValid() ? d : QDate::currentDate());
        }
        return;
    case CalRangeMinColumn:
    case CalRangeMaxColumn:
        if (auto* dsb = qobject_cast<QDoubleSpinBox*>(editor)) {
            dsb->setValue(index.data(Qt::EditRole).toDouble());
        }
        return;
    case CalRangeCommentColumn:
    case CalRangePolynomColumn:
        if (auto* le = qobject_cast<QLineEdit*>(editor)) {
            le->setText(index.data(Qt::EditRole).toString());
        }
        return;
    default:
        QStyledItemDelegate::setEditorData(editor, index);
    }
}

void CalibrationRangesItemDelegate::setModelData(QWidget* editor,
                                                 QAbstractItemModel* model,
                                                 const QModelIndex& index) const
{
    switch (index.column()) {
    case CalRangeDateColumn:
        if (auto* de = qobject_cast<QDateEdit*>(editor)) {
            model->setData(index, de->date().toString(QStringLiteral("dd.MM.yyyy")), Qt::EditRole);
        }
        return;
    case CalRangeMinColumn:
    case CalRangeMaxColumn:
        if (auto* dsb = qobject_cast<QDoubleSpinBox*>(editor)) {
            model->setData(index, dsb->value(), Qt::EditRole);
        }
        return;
    case CalRangeCommentColumn:
    case CalRangePolynomColumn:
        if (auto* le = qobject_cast<QLineEdit*>(editor)) {
            model->setData(index, le->text(), Qt::EditRole);
        }
        return;
    default:
        QStyledItemDelegate::setModelData(editor, model, index);
    }
}

void CalibrationRangesItemDelegate::updateEditorGeometry(QWidget* editor,
                                                         const QStyleOptionViewItem& option,
                                                         const QModelIndex& index) const
{
    Q_UNUSED(index);
    editor->setGeometry(option.rect);
}

void CalibrationRangesItemDelegate::setupForView(QTableView* view)
{
    if (!view) return;
    view->setItemDelegateForColumn(CalRangeDateColumn,    new DateDelegate(view));
    view->setItemDelegateForColumn(CalRangeMinColumn,     new DoubleSpinBoxDelegate(view));
    view->setItemDelegateForColumn(CalRangeMaxColumn,     new DoubleSpinBoxDelegate(view));
    view->setItemDelegateForColumn(CalRangeCommentColumn, new LineEditDelegate(view));
}
