#include "BaseTableView.h"
#include "Profiler.h"

//#include <QWebEnginePage>
//#include <QWebEngineView>

#ifdef CORE_HAS_PRINTSUPPORT
#  include <QPrintDialog>
#  include <QPrinter>
#  include <QPrinterInfo>
#endif
#include <QBuffer>
#include <QFileDialog>
#include <QPdfWriter>
#include <QPointer>
#include <QSettings>
#include <QTextDocument>

#include "aqp.h"
#include "CoreConfig.h"
#include "templates.h"

#include "BaseTableModel.h"

namespace {
QString toCsvCell(QString value)
{
    value.replace(QLatin1Char('"'), QStringLiteral("\"\""));
    return QLatin1Char('"') + value + QLatin1Char('"');
}
} // namespace

void get_html_header_stream(QStringList sl, QStringList sl_class, BaseTableView* tw, QTextStream &stream) {
    stream << "<thead><tr bgcolor=#f0f0f0>";
    for (int column = 0; column < sl.size(); column++) {
        if (tw ? (!tw->isColumnHidden(column)) : true) {
            QString data;
            QString style;
            QString class_str;
            if (sl.size() > column) {
                data = sl.at(column);
            }
            if (sl_class.size() > column) {
                class_str = sl_class.at(column);
            }
            stream << QString("<th><div") + class_str + style + QString(">%1</div></th>").arg(data);
        }
    }
    stream << "</tr></thead>";
}

void get_html_row_stream(QStringList sl, BaseTableView* tw, QTextStream &stream) {
    stream << "<tr>";
    for (int column = 0; column < sl.size(); column++) {
        if (tw ? (!tw->isColumnHidden(column)) : true) {
            QString data = sl.at(column);
            data.replace("<", "&lt;").replace(">", "&gt;");
            stream << QString("<td>%1</td>").arg(data);
        }
    }
    stream << "</tr>";
}

void get_csv_row_stream(QStringList sl, BaseTableView* tw, QTextStream &stream)
{
    QStringList visible_sl;
    for (int column = 0; column < sl.size(); column++) {
        if (!tw || !tw->isColumnHidden(column)) {
            visible_sl << toCsvCell(sl.at(column));
        }
    }
    stream << visible_sl.join(ELEMENTS_DELIMETER) << "\n";
}

BaseTableView::BaseTableView(QWidget *parent) :
    QTableView(parent)
{
    m_saveSettingsTimer = new QTimer(this);
    m_saveSettingsTimer->setSingleShot(true);
    m_saveSettingsTimer->setInterval(500); // сохраняем через 500 мс после последнего изменения
    connect(m_saveSettingsTimer, &QTimer::timeout, this, &BaseTableView::save_settings);

    //ContextMenuPolicy CHANGE!!!
    connect(this->horizontalHeader(), &QHeaderView::customContextMenuRequested, this, &BaseTableView::slotHeaderCustomMenuRequested);

    connectHeaderSaveSignals();
}

BaseTableView::~BaseTableView()
{

}

void BaseTableView::setModel(QAbstractItemModel *model) {
    QTableView::setModel(model);
    this->view_repaint();
}

QVariant BaseTableView::selectedRowValue(int column, int role) const {
    QItemSelectionModel *select = this->selectionModel();
    if (select && select->hasSelection() && this->model()) {
        QModelIndex index = select->currentIndex();
        if (index.isValid()) {
            return this->model()->data(this->model()->index(index.row(), column), role);
        }
    }
    return QVariant();
}

void BaseTableView::fetch_model() const
{
    if (!model()) return;

    int previousRowCount = -1;
    while (this->model()->canFetchMore(QModelIndex())) {
        int currentRowCount = model()->rowCount();
        if (currentRowCount == previousRowCount) {
            break;
        }
        previousRowCount = currentRowCount;
        model()->fetchMore(QModelIndex());
    }
}

void BaseTableView::closeEvent(QCloseEvent *event)
{
    if (m_saveSettingsTimer && m_saveSettingsTimer->isActive()) {
        m_saveSettingsTimer->stop();
    }
    save_settings();
    QTableView::closeEvent(event);
}

