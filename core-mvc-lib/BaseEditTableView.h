#ifndef BASEEDITTABLEVIEW_H
#define BASEEDITTABLEVIEW_H

#include <QPair>
#include <QVector>

#include "BaseTableView.h"
#include "core-mvc-lib-global.h"

class CORE_MVC_LIB_EXPORT BaseEditTableView : public BaseTableView {
    Q_OBJECT
public:
    explicit BaseEditTableView(QWidget *parent = nullptr);
    ~BaseEditTableView() override;

    bool is_editable() const { return _is_editable; }
    void set_editable(bool is_editable = false) { _is_editable = is_editable; }

    bool confrim_deletion() const { return _confrim_deletion; }
    void set_confrim_deletion(bool confrim_deletion = false) { _confrim_deletion = confrim_deletion; }

    // Методы для работы с защищенными столбцами
    void setProtectedColumns(const QSet<int>& columns) { _protected_columns = columns; }
    void addProtectedColumn(int column) { _protected_columns.insert(column); }
    void removeProtectedColumn(int column) { _protected_columns.remove(column); }
    void clearProtectedColumns() { _protected_columns.clear(); }
    QSet<int> protectedColumns() const { return _protected_columns; }

    // Методы для работы с автоинкрементными столбцами
    void setAutoIncrementColumns(const QSet<int>& columns) { _auto_increment_columns = columns; }
    void addAutoIncrementColumn(int column) { _auto_increment_columns.insert(column); }
    bool isAutoIncrementColumn(int column) const { return _auto_increment_columns.contains(column); }

    // В BaseEditTableView.h (public или protected):
    void get_table_data(QVector<QVector<QString>>& table_data,
                        const QSet<int>& excludedColumns = {},
                        int enableColumn = -1) const;

    void get_column_vectors(int xCol, int yCol,
                            std::vector<double>& x_v,
                            std::vector<double>& y_v,
                            int enableColumn = -1) const;

signals:
    void save();

public slots:
    /// Шаблонные слоты добавления/удаления (наследники настраивают их через protected-хуки)
    virtual void slotAdd(int row);
    virtual void slotDelete();
    virtual void slotCustomMenuRequested(QPoint pos);

    virtual void slotAddBefore();
    virtual void slotAddAfter();
    virtual void slotCopy();
    virtual void slotCut();
    virtual void slotPaste();
    virtual void slotInsertBefore();
    virtual void slotInsertAfter();
    virtual void slotSelectAll();
    virtual void slotSave();

protected:
    /// Проверка прав на редактирование с выводом предупреждения
    bool ensureEditable();

    /// Хук: инициализация специфичных полей только что добавленной строки
    virtual void onRowAdded(int row) { Q_UNUSED(row); }

    /// Хук: постобработка после вставки строк пользователем (Paste / InsertBefore / InsertAfter)
    virtual void onRowsInsertedByUser() {}

    /// Хук: сущность в винительном падеже для пунктов меню ("устройство", "датчик" и т.д.)
    virtual QString entityNameAccusative() const { return QString(); }

    /// Хук: формы сущности для диалога удаления {единственное, множественное}
    virtual QPair<QString, QString> entityNameDeletionForms() const {
        return {tr("запись"), tr("записи")};
    }

    /// Хук: отображаемый текст строки в диалоге подтверждения удаления
    virtual QString rowDeletionDisplayText(int row) const {
        return QString("№%1").arg(row + 1);
    }

    /// Хук: непосредственное удаление строк (по умолчанию — через model()->removeRow + emit save())
    virtual bool performRowDeletion(const QModelIndexList& selectedRows);

    /// Хук: показывать ли в контекстном меню пункты печати и экспорта
    virtual bool showExportInContextMenu() const { return false; }

    /// Хук: показывать ли стандартные пункты редактирования строки
    virtual bool showEditActionsInContextMenu() const { return true; }

    /// Хук: добавление кастомных пунктов в начало контекстного меню таблицы
    virtual void addCustomContextMenuActions(QMenu* menu, bool hasSelection) {
        Q_UNUSED(menu); Q_UNUSED(hasSelection);
    }

    /// Вычисляет max(idColumn) + 1 по всем строкам текущей модели (для автогенерации номера)
    int nextIdInColumn(int idColumn) const;

    /// Транзакционное удаление строк из QSqlRelationalTableModel (transaction -> submitAll -> commit/rollback -> select)
    bool performSqlRelationalDeletion(const QModelIndexList& selectedRows,
                                      const QString& tableNameForLog,
                                      bool selectLastAfter = false);

    QVariant getDefaultValueForColumn(int column);

protected slots:
    bool isIdColumn(int column) const;
    virtual void initializeNewRow(int row);
    virtual void slotInsert(int row, const QVector<QStringList> &rows_v);
    bool check_clipboard(const QAbstractItemModel *model, QVector<QStringList> &rows_v);

protected:
    bool _confrim_deletion = true;
    bool _is_editable = false;

    QSet<int> _protected_columns;       // Столбцы, значения которых нужно сохранять при вставке
    QSet<int> _auto_increment_columns;  // Столбцы с автоинкрементом
};

#endif // BASEEDITTABLEVIEW_H
