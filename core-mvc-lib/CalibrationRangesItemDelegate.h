#ifndef CORE_CALIBRATION_RANGES_ITEM_DELEGATE_H
#define CORE_CALIBRATION_RANGES_ITEM_DELEGATE_H

#include <QStyledItemDelegate>
#include <QTableView>
#include "CalibrationRange.h"
#include "core-mvc-lib-global.h"

class CORE_MVC_LIB_EXPORT CalibrationRangesItemDelegate : public QStyledItemDelegate {
    Q_OBJECT
public:
    explicit CalibrationRangesItemDelegate(QObject* parent = nullptr);
    ~CalibrationRangesItemDelegate() override = default;

    QWidget* createEditor(QWidget* parent, const QStyleOptionViewItem& option, const QModelIndex& index) const override;
    void setEditorData(QWidget* editor, const QModelIndex& index) const override;
    void setModelData(QWidget* editor, QAbstractItemModel* model, const QModelIndex& index) const override;
    void updateEditorGeometry(QWidget* editor, const QStyleOptionViewItem& option, const QModelIndex& index) const override;

    /// Вспомогательный метод для быстрой настройки колонок таблицы
    static void setupForView(QTableView* view);
};

#endif // CORE_CALIBRATION_RANGES_ITEM_DELEGATE_H