void BaseTableView::connectHeaderSaveSignals()
{
    QHeaderView* header = horizontalHeader();
    if (!header) return;

    header->setContextMenuPolicy(Qt::CustomContextMenu);

    // Автоматически переподключаем контекстное меню заголовка (даже после setHorizontalHeader(FilterHeader))
    disconnect(header, &QHeaderView::customContextMenuRequested,
               this, &BaseTableView::slotHeaderCustomMenuRequested);
    connect(header, &QHeaderView::customContextMenuRequested,
            this, &BaseTableView::slotHeaderCustomMenuRequested);

    if (m_saveSettingsTimer) {
        disconnect(header, nullptr, m_saveSettingsTimer, nullptr);
        connect(header, &QHeaderView::sectionResized,
                m_saveSettingsTimer, QOverload<>::of(&QTimer::start));
        connect(header, &QHeaderView::sectionMoved,
                m_saveSettingsTimer, QOverload<>::of(&QTimer::start));
    }
}

void BaseTableView::saveExportData(const QByteArray& data, const QString& suffix)
{
    if (data.isEmpty())
        return;

#ifdef Q_OS_WASM
    const QString baseName = this->objectName().isEmpty() ? QStringLiteral("export") : this->objectName();
    const QString defaultFileName = QStringLiteral("%1_%2.%3")
                                        .arg(baseName, QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss")), suffix);
    QFileDialog::saveFileContent(data, defaultFileName);
#else
    const QString filename = this->file_dialog(suffix);
    if (!filename.isEmpty()) {
        QFile file(filename);
        if (file.open(QFile::WriteOnly)) {
            file.write(data);
            file.close();
        }
    }
#endif
}

void BaseTableView::requestExportOptions(std::function<void(bool pointsExport)> callback)
{
    const TableType type = this->get_table_type();
    if (type == TableType_MainTable || type == TableType_CalibrationRanges) {
        AQP::questionAsync(this,
                           tr("Параметры экспорта"),
                           tr("Экспортировать дополнительно измерения?"),
                           std::move(callback));
    } else {
        if (callback) callback(false);
    }
}

void BaseTableView::save_settings()
{
    if (objectName().isEmpty() || !horizontalHeader())
        return;

    const QByteArray state = horizontalHeader()->saveState();
    if (state.isEmpty())
        return;

#ifdef Q_OS_WASM
    QSettings settings(QSettings::NativeFormat, QSettings::UserScope,
                       __ORGANIZATION_NAME, qApp->applicationName());
#else
    QSettings settings(__ORGANIZATION_NAME, qApp->applicationName());
#endif

    const QString key = QString("%1/header_state").arg(objectName());
    settings.setValue(key, state);
    settings.sync();
}

void BaseTableView::restore_settings()
{
    connectHeaderSaveSignals();

    if (objectName().isEmpty() || !horizontalHeader())
        return;

#ifdef Q_OS_WASM
    QSettings settings(QSettings::NativeFormat, QSettings::UserScope,
                       __ORGANIZATION_NAME, qApp->applicationName());
#else
    QSettings settings(__ORGANIZATION_NAME, qApp->applicationName());
#endif

    const QString key = QString("%1/header_state").arg(objectName());
    const QByteArray state = settings.value(key).toByteArray();

    if (!state.isEmpty()) {
        // Временно блокируем таймер, чтобы восстановление не триггерило лишнюю запись
        QSignalBlocker blocker(horizontalHeader());
        horizontalHeader()->restoreState(state);
    }
}

void BaseTableView::slotHeaderCustomMenuRequested(QPoint pos)
{
    if (!this->model()) return;

    QMenu *menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);

    int index = this->horizontalHeader()->logicalIndexAt(pos);
    if (index != -1) {
        // 1. Специфичные пункты наследника (если есть)
        this->addCustomHeaderActions(menu, index);

        // 2. Стандартное "Скрыть столбец"
        if (index < this->model()->columnCount()) {
            QString name = this->model()->headerData(index, Qt::Horizontal, Qt::DisplayRole).toString();
            name.replace("\n", " ");
            QAction *hideAct = new QAction(tr("Скрыть столбец \"") + name + "\"", menu);
            hideAct->setData(index);
            menu->addAction(hideAct);
            connect(hideAct, &QAction::triggered, this, &BaseTableView::hide_column);
        }
    }

    // 3. Стандартное "Показать столбец" с проверкой canShowColumn(i)
    for (int i = 0; i < this->model()->columnCount(); ++i) {
        if (this->isColumnHidden(i) && this->canShowColumn(i)) {
            QString name = this->model()->headerData(i, Qt::Horizontal, Qt::DisplayRole).toString();
            name.replace("\n", " ");
            QAction *showAct = new QAction(tr("Показать столбец \"") + name + "\"", menu);
            showAct->setData(i);
            menu->addAction(showAct);
            connect(showAct, &QAction::triggered, this, &BaseTableView::show_column);
        }
    }

    if (!menu->isEmpty()) {
        menu->popup(this->horizontalHeader()->mapToGlobal(pos));
    } else {
        menu->deleteLater();
    }
}

