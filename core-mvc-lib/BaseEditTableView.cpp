#include "BaseEditTableView.h"

#include <QSqlRelationalTableModel>
#include <QSqlError>
#include <QPointer>
#include <QVector>

#include "aqp.h"
#include "Auth.h"
#include "Logger.h"

BaseEditTableView::BaseEditTableView(QWidget *parent)
    : BaseTableView(parent)
{
    // QShortcut *CtrlC = new QShortcut(this);
    // QShortcut *CtrlV = new QShortcut(this);
    // QShortcut *CtrlX = new QShortcut(this);
    // QShortcut *CtrlD = new QShortcut(this);
    // QShortcut *CtrlA = new QShortcut(this);
    // //QShortcut *CtrlP = new QShortcut(this);
    // QShortcut *Del = new QShortcut(this);
    // //QShortcut *CtrlS = new QShortcut(this);

    // CtrlC->setKey(Qt::CTRL + Qt::Key_C);
    // CtrlV->setKey(Qt::CTRL + Qt::Key_V);
    // CtrlX->setKey(Qt::CTRL + Qt::Key_X);
    // CtrlD->setKey(Qt::CTRL + Qt::Key_D);
    // CtrlA->setKey(Qt::CTRL + Qt::Key_A);
    // //CtrlP->setKey(Qt::CTRL + Qt::Key_P);
    // Del->setKey(Qt::Key_Delete);
    // //CtrlS->setKey(Qt::CTRL + Qt::Key_S);

    // connect(CtrlC, &QShortcut::activated, this, &BaseEditTableView::slotCopy);
    // connect(CtrlV, &QShortcut::activated, this, &BaseEditTableView::slotPaste);
    // connect(CtrlX, &QShortcut::activated, this, &BaseEditTableView::slotCut);
    // connect(CtrlD, &QShortcut::activated, this, &BaseEditTableView::slotDelete);
    // connect(CtrlA, &QShortcut::activated, this, &BaseEditTableView::slotSelectAll);
    // connect(Del, &QShortcut::activated, this, &BaseEditTableView::slotDelete);
    // //connect(CtrlS, &QShortcut::activated, this, &BaseEditTableView::slotSave);
    this->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(this, &BaseEditTableView::customContextMenuRequested,
            this, &BaseEditTableView::slotCustomMenuRequested,
            Qt::UniqueConnection);
}

BaseEditTableView::~BaseEditTableView() = default;

bool BaseEditTableView::ensureEditable()
{
    if (!_is_editable) {
        AQP::warning(this, tr("Внимание"), tr("Редактирование недоступно."),
                     QString(tr("Пользователь %1 имеет уровень доступа %2"))
                         .arg(auth_user.user.name).arg(auth_user.user.get_level().c_str()),
                     0, 10);
        return false;
    }
    return true;
}

int BaseEditTableView::nextIdInColumn(int idColumn) const
{
    if (!this->model())
        return 1;

    int maxVal = 0;
    const int rows = this->model()->rowCount();
    for (int r = 0; r < rows; ++r) {
        const int val = this->model()->index(r, idColumn).data().toInt();
        if (val > maxVal) {
            maxVal = val;
        }
    }
    return maxVal + 1;
}

bool BaseEditTableView::performSqlRelationalDeletion(const QModelIndexList& selectedRows,
                                                     const QString& tableNameForLog,
                                                     bool selectLastAfter)
{
    auto *sqlModel = qobject_cast<QSqlRelationalTableModel*>(this->model());
    if (!sqlModel)
        return false;

    sqlModel->database().transaction();
    bool error = false;
    for (auto it = selectedRows.rbegin(); it != selectedRows.rend(); ++it) {
        if (!this->model()->removeRow(it->row(), it->parent())) {
            error = true;
            break;
        }
    }

    if (!error && sqlModel->submitAll()) {
        sqlModel->database().commit();
        sqlModel->select();
        if (selectLastAfter) {
            this->fetch_model();
            if (this->model()->rowCount() > 0) {
                this->selectRow(this->model()->rowCount() - 1);
            }
        }
        return true;
    }

    sqlModel->database().rollback();
    AQP::warning(this, tr("Внимание"), tr("Не удалось сохранить изменения."),
                 tableNameForLog + " " + sqlModel->lastError().text(), 0, 10000);
    qCWarning(logWarning()) << "Не удалось сохранить изменения:" << tableNameForLog << sqlModel->lastError().text();
    return false;
}

