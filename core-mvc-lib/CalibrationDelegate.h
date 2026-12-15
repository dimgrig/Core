#ifndef CORE_CALIBRATION_DELEGATE_H
#define CORE_CALIBRATION_DELEGATE_H

#include <QAbstractItemModel>
#include <QPainter>
#include <QPointer>
#include <QStyledItemDelegate>
#include <QTableView>
#include <functional>

#include "core-mvc-lib-global.h"

class CORE_MVC_LIB_EXPORT CalibrationDelegate : public QStyledItemDelegate {
    Q_OBJECT
public:
    using RangesModelProvider        = std::function<QAbstractItemModel*()>;
    using OwnerIdResolver            = std::function<QString(int rowId)>;
    using CalibrationAppliedCallback = std::function<void(int rowId, int calibrationId, const QString& polynom)>;

    struct Options {
        int idColumn            = 0;
        int calibrationIdColumn = 6;
        int polynomColumn       = 7;
        bool fetchAllRows       = false;
        RangesModelProvider        rangesModelProvider;
        OwnerIdResolver            ownerIdResolver;
        CalibrationAppliedCallback onApplied;
    };

    explicit CalibrationDelegate(Options options, QObject* parent = nullptr);

    QWidget* createEditor(QWidget* parent, const QStyleOptionViewItem& option, const QModelIndex& index) const override;
    bool editorEvent(QEvent* event, QAbstractItemModel* model,
                     const QStyleOptionViewItem& option,
                     const QModelIndex& index) override;
    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override;

private:
    Options m_options;
    mutable QTableView* _table_view = nullptr;
};

#endif // CORE_CALIBRATION_DELEGATE_H