void BaseTableView::copy_to_clipboard(QItemSelectionModel *select) {
    QModelIndex index = select->currentIndex();
    if (!index.isValid())
        return;

    QModelIndexList indexes = select->selectedRows();
    QString selected_text;

    foreach(const QModelIndex &current, indexes)
    {
        for (int col = 0; col < this->model()->columnCount(); ++col) {
            QVariant data = model()->data(model()->index(current.row(), col, current.parent()), Qt::DisplayRole);
            QString text = data.toString();
            selected_text.append(text);
            selected_text.append(';');
        }
        size_t size_to_remove = QString(ELEMENTS_DELIMETER).size();
        selected_text.remove(selected_text.size() - size_to_remove, size_to_remove);
        selected_text.append(ROW_DELIMETER);
    }
    size_t size_to_remove = QString(ROW_DELIMETER).size();
    selected_text.remove(selected_text.size() - size_to_remove, size_to_remove);
    QApplication::clipboard()->setText(selected_text);

    //qCDebug(logDebug()) << this->get_header();
    //qCDebug(logDebug()) << this->get_text();
}

QString BaseTableView::get_header()
{
    QStringList headers;
    for (int column = 0; column < this->model()->columnCount(); column++) {
        if (!this->isColumnHidden(column)) {
            QString h = this->model()->headerData(column, Qt::Horizontal).toString();
            h.replace(QLatin1Char('\n'), QLatin1Char(' '));
            headers.append(toCsvCell(h));
        }
    }
    return headers.join(ELEMENTS_DELIMETER) + QLatin1Char('\n');
}

QString BaseTableView::get_text(int row)
{
    QString text;
    if (!this->model())
        return text;

    if (row == -1) {
        this->fetch_model();
    }

    const int rowCount = this->model()->rowCount();
    const int colCount = this->model()->columnCount();

    auto formatRow = [this, colCount](int r) -> QString {
        QStringList row_sl;
        for (int column = 0; column < colCount; ++column) {
            if (!this->isColumnHidden(column)) {
                const QString cell = model()->data(model()->index(r, column)).toString();
                row_sl << toCsvCell(cell);
            }
        }
        return row_sl.join(ELEMENTS_DELIMETER) + QLatin1Char('\n');
    };

    if (row == -1) {
        for (int r = 0; r < rowCount; ++r) {
            text += formatRow(r);
        }
    } else if (row >= 0 && row < rowCount) {
        text += formatRow(row);
    }

    return text;
}

void BaseTableView::view_repaint() {
    this->view_repaint(-1, -1);
}

void BaseTableView::view_repaint(int row, int col) {
    //qCDebug(logDebug()) << row << col;

    bool was_stretched = horizontalHeader()->stretchLastSection();

    {
        //Profiler p1("BaseTableView resizeColumnsToContents");
        if (col != -1) {
            if ((col >= 0) && (col < this->model()->columnCount())) {
                this->resizeColumnToContents(col);
            }
        } else {
            this->resizeColumnsToContents();
        }
    }
    {
        //Profiler p1("BaseTableView resizeRowsToContents");
        if (row != -1) {
            if ((row >= 0) && (row < this->model()->rowCount())) {
                this->resizeRowToContents(row);
            }
        } else {
            this->resizeRowsToContents();
        }
    }

    this->horizontalHeader()->setStretchLastSection(was_stretched);
    // Если столбцы есть, принудительно растягиваем последний
    if (this->model()->columnCount() > 0) {
        int last_column = model()->columnCount() - 1;
        this->horizontalHeader()->setSectionResizeMode(last_column, QHeaderView::Stretch);
    }

    {
        //Profiler p1("BaseTableView repaint");
        //this->repaint();
    }
}

void BaseTableView::set_row_height(int row, int height) {
    if ((row > -1) && (row < this->model()->rowCount())) {
        if (height > this->rowHeight(row)) {
            this->setRowHeight(row, height);
        }
    }
}

