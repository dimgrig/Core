#include "JournalTableView.h"

#include <QDateTime>
#include <QPointer>

#include <core-lib/CoreConfig.h>
#include <core-widgets-lib/aqp.h>
#include <core-mvc-lib/JournalTableModel.h>

JournalTableView::JournalTableView(QWidget *parent)
    : BaseEditTableView(parent)
{
}

JournalTableView::~JournalTableView() = default;


void JournalTableView::slot_export_csv()
{
    auto *journalModel = qobject_cast<JournalTableModel*>(this->model());
    if (!journalModel) {
        BaseTableView::slot_export_csv();
        return;
    }

    QPointer<JournalTableView> self(this);
    emit journalModel->exportAllRequested([self](const QList<JournalEntryDTO>& entries, const QString& error) {
        if (!self) return;

        if (!error.isEmpty()) {
            AQP::warning(self, tr("Ошибка экспорта"), error);
            return;
        }
        if (entries.isEmpty()) {
            AQP::warning(self, tr("Экспорт"), tr("Нет данных для экспорта"));
            return;
        }

        auto toCsvCell = [](QString val) -> QString {
            val.replace(QLatin1Char('"'), QStringLiteral("\"\""));
            return QLatin1Char('"') + val + QLatin1Char('"');
        };

        QString csv = self->get_header();

        const int colCount = self->model()->columnCount();
        for (const auto& dto : entries) {
            QStringList rowCells;
            for (int col = 0; col < colCount; ++col) {
                if (self->isColumnHidden(col))
                    continue;

                QString cellText;
                switch (col) {
                case JournalIdColumn:
                    cellText = QString::number(dto.id);
                    break;
                case JournalTimestampColumn:
                    cellText = QDateTime::fromSecsSinceEpoch(dto.timestamp)
                                   .toString(DATE_TIME_FORMAT_WITHOUT_MS);
                    break;
                case JournalLevelColumn:
                    cellText = dto.level_text;
                    break;
                case JournalCategoryColumn:
                    cellText = dto.category;
                    break;
                case JournalMessageColumn:
                    cellText = dto.message;
                    break;
                default:
                    break;
                }
                rowCells << toCsvCell(cellText);
            }
            csv += rowCells.join(ELEMENTS_DELIMETER) + QLatin1Char('\n');
        }

        QByteArray bytes("\xEF\xBB\xBF", 3);
        bytes.append(csv.toUtf8());
        self->saveExportData(bytes, QStringLiteral("csv"));
    });
}