QVariant BaseEditTableView::getDefaultValueForColumn(int column)
{
    QAbstractItemModel *model = this->model();
    if (!model) return QVariant(0);

    QModelIndex sampleIndex = model->index(0, column);
    if (!sampleIndex.isValid()) return QVariant();

    QVariant sampleData = model->data(sampleIndex);

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    const int typeId = static_cast<int>(sampleData.typeId());
#else
    const int typeId = static_cast<int>(sampleData.type());
#endif

    switch (typeId) {
    case QMetaType::Bool:      return false;
    case QMetaType::QString:   return QString("");
    case QMetaType::Int:
    case QMetaType::UInt:
    case QMetaType::LongLong:
    case QMetaType::ULongLong: return 0;
    case QMetaType::Double:    return 0.0;
    default:                   return QVariant();
    }
}

bool BaseEditTableView::check_clipboard(const QAbstractItemModel *model, QVector<QStringList> &rows_v)
{
    if (!model) return false;

    QString pasted_text = QApplication::clipboard()->text();
    QStringList pasted_text_rows;
    if (pasted_text.contains(ROW_DELIMETER)) {
        pasted_text_rows = pasted_text.split(ROW_DELIMETER);
    } else if (pasted_text.contains("\n")) {
        pasted_text_rows = pasted_text.split("\n");
    } else {
        pasted_text_rows << pasted_text;
    }

    for (const auto &row : pasted_text_rows) {
        rows_v.push_back(row.split(ELEMENTS_DELIMETER));
    }

    for (const auto &row : rows_v) {
        if (row.size() != model->columnCount()) {
            return false;
        }
    }
    return true;
}

void BaseEditTableView::slotCustomMenuRequested(QPoint pos)
{
    QItemSelectionModel *select = this->selectionModel();
    if (!select || !this->model())
        return;

    QMenu *menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);

    const bool hasSelection = select->hasSelection();
    const QString entity = entityNameAccusative();
    const QString suffix = entity.isEmpty() ? QString() : (" " + entity);

    // 1. Кастомные пункты наследника
    this->addCustomContextMenuActions(menu, hasSelection);

    // 2. Стандартные пункты редактирования
    if (showEditActionsInContextMenu()) {
        if (hasSelection) {
            QAction *addBefore    = new QAction(tr("Добавить%1 до").arg(suffix), menu);
            QAction *addAfter     = new QAction(tr("Добавить%1 после").arg(suffix), menu);
            QAction *copyAct      = new QAction(tr("Копировать"), menu);
            QAction *cutAct       = new QAction(tr("Вырезать"), menu);
            QAction *pasteAct     = new QAction(tr("Вставить (заменить)"), menu);
            QAction *insertBefore = new QAction(tr("Вставить до"), menu);
            QAction *insertAfter  = new QAction(tr("Вставить после"), menu);
            QAction *deleteAct    = new QAction(tr("Удалить"), menu);

            connect(addBefore,    &QAction::triggered, this, &BaseEditTableView::slotAddBefore);
            connect(addAfter,     &QAction::triggered, this, &BaseEditTableView::slotAddAfter);
            connect(copyAct,      &QAction::triggered, this, &BaseEditTableView::slotCopy);
            connect(cutAct,       &QAction::triggered, this, &BaseEditTableView::slotCut);
            connect(pasteAct,     &QAction::triggered, this, &BaseEditTableView::slotPaste);
            connect(insertBefore, &QAction::triggered, this, &BaseEditTableView::slotInsertBefore);
            connect(insertAfter,  &QAction::triggered, this, &BaseEditTableView::slotInsertAfter);
            connect(deleteAct,    &QAction::triggered, this, &BaseEditTableView::slotDelete);

            menu->addAction(addBefore);
            menu->addAction(addAfter);
            menu->addAction(copyAct);
            menu->addAction(cutAct);

            QVector<QStringList> rows_v;
            if (check_clipboard(this->model(), rows_v)) {
                menu->addAction(pasteAct);
                menu->addAction(insertBefore);
                menu->addAction(insertAfter);
            }
            menu->addAction(deleteAct);
        } else {
            QAction *addAct = new QAction(tr("Добавить%1").arg(suffix), menu);
            connect(addAct, &QAction::triggered, this, &BaseEditTableView::slotAddAfter);
            menu->addAction(addAct);
        }
    } else if (hasSelection) {
        QAction *copyAct = new QAction(tr("Копировать"), menu);
        connect(copyAct, &QAction::triggered, this, &BaseEditTableView::slotCopy);
        menu->addAction(copyAct);
    }

    // 3. Печать и экспорт
    if (showExportInContextMenu() && this->model()->rowCount() > 0) {
        if (!menu->isEmpty()) {
            menu->addSeparator();
        }
        this->add_print_export_actions(menu);
    }

    if (!menu->isEmpty()) {
        menu->popup(this->viewport()->mapToGlobal(pos));
    } else {
        menu->deleteLater();
    }
}