void BaseTableView::set_col_width(int col, int width) {
    if ((col > -1) && (col < this->model()->columnCount())) {
        if (width > this->columnWidth(col)) {
            this->setColumnWidth(col, width);
        }
    }
}
void BaseTableView::hide_column() {
    QAction *Hide = qobject_cast<QAction *>(sender());
    int index = Hide->data().toInt();

    if (index < this->model()->columnCount()) {
        this->setColumnHidden(index, true);
    }

    if (m_saveSettingsTimer) {
        m_saveSettingsTimer->start();
    }
}

void BaseTableView::show_column() {
    QAction *Show = qobject_cast<QAction *>(sender());
    int index = Show->data().toInt();

    if (index < this->model()->columnCount()) {
        this->setColumnHidden(index, false);
    }

    if (m_saveSettingsTimer) {
        m_saveSettingsTimer->start();
    }
}

void BaseTableView::get_html_head(QTextStream &stream) {
    QString page_title = "Заголовок страницы";

    stream << "<html>"
           "<head>"
           "<meta name='qrichtext' content='1' charset='UTF-8'>"
           << QString("<title>%1</title>").arg(page_title);
    stream << "<style type='text/css' media='screen'>"
           "table {width: 100%; font-size: 12px; border-color: black}"
           "table th div.shrink {white-space:nowrap}"
           "table th div.small_expand {white-space:nowrap; width: 15%;}"
           "table th div.expand {white-space:nowrap; width: 25%;}"
           "</style>";
    stream << "</head>"
           "<body bgcolor=#ffffff link=#5000A0>";
//    "table th {word-break: break-word;}"
//    "table th.shrink {white-space:nowrap;}"
//    "table th.expand {white-space:nowrap;width: 25%;}"

//    "table {width: 100%; font-size: 12px; border-color: black}"
//    "table th div {transform: rotate(180deg); writing-mode:tb-rl;}" //not working - not supported https://doc.qt.io/qt-5/richtext-html-subset.html
//    "table td {white-space: pre-wrap;}"
}

void BaseTableView::get_html_table(TableType table_type, QString table_title, QString table_subtitle, QTextStream &stream, int header, int row) {
    Q_UNUSED(table_type);

    if (!this->model())
        return;

    if (row == -1) {
        this->fetch_model();
    }

    auto model = this->model();
    const int rowCount = model->rowCount();
    const int columnCount = model->columnCount();

    QStringList column_html;
    QStringList column_class_html;

    stream << QString("<h3>%1</h3>").arg(table_title);
    stream << QString("<h4>%1</h4>").arg(table_subtitle);
    stream << "<table border=1 cellspacing=0 cellpadding=2>"; // style='white-space:nowrap'

    for (int col = 0; col < this->model()->columnCount(); ++col) {
        auto header_text = this->model()->headerData(col, Qt::Horizontal).toString();
        header_text.replace("\n", " ");
        column_html << header_text;
        column_class_html << "";
    }

    if (header) {
        stream << "<thead><tr bgcolor=#f0f0f0>";
        for (int column = 0; column < columnCount; column++) {
            if (!this->isColumnHidden(column)) {
                QString data;
                QString style;
                QString class_str;
                if (column_html.size() > column) {
                    data = column_html.at(column); //model->headerData(column, Qt::Horizontal).toString().simplified();
                }
                if (column_class_html.size() > column) {
                    class_str = column_class_html.at(column);
                }
                //data.replace(" ", "<br>");
                stream << QString("<th><div") + class_str + style + QString(">%1</div></th>").arg(data);
            }
        }
        stream << "</tr></thead>";
    }

    if (row == -1) {
        for (int row = 0; row < rowCount; row++) {
            stream << "<tr>";
            for (int column = 0; column < columnCount; column++) {
                if (!this->isColumnHidden(column)) {
                    QString data = model->data(model->index(row, column)).toString().simplified();
                    data.replace("<", "&lt;").replace(">", "&gt;");
                    //data.replace(", ", ",<br>");
                    //data.replace(" = ", "&nbsp;=&nbsp;");
                    //                if (column > 1) {
                    //                   data.replace(", ", ",<br>");
                    //                   data.replace(" ", "&nbsp;");
                    //                }
                    //out << QString("<td bkcolor=0>%1</td>").arg((!data.isEmpty()) ? data : QString("&nbsp;"));
                    stream << QString("<td>%1</td>").arg(data);
                }
            }
            stream << "</tr>";
        }
    } else {
        if (rowCount > row) {
            stream << "<tr>";
            for (int column = 0; column < columnCount; column++) {
                if (!this->isColumnHidden(column)) {
                    QString data = model->data(model->index(row, column)).toString().simplified();
                    data.replace("<", "&lt;").replace(">", "&gt;");
                    stream << QString("<td>%1</td>").arg(data);
                }
            }
            stream << "</tr>";
        }
    }
    stream << "</table>"
              "</body>"
              "</html>";
}

