#include "functions_widgets.h"

#include <QApplication>
#include <QScreen>
#include <QTableView>

void delegate_selection_paint(QPainter *painter,
                              const QStyleOptionViewItem &option,
                              QStyleOptionViewItem &opt,
                              const QModelIndex &index) {
    const QWidget *widget = option.widget;
    QString str = qvariant_cast<QString>(index.data())+ "\n";
    str += QString::number(qvariant_cast<float>(index.data(Qt::UserRole)));
    opt.text = "";
    QStyle *style = widget ? widget->style() : QApplication::style();

    if (option.state & QStyle::State_Selected) {
        // White pen while selection
        painter->setPen(Qt::white);
        painter->setBrush(option.palette.highlightedText());
        // This call will take care to draw, dashed line while selecting
        style->drawControl(QStyle::CE_ItemViewItem, &opt, painter, widget);
    } else {
#if QT_VERSION > QT_VERSION_CHECK(6, 0, 0)
        painter->setPen(QPen(option.palette.color(QPalette::Text), 0));
#else
        painter->setPen(QPen(option.palette.foreground(), 0));
#endif
        painter->setBrush(qvariant_cast<QBrush>(index.data(Qt::ForegroundRole)));
    }
}

void centerOnActiveWindowScreen(QWidget* widget)
{
    if (!widget)
        return;

    widget->adjustSize();

    QScreen* screen = nullptr;
    QWidget* refWindow = widget->parentWidget() ? widget->parentWidget()->window() : QApplication::activeWindow();
    if (!refWindow) {
        // Fallback: берём первое видимое окно верхнего уровня (MainWindow)
        for (QWidget* w : QApplication::topLevelWidgets()) {
            if (w != widget && w->isVisible()) {
                refWindow = w;
                break;
            }
        }
    }

    if (refWindow) {
        screen = QGuiApplication::screenAt(refWindow->frameGeometry().center());
    }
    if (!screen) {
        screen = QGuiApplication::primaryScreen();
    }
    if (!screen)
        return;

    const QRect screenRect = screen->availableGeometry();
    const QSize size = widget->frameGeometry().isEmpty() ? widget->size() : widget->frameGeometry().size();
    const QPoint topLeft(
        screenRect.center().x() - size.width() / 2,
        screenRect.center().y() - size.height() / 2
        );
    widget->move(topLeft);
}

void center_dialog_mainwindow(QDialog* dialog)
{
    centerOnActiveWindowScreen(dialog);
}

void center_dialog(QDialog* dialog) {
    if (!dialog) return;

    QTableView* table_view = nullptr;
    QWidget* current_parent = dynamic_cast<QWidget*>(dialog->parent());
    while (current_parent && !table_view) {
        table_view = qobject_cast<QTableView*>(current_parent);
        current_parent = current_parent->parentWidget();
    }

    // Если есть родительский виджет (например, таблица), центрируем относительно него
    if (table_view != nullptr) {
        QPoint parentCenter = table_view->mapToGlobal(table_view->rect().center());
        dialog->move(
            parentCenter.x() - dialog->width() / 2,
            parentCenter.y() - dialog->height() / 2
            );
    }
    // Иначе центрируем относительно курсора
    else {
        QPoint cursorPos = QCursor::pos();
        dialog->move(
            cursorPos.x() - dialog->width() / 2,
            cursorPos.y() - dialog->height() / 2
            );
    }
}

