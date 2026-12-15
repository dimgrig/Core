#ifndef CORE_JSON_ITEM_DELEGATE_H
#define CORE_JSON_ITEM_DELEGATE_H

#include <QStyledItemDelegate>
#include <QModelIndex>
#include <QPainter>
#include <QStyleOptionViewItem>

#include "core-mvc-lib-global.h"

class CORE_MVC_LIB_EXPORT ModbusRegistersItemDelegate : public QStyledItemDelegate
{
    Q_OBJECT

public:
    explicit ModbusRegistersItemDelegate(QObject *parent = nullptr)
        : QStyledItemDelegate(parent) {}

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    void setEditorData(QWidget *editor, const QModelIndex &index) const override;
    void setModelData(QWidget *editor, QAbstractItemModel *model, const QModelIndex &index) const override;
    void updateEditorGeometry(QWidget *editor, const QStyleOptionViewItem &option, const QModelIndex &index) const override;

protected:
    bool editorEvent(QEvent *event,
                     QAbstractItemModel *model,
                     const QStyleOptionViewItem &option,
                     const QModelIndex &index) override;
};

#endif // CORE_JSON_ITEM_DELEGATE_H
