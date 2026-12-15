#ifndef CORE_CALIBRATION_POINTS_ITEM_DELEGATE_H
#define CORE_CALIBRATION_POINTS_ITEM_DELEGATE_H

#include <QStyledItemDelegate>
#include <QModelIndex>
#include <QPainter>
#include <QStyleOptionViewItem>

#include "core-mvc-lib-global.h"

class CORE_MVC_LIB_EXPORT CalibrationPointsItemDelegate : public QStyledItemDelegate {
    Q_OBJECT
public:
    explicit CalibrationPointsItemDelegate(QObject *parent = nullptr)
        : QStyledItemDelegate(parent) {}

    void setDecimals(int decimals) { m_decimals = decimals; }
    int decimals() const { return m_decimals; }

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    void setEditorData(QWidget *editor, const QModelIndex &index) const override;
    void setModelData(QWidget *editor, QAbstractItemModel *model, const QModelIndex &index) const override;
    void updateEditorGeometry(QWidget *editor, const QStyleOptionViewItem &option, const QModelIndex &index) const override;

private:
    int m_decimals = 4;
};

#endif // CORE_CALIBRATION_POINTS_ITEM_DELEGATE_H