void BaseTableView::get_html(QTextStream &stream) {
    int header = 1;
    int row = -1;
    switch (this->get_table_type()) {
        case TableType_MainTable:
        case TableType_CalibrationRanges:
            if (!this->selectedIndexes().empty()) {
                row = this->selectedIndexes().front().row();
            }
        break;
        default:

        break;
    }

    this->set_table_title();
    this->set_table_subtitle();

    this->get_html_head(stream);
    this->get_html_table(this->get_table_type(), this->_table_title, this->_table_subtitle, stream, header, row);
}

void BaseTableView::get_html_stream(QTextStream &stream, bool pointsExport)
{
    this->get_html(stream);

    const TableType type = this->get_table_type();
    if ((type == TableType_MainTable || type == TableType_CalibrationRanges) && pointsExport) {
        this->get_points_html(stream, 0);
    }
}

void BaseTableView::get_csv_stream(QTextStream &stream, bool pointsExport)
{
    int row = -1;
    const TableType type = this->get_table_type();
    if (type == TableType_MainTable || type == TableType_CalibrationRanges) {
        if (!this->selectedIndexes().empty()) {
            row = this->selectedIndexes().front().row();
        }
    }

    stream << this->get_header();
    stream << this->get_text(row);

    if ((type == TableType_MainTable || type == TableType_CalibrationRanges) && pointsExport) {
        this->get_points_csv(stream, 0);
    }
}

void BaseTableView::slot_print() {
    if (this->check_empty()) return;

#ifndef CORE_HAS_PRINTSUPPORT
    // Fallback: в этой сборке печати нет; предлагаем PDF-экспорт
    AQP::warning(this, tr("Печать недоступна"),
                 tr("Печать на принтер не поддерживается в этой сборке."),
                 tr("Используйте «Экспорт в PDF»."), 0, 5000);
    return;
#else
    QScopedPointer<QPrinter> printer(new QPrinter());
    // NOTE: setOutputFormat(QPrinter::PdfFormat) для реальной печати не нужен —
    //       это, вероятно, артефакт прошлой версии метода. Можно убрать.
    printer->setPageOrientation(QPageLayout::Landscape);

    if (QPrinterInfo::availablePrinters().isEmpty()) {
        AQP::warning(this, tr("Внимание"), tr("Ошибка"),
                     tr("Нет настроенных принтеров"), 0, 10000);
        return;
    }

    QPrintDialog dialog(printer.get(), this);
    if (dialog.exec() != QDialog::Accepted) return;

    QString html;
    QTextStream stream(&html);
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    stream.setCodec("UTF-8");
#endif
    this->get_html_stream(stream);

    QTextDocument document;
    document.setHtml(html);
    document.print(printer.get());
#endif
}

void BaseTableView::slot_export_html()
{
    if (this->check_empty()) return;

    QPointer<BaseTableView> self(this);
    requestExportOptions([self](bool pointsExport) {
        if (!self) return;
        QString html;
        QTextStream stream(&html);
        self->get_html(stream);
        const TableType type = self->get_table_type();
        if ((type == TableType_MainTable || type == TableType_CalibrationRanges) && pointsExport) {
            self->get_points_html(stream, 0);
        }
        self->saveExportData(html.toUtf8(), QStringLiteral("html"));
    });
}

void BaseTableView::slot_export_pdf()
{
    if (this->check_empty()) return;

    QPointer<BaseTableView> self(this);
    requestExportOptions([self](bool pointsExport) {
        if (!self) return;
        QString print_string;
        QTextStream stream(&print_string);
        self->get_html(stream);
        const TableType type = self->get_table_type();
        if ((type == TableType_MainTable || type == TableType_CalibrationRanges) && pointsExport) {
            self->get_points_html(stream, 0);
        }

        QByteArray pdfBytes;
        QBuffer buffer(&pdfBytes);
        buffer.open(QIODevice::WriteOnly);

        QPdfWriter writer(&buffer);
        writer.setPageOrientation(QPageLayout::Landscape);

        QTextDocument document;
        document.setHtml(print_string);
        document.print(&writer);
        buffer.close();

        self->saveExportData(pdfBytes, QStringLiteral("pdf"));
    });
}

