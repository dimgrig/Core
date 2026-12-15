#include "CalibrationDelegate.h"

#include <QKeyEvent>
#include "CalibrationRangesDialog.h"

CalibrationDelegate::CalibrationDelegate(Options options, QObject* parent)
    : QStyledItemDelegate(parent)
    , m_options(std::move(options))
{
}

QWidget* CalibrationDelegate::createEditor(QWidget* parent, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    Q_UNUSED(parent);
    Q_UNUSED(option);
    Q_UNUSED(index);
    return nullptr;
}

bool CalibrationDelegate::editorEvent(QEvent* event,
                                      QAbstractItemModel* model,
                                      const QStyleOptionViewItem& option,
                                      const QModelIndex& index)
{
    if (event->type() == QEvent::MouseButtonDblClick || event->type() == QEvent::KeyPress) {
        if (event->type() == QEvent::KeyPress) {
            auto* ke = static_cast<QKeyEvent*>(event);
            if (ke->key() != Qt::Key_Enter &&
                ke->key() != Qt::Key_Return &&
                ke->key() != Qt::Key_Space) {
                return QStyledItemDelegate::editorEvent(event, model, option, index);
            }
        }

        _table_view = nullptr;
        QWidget* current_parent = qobject_cast<QWidget*>(parent());
        while (current_parent && !_table_view) {
            _table_view = qobject_cast<QTableView*>(current_parent);
            current_parent = current_parent->parentWidget();
        }

        QAbstractItemModel* rangesModel = m_options.rangesModelProvider ? m_options.rangesModelProvider() : nullptr;
        if (_table_view && rangesModel) {
            const int row = index.row();
            const int rowId = _table_view->model()->data(_table_view->model()->index(row, m_options.idColumn)).toInt();
            const QString comment = _table_view->model()->data(_table_view->model()->index(row, m_options.calibrationIdColumn)).toString();
            const QString polynom = _table_view->model()->data(_table_view->model()->index(row, m_options.polynomColumn)).toString();
            const QString uniqueId = m_options.ownerIdResolver ? m_options.ownerIdResolver(rowId) : QString::number(rowId);

            auto* dialog = new CalibrationRangesDialog(rangesModel, m_options.fetchAllRows, _table_view);
            dialog->setWindowModality(Qt::WindowModal);
            dialog->setAttribute(Qt::WA_DeleteOnClose, true);
            dialog->setUniqueId(uniqueId);
            dialog->setSelectedCalibrationRange(comment, polynom);

            _table_view->selectRow(row);

            QPointer<CalibrationDelegate> self(this);
            QPointer<QTableView> safeView(_table_view);
            const int savedRow = row;

            connect(dialog, &QDialog::accepted, dialog,
                    [self, safeView, dialog, rowId, savedRow]() {
                        if (!self) return;

                        int selectedCalId = 0;
                        QString selectedPolynom;
                        if (!dialog->isResetSelected()) {
                            selectedCalId   = dialog->get_selected_calibration_id();
                            selectedPolynom = dialog->get_selected_polynom_str();
                        }

                        if (self->m_options.onApplied) {
                            self->m_options.onApplied(rowId, selectedCalId, selectedPolynom);
                        }

                        if (safeView && savedRow != -1) {
                            safeView->selectRow(savedRow);
                        }
                    });

            dialog->open();
        }

        return true;
    }
    return QStyledItemDelegate::editorEvent(event, model, option, index);
}

void CalibrationDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    QStyleOptionViewItem opt(option);
    initStyleOption(&opt, index);
    QStyledItemDelegate::paint(painter, opt, index);
}
