#include "DynamicListWidget.h"

#include <QAction>
#include <QInputDialog>
#include <QMenu>
#include <QPointer>

#include "aqp.h"

DynamicListWidget::DynamicListWidget(QWidget *parent)
    : QListWidget(parent)
{
    setupContextMenu();
    // Отключаем встроенное редактирование, чтобы редактирование шло только через меню
    setEditTriggers(QAbstractItemView::NoEditTriggers);

    connect(this, &QListWidget::doubleClicked, this, &DynamicListWidget::onEditItem);
}

QStringList DynamicListWidget::getItems() const
{
    QStringList result;
    for (int i = 0; i < count(); ++i) {
        result << item(i)->text();
    }
    return result;
}

void DynamicListWidget::setItems(const QStringList &items)
{
    clear();
    for (const QString &text : items) {
        addItem(text);
    }
}

void DynamicListWidget::setupContextMenu()
{
    // Устанавливаем политику контекстного меню
    setContextMenuPolicy(Qt::CustomContextMenu);
    connect(this, &QWidget::customContextMenuRequested,
            this, &DynamicListWidget::showContextMenu);
}

void DynamicListWidget::showContextMenu(const QPoint &pos)
{
    QMenu *contextMenu = new QMenu(this);
    contextMenu->setAttribute(Qt::WA_DeleteOnClose);

    QAction *addAction    = contextMenu->addAction(tr("Добавить"));
    QAction *editAction   = contextMenu->addAction(tr("Редактировать"));
    QAction *deleteAction = contextMenu->addAction(tr("Удалить"));

    const bool hasCurrentItem = (currentItem() != nullptr);
    editAction->setEnabled(hasCurrentItem);
    deleteAction->setEnabled(hasCurrentItem);

    connect(addAction,    &QAction::triggered, this, &DynamicListWidget::onAddItem);
    connect(editAction,   &QAction::triggered, this, &DynamicListWidget::onEditItem);
    connect(deleteAction, &QAction::triggered, this, &DynamicListWidget::onDeleteItem);

    contextMenu->popup(viewport()->mapToGlobal(pos));
}

void DynamicListWidget::onAddItem()
{
    QPointer<DynamicListWidget> self(this);
    AQP::getTextAsync(this, tr("Добавление"), tr("Введите наименование элемента:"),
                      [self](const QString &rawText, bool ok) {
                          if (!self || !ok) return;

                          const QString text = rawText.trimmed();
                          if (text.isEmpty()) {
                              AQP::warning(self, tr("Внимание"), tr("Ошибка"),
                                           tr("Наименование не может быть пустым"), 0, 3000);
                              return;
                          }

                          auto *item = new QListWidgetItem(text);
                          self->addItem(item);
                          self->setCurrentItem(item);
                          emit self->itemsChanged();
                      });
}

void DynamicListWidget::onEditItem()
{
    this->editItem(currentItem());
}

void DynamicListWidget::onDeleteItem()
{
    this->deleteItem(currentItem());
}

void DynamicListWidget::editItem(QListWidgetItem *item)
{
    if (!item) return;

    const int row = this->row(item);
    if (row < 0) return;

    QPointer<DynamicListWidget> self(this);
    AQP::getTextAsync(this, tr("Редактирование"), tr("Редактирование элемента:"),
                      [self, row](const QString &rawText, bool ok) {
                          if (!self || !ok) return;
                          QListWidgetItem *target = self->item(row);
                          if (!target) return;

                          const QString newText = rawText.trimmed();
                          if (newText.isEmpty()) {
                              AQP::warning(self, tr("Внимание"), tr("Ошибка"),
                                           tr("Наименование не может быть пустым"), 0, 3000);
                              return;
                          }
                          if (newText == target->text()) return;

                          target->setText(newText);
                          emit self->itemsChanged();
                      }, QLineEdit::Normal, item->text());
}

void DynamicListWidget::deleteItem(QListWidgetItem *item)
{
    if (!item) return;

    const int row = this->row(item);
    if (row < 0) return;

    QPointer<DynamicListWidget> self(this);
    AQP::questionAsync(this,
                       tr("Удаление"),
                       tr("Удалить элемент «%1»?").arg(item->text()),
                       [self, row](bool confirmed) {
                           if (!self || !confirmed) return;
                           if (row < 0 || row >= self->count()) return;

                           delete self->takeItem(row);
                           emit self->itemsChanged();
                       });
}