void BaseTableView::slot_export_csv()
{
    if (this->check_empty()) return;

    QPointer<BaseTableView> self(this);
    requestExportOptions([self](bool pointsExport) {
        if (!self) return;
        int row = -1;
        const TableType type = self->get_table_type();
        if (type == TableType_MainTable || type == TableType_CalibrationRanges) {
            if (!self->selectedIndexes().empty()) {
                row = self->selectedIndexes().front().row();
            }
        }

        QString csv;
        QTextStream stream(&csv);
        stream << self->get_header();
        stream << self->get_text(row);
        if ((type == TableType_MainTable || type == TableType_CalibrationRanges) && pointsExport) {
            self->get_points_csv(stream, 0);
        }

        QByteArray bytes("\xEF\xBB\xBF", 3);
        bytes.append(csv.toUtf8());
        self->saveExportData(bytes, QStringLiteral("csv"));
    });
}

void BaseTableView::slot_export_txt()
{
    if (this->check_empty())
        return;

    QString text = this->get_header();
    text += this->get_text();
    text.replace(ELEMENTS_DELIMETER, "\t");

    saveExportData(text.toUtf8(), QStringLiteral("txt"));
}

void BaseTableView::add_print_export_actions(QMenu *menu)
{
    const TableType type = this->get_table_type();
    if (type == TableType_MainTable && this->selectedIndexes().isEmpty()) {
        return;
    }

#ifdef CORE_HAS_PRINTSUPPORT
    QAction *print_action = new QAction(tr("Распечатать"), menu);
    connect(print_action, &QAction::triggered, this, &BaseTableView::slot_print);
    menu->addAction(print_action);
#endif
    QAction *export_html_action = new QAction(tr("Экспортировать в html"), menu);
    connect(export_html_action, &QAction::triggered, this, &BaseTableView::slot_export_html);
    menu->addAction(export_html_action);

    QAction *export_pdf_action = new QAction(tr("Экспортировать в pdf"), menu);
    connect(export_pdf_action, &QAction::triggered, this, &BaseTableView::slot_export_pdf);
    menu->addAction(export_pdf_action);

    QAction *export_csv_action = new QAction(tr("Экспортировать в csv"), menu);
    connect(export_csv_action, &QAction::triggered, this, &BaseTableView::slot_export_csv);
    menu->addAction(export_csv_action);
}

bool BaseTableView::check_empty() const {
    bool empty = !(this->model()->rowCount() > 0);
    if (empty) {
        QString title = "Ошибка";
        QString text = "Нет данных";
        QString detailed_text = "";
        AQP::warning(nullptr, title, text, detailed_text, 0, 10000);
    }
    return empty;
}

QString BaseTableView::file_dialog(QString file_suffix) {
    // auto test_model = qobject_cast<BaseTableModel*>(this->model());
    // QString filename = test_model->filename().replace(".csv", "." + file_suffix).replace(".xml", "." + file_suffix);

    // if (this->get_table_type() == TableType_TestsResult) {
    //     if (file_suffix == "csv") {
    //         QFileInfo fileinfo = QFileInfo(filename);
    //         QString filename_export = fileinfo.baseName() + "_export";
    //         fileinfo.setFile(fileinfo.dir(), filename_export + QString(".") + fileinfo.completeSuffix());
    //         filename = fileinfo.absoluteFilePath();
    //     }
    // }

    QString filename = "";

    QString caption(filename.isEmpty() ? QApplication::applicationDisplayName() : QFileInfo(filename).fileName());
    QString dir(filename.isEmpty() ? QString(".") : filename);
    QString filter(filename.isEmpty() ? file_suffix : QFileInfo(filename).completeSuffix());

    //qCDebug(logDebug) << file_suffix << filename << caption << dir << filter;

    filename = QFileDialog::getSaveFileName(this,
            tr("%1 - Экспортировать").arg(caption),
            dir,
            tr("Файлы *.%1 (*.%1)").arg(filter));

    //qCDebug(logDebug) << filename;

    return filename;
}