void BaseEditTableView::get_table_data(QVector<QVector<QString>>& table_data,
                                       const QSet<int>& excludedColumns,
                                       int enableColumn) const
{
    if (!this->model()) return;
    this->fetch_model();

    const int rows = this->model()->rowCount();
    const int cols = this->model()->columnCount();

    QVector<QString> header_v;
    for (int col = 0; col < cols; ++col) {
        if (!excludedColumns.contains(col)) {
            QString text = this->model()->headerData(col, Qt::Horizontal).toString();
            text.replace("\n", " ");
            header_v.push_back(text);
        }
    }
    table_data.push_back(header_v);

    for (int row = 0; row < rows; ++row) {
        if (enableColumn >= 0 && !this->model()->data(this->model()->index(row, enableColumn)).toBool()) {
            continue;
        }
        QVector<QString> row_v;
        for (int col = 0; col < cols; ++col) {
            if (!excludedColumns.contains(col)) {
                row_v.push_back(this->model()->data(this->model()->index(row, col)).toString());
            }
        }
        table_data.push_back(row_v);
    }
}

void BaseEditTableView::get_column_vectors(int xCol, int yCol,
                                           std::vector<double>& x_v,
                                           std::vector<double>& y_v,
                                           int enableColumn) const
{
    if (!this->model()) return;
    this->fetch_model();

    const int rows = this->model()->rowCount();
    for (int row = 0; row < rows; ++row) {
        if (enableColumn >= 0 && !this->model()->data(this->model()->index(row, enableColumn)).toBool()) {
            continue;
        }
        x_v.push_back(this->model()->data(this->model()->index(row, xCol)).toDouble());
        y_v.push_back(this->model()->data(this->model()->index(row, yCol)).toDouble());
    }
}

void BaseEditTableView::slotAdd(int row)
{
    this->onRowAdded(row);
    this->scrollToBottom();
    this->setFocus();
    this->view_repaint(row, -1);
}

void BaseEditTableView::slotDelete()
{
    if (!ensureEditable())
        return;

    QItemSelectionModel *select = this->selectionModel();
    if (!select || !select->hasSelection())
        return;

    QModelIndexList indexes = select->selectedRows();
    if (indexes.isEmpty())
        return;

    QStringList itemsText;
    for (const auto &idx : indexes) {
        itemsText.push_back(rowDeletionDisplayText(idx.row()));
    }

    const auto forms = entityNameDeletionForms();
    const QString entityForm = (itemsText.size() == 1) ? forms.first : forms.second;

    if (this->_confrim_deletion) {
        QPointer<BaseEditTableView> self(this);
        AQP::okToDeleteAsync(this, tr("Удаление"),
                             QString(tr("Удалить %1 %2?")).arg(entityForm, itemsText.join(", ")),
                             [self, indexes](bool confirmed) {
                                 if (self && confirmed && self->performRowDeletion(indexes)) {
                                     self->view_repaint();
                                 }
                             });
        return;
    }

    if (performRowDeletion(indexes)) {
        this->view_repaint();
    }
}


bool BaseEditTableView::performRowDeletion(const QModelIndexList& selectedRows)
{
    for (auto it = selectedRows.rbegin(); it != selectedRows.rend(); ++it) {
        if (!this->model()->removeRow(it->row(), it->parent())) {
            return false;
        }
    }
    emit save();
    return true;
}

void BaseEditTableView::slotAddBefore()
{
    if (!ensureEditable())
        return;

    QItemSelectionModel *select = this->selectionModel();
    if (select && select->hasSelection()) {
        QModelIndex index = select->currentIndex();
        if (!index.isValid())
            return;

        QModelIndexList indexes = select->selectedRows();
        QAbstractItemModel *model = const_cast<QAbstractItemModel*>(indexes.first().model());

        int row = indexes.first().row();
        model->insertRows(row, 1);

        this->initializeNewRow(row);
        this->slotAdd(row);
    }

    this->view_repaint();
}

void BaseEditTableView::slotAddAfter()
{
    if (!ensureEditable())
        return;

    bool clear_selection = false;
    QItemSelectionModel *select = this->selectionModel();

    this->fetch_model();

    if (!select->hasSelection()) {
        this->selectRow(this->model()->rowCount() - 1);
        clear_selection = true;
    }

    if (select->hasSelection()) {
        QModelIndex index = select->currentIndex();
        if (!index.isValid())
            return;

        QModelIndexList indexes = select->selectedRows();
        int row = indexes.first().row() + 1;
        this->model()->insertRows(row, 1);

        this->initializeNewRow(row);
        this->slotAdd(row);
    } else {
        int row = this->model()->rowCount();
        this->model()->insertRows(row, 1);

        this->initializeNewRow(row);
        this->slotAdd(row);
    }

    if (clear_selection) {
        this->selectionModel()->clear();
    }

    this->view_repaint();
}

void BaseEditTableView::slotCopy()
{
    QItemSelectionModel *select = this->selectionModel();
    if (select && select->hasSelection()) {
        copy_to_clipboard(select);
    }
}

void BaseEditTableView::slotCut()
{
    if (!ensureEditable())
        return;

    QItemSelectionModel *select = this->selectionModel();
    if (select && select->hasSelection()) {
        this->slotCopy();
        this->_confrim_deletion = false;
        this->slotDelete();
        this->_confrim_deletion = true;
    }

    this->view_repaint();
}

void BaseEditTableView::slotPaste()
{
    if (!ensureEditable())
        return;

    this->fetch_model();

    QItemSelectionModel *select = this->selectionModel();
    QVector<QStringList> rows_v;
    if (!check_clipboard(this->model(), rows_v))
        return;

    int row = this->model()->rowCount();
    if (select && select->hasSelection()) {
        QModelIndex index = select->currentIndex();
        if (!index.isValid())
            return;
        row = select->selectedRows().first().row();
    }
    const int extraRows = (row + rows_v.size()) - this->model()->rowCount();
    if (extraRows > 0) {
        this->model()->insertRows(this->model()->rowCount(), extraRows);
    }
    this->slotInsert(row, rows_v);
    this->onRowsInsertedByUser();
    this->view_repaint();
}

bool BaseEditTableView::isIdColumn(int column) const
{
    QAbstractItemModel *model = this->model();
    if (!model) return false;
    QString header = model->headerData(column, Qt::Horizontal, Qt::DisplayRole).toString();
    return header.contains("id", Qt::CaseInsensitive) ||
           _auto_increment_columns.contains(column);
}

void BaseEditTableView::initializeNewRow(int row)
{
    QAbstractItemModel *model = this->model();
    if (!model) return;
    int columns = model->columnCount();
    for (int col = 0; col < columns; ++col) {
        if (isIdColumn(col)) {
            continue;
        }
        QString header = model->headerData(col, Qt::Horizontal, Qt::DisplayRole).toString();
        QModelIndex index = model->index(row, col);
        if (header.contains("Дата", Qt::CaseInsensitive)) {
            model->setData(index, QDate::currentDate());
        } else {
            model->setData(index, this->getDefaultValueForColumn(col));
        }
    }
}

void BaseEditTableView::slotInsert(int row, const QVector<QStringList> &rows_v)
{
    if (!ensureEditable())
        return;
    for (const auto &_row : rows_v) {
        int col = 0;
        for (const auto &cell : _row) {
            if (!isIdColumn(col)) {
                this->model()->setData(this->model()->index(row, col), cell, Qt::EditRole);
            }
            ++col;
        }
        ++row;
    }
    this->view_repaint();
}

void BaseEditTableView::slotInsertBefore()
{
    if (!ensureEditable())
        return;
    QItemSelectionModel *select = this->selectionModel();
    if (select && select->hasSelection()) {
        QModelIndex index = select->currentIndex();
        if (!index.isValid())
            return;
        QVector<QStringList> rows_v;
        if (check_clipboard(this->model(), rows_v)) {
            int row = select->selectedRows().first().row();
            this->model()->insertRows(row, rows_v.size());
            this->slotInsert(row, rows_v);
            this->onRowsInsertedByUser();
        }
    }
    this->view_repaint();
}

void BaseEditTableView::slotInsertAfter()
{
    if (!ensureEditable())
        return;
    QItemSelectionModel *select = this->selectionModel();
    if (select && select->hasSelection()) {
        QModelIndex index = select->currentIndex();
        if (!index.isValid())
            return;
        QVector<QStringList> rows_v;
        if (check_clipboard(this->model(), rows_v)) {
            int row = select->selectedRows().first().row() + 1;
            this->model()->insertRows(row, rows_v.size());
            this->slotInsert(row, rows_v);
            this->onRowsInsertedByUser();
        }
    }
    this->view_repaint();
}

void BaseEditTableView::slotSelectAll()
{
    this->selectAll();
}

void BaseEditTableView::slotSave()
{
    if (!ensureEditable())
        return;
    emit this->save();
}
