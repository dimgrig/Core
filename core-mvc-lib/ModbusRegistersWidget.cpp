#include "ModbusRegistersWidget.h"

#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSplitter>

#include <core-modbus-lib/ModbusCsvImporter.h>
#include <core-modbus-lib/ModbusRegister.h>
#include <core-modbus-lib/ModbusRegisterSerializer.h>
#include <core-widgets-lib/aqp.h>

#include "TableShortcutHandler.h"

ModbusRegistersWidget::ModbusRegistersWidget(QWidget *parent)
    : QWidget(parent)
{
    _modbus_registers_delegate      = new ModbusRegistersItemDelegate(this);
    _modbus_registers_table_view  = new ModbusRegistersTableView(this);
    _modbus_registers_edit_bar    = new EditBar(this);

    setupUI();
    connect_signal_slot();
}

ModbusRegistersWidget::~ModbusRegistersWidget() = default;

void ModbusRegistersWidget::setupUI()
{
    QVBoxLayout *layout = new QVBoxLayout(this);

    _modbus_registers_edit_bar->setButtonVisible(EditBar::Button::Add, true);
    _modbus_registers_edit_bar->setButtonVisible(EditBar::Button::AddBefore, false);
    _modbus_registers_edit_bar->setButtonVisible(EditBar::Button::AddAfter, false);
    _modbus_registers_edit_bar->setButtonVisible(EditBar::Button::Copy, false);
    _modbus_registers_edit_bar->setButtonVisible(EditBar::Button::Cut, false);
    _modbus_registers_edit_bar->setButtonVisible(EditBar::Button::Paste, false);
    _modbus_registers_edit_bar->setButtonVisible(EditBar::Button::PasteBefore, false);
    _modbus_registers_edit_bar->setButtonVisible(EditBar::Button::PasteAfter, false);
    _modbus_registers_edit_bar->setButtonVisible(EditBar::Button::Delete, true);
    _modbus_registers_edit_bar->setButtonVisible(EditBar::Button::Save, true);
    _modbus_registers_edit_bar->setButtonVisible(EditBar::Button::Print, false);
    _modbus_registers_edit_bar->setButtonVisible(EditBar::Button::Import, true);
    _modbus_registers_edit_bar->setButtonVisible(EditBar::Button::Export, true);
    _modbus_registers_edit_bar->setButtonVisible(EditBar::Button::Report, false);
    _modbus_registers_edit_bar->setButtonVisible(EditBar::Button::Cancel, false);
    _modbus_registers_edit_bar->setButtonVisible(EditBar::Button::Ok, false);
    _modbus_registers_edit_bar->setButtonVisible(EditBar::Button::RunAll, false);
    _modbus_registers_edit_bar->setButtonVisible(EditBar::Button::Custom1, false);
    _modbus_registers_edit_bar->setButtonVisible(EditBar::Button::Custom2, false);
    _modbus_registers_edit_bar->setButtonVisible(EditBar::Button::Custom3, false);
    _modbus_registers_edit_bar->disable_separators();

    _modbus_registers_table_model = new ModbusRegistersTableModel(ModbusRegister::tableHeaderSpec(), this);
    _modbus_registers_table_model->set_editable(true);

    _json_editor = new JsonEditorWidget(this);
    _json_editor->setTableModel(_modbus_registers_table_model);
    _json_editor->setEnabled(true);
    _json_editor->setJson("{\n    \"mdum\": []\n}");

    QSplitter *_modbus_splitter = new QSplitter(this);
    _modbus_splitter->setOrientation(Qt::Horizontal);

    QWidget *modbus_table_view_w = new QWidget(this);
    QVBoxLayout *modbus_table_view_l = new QVBoxLayout(modbus_table_view_w);
    modbus_table_view_l->setContentsMargins(0, 0, 0, 0);

    QHBoxLayout *topBarLayout = new QHBoxLayout();
    topBarLayout->addWidget(_modbus_registers_edit_bar);
    topBarLayout->addStretch();

    modbus_table_view_l->addLayout(topBarLayout);
    modbus_table_view_l->addWidget(_modbus_registers_table_view);

    _modbus_splitter->addWidget(modbus_table_view_w);
    _modbus_splitter->addWidget(_json_editor);

    layout->addWidget(_modbus_splitter);
    setLayout(layout);

    this->setProperty("_modbus_table_model", QVariant::fromValue<ModbusRegistersTableModel*>(_modbus_registers_table_model));
    this->setProperty("_modbus_table_view", QVariant::fromValue<ModbusRegistersTableView*>(_modbus_registers_table_view));
    this->setProperty("_json_editor", QVariant::fromValue<JsonEditorWidget*>(_json_editor));

    _modbus_registers_table_view->setObjectName("modbus_table_view");
    _modbus_registers_table_view->setEditTriggers(QAbstractItemView::AllEditTriggers);
    _modbus_registers_table_view->setModel(_modbus_registers_table_model);
    _modbus_registers_table_view->setItemDelegate(_modbus_registers_delegate);
    _modbus_registers_table_view->verticalHeader()->setDefaultAlignment(Qt::AlignVCenter | Qt::AlignRight);
    _modbus_registers_table_view->resizeColumnsToContents();
    _modbus_registers_table_view->horizontalHeader()->setFixedHeight(50);
    _modbus_registers_table_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    _modbus_registers_table_view->setSelectionMode(QAbstractItemView::SingleSelection);
    _modbus_registers_table_view->horizontalHeader()->setStretchLastSection(true);

    // По умолчанию скрываем расширенные колонки (доступны в контекстном меню заголовка)
    _modbus_registers_table_view->setColumnHidden(ModbusRegister::MC_Scale, true);
    _modbus_registers_table_view->setColumnHidden(ModbusRegister::MC_TransactionGroup, true);
    _modbus_registers_table_view->setColumnHidden(ModbusRegister::MC_Comment, true);

    tsh.registerTableView(_modbus_registers_table_view);
    _modbus_registers_table_view->set_editable(true);
}

void ModbusRegistersWidget::connect_signal_slot()
{
    connect(_modbus_registers_edit_bar->tb_add, &QToolButton::clicked, _modbus_registers_table_view, &ModbusRegistersTableView::slotAddAfter);
    connect(_modbus_registers_edit_bar->tb_delete, &QToolButton::clicked, _modbus_registers_table_view, &ModbusRegistersTableView::slotDelete);
    connect(_modbus_registers_table_model, &ModbusRegistersTableModel::modified, this, [this](bool modified) {
        _modbus_registers_edit_bar->tb_save->setEnabled(modified);
    });
    connect(_modbus_registers_edit_bar->tb_save, &QToolButton::clicked, _modbus_registers_table_model, &ModbusRegistersTableModel::save);
    connect(_modbus_registers_edit_bar->tb_save, &QToolButton::clicked, this, [this]() {
        _modbus_registers_edit_bar->tb_save->setEnabled(false);
    });
    connect(_modbus_registers_table_view, &BaseEditTableView::save, _modbus_registers_edit_bar->tb_save, &QToolButton::click);

    connect(_modbus_registers_edit_bar->tb_import, &QToolButton::clicked, this, &ModbusRegistersWidget::importRegisters);
    connect(_modbus_registers_edit_bar->tb_export, &QToolButton::clicked, this, &ModbusRegistersWidget::exportRegisters);

    connect(_json_editor, &JsonEditorWidget::applyRequested, this, [this](const QString&) {
        _modbus_registers_table_model->save();
        _modbus_registers_edit_bar->tb_save->setEnabled(false);
    });

    auto update_json_editor_from_model = [this]() {
        QJsonObject rootObject;
        rootObject.insert("mdum", this->_modbus_registers_table_model->getJsonArray());
        QJsonDocument document(rootObject);
        this->_json_editor->setJson(document.toJson(QJsonDocument::Indented));
    };
    connect(_modbus_registers_table_model, &QAbstractItemModel::dataChanged, this, update_json_editor_from_model);
    connect(_modbus_registers_table_model, &QAbstractItemModel::rowsInserted, this, update_json_editor_from_model);
    connect(_modbus_registers_table_model, &QAbstractItemModel::rowsRemoved, this, update_json_editor_from_model);
    connect(_modbus_registers_table_model, &QAbstractItemModel::modelReset, this, update_json_editor_from_model);
}

void ModbusRegistersWidget::importRegisters()
{
    const QString filter = tr("Карта регистров (*.json *.csv);;JSON (*.json);;CSV (*.csv)");
#ifdef Q_OS_WASM
    QFileDialog::getOpenFileContent(filter, [this](const QString& fileName, const QByteArray& content) {
        if (fileName.isEmpty() || content.isEmpty()) return;
        applyImportedContent(fileName, content);
    });
#else
    const QString filePath = QFileDialog::getOpenFileName(this, tr("Импорт регистров Modbus"), QString(), filter);
    if (filePath.isEmpty()) return;

    QFile f(filePath);
    if (!f.open(QIODevice::ReadOnly)) {
        AQP::warning(this, tr("Ошибка импорта"), tr("Не удалось открыть файл: %1").arg(filePath));
        return;
    }
    applyImportedContent(filePath, f.readAll());
#endif
}

void ModbusRegistersWidget::applyImportedContent(const QString& fileName, const QByteArray& content)
{
    const QString ext = QFileInfo(fileName).suffix().toLower();
    if (ext == QLatin1String("csv")) {
        bool ok = false;
        QString error;
        QStringList warnings;
        const ModbusRegisterMap map = ModbusCsvImporter::loadFromText(1, QString::fromUtf8(content), &ok, &error, &warnings);
        if (!ok) {
            AQP::warning(this, tr("Ошибка импорта CSV"), error);
            return;
        }
        const QJsonObject root = ModbusRegisterSerializer::toJsonObject(1, map);
        _modbus_registers_table_model->setJson(root["mdum"].toArray());
        _modbus_registers_table_model->set_modified(true);
        if (!warnings.isEmpty()) {
            AQP::warning(this, tr("Импорт CSV завершён с предупреждениями"), warnings.join(QLatin1Char('\n')));
        }
    } else {
        QJsonParseError err;
        const QJsonDocument doc = QJsonDocument::fromJson(content, &err);
        if (err.error != QJsonParseError::NoError || !doc.isObject() || !doc.object().contains("mdum")) {
            AQP::warning(this, tr("Ошибка импорта JSON"),
                         tr("Некорректный формат файла JSON: %1").arg(err.errorString()));
            return;
        }
        _modbus_registers_table_model->setJson(doc);
        _modbus_registers_table_model->set_modified(true);
    }
}

void ModbusRegistersWidget::exportRegisters()
{
    QJsonObject root;
    root.insert("mdum", _modbus_registers_table_model->getJsonArray());

#ifdef Q_OS_WASM
    const ModbusRegisterMap map = ModbusRegisterSerializer::fromJsonObject(1, root);
    const QString csv = ModbusCsvImporter::exportToCsv(1, map);
    QByteArray bytes("\xEF\xBB\xBF", 3);
    bytes.append(csv.toUtf8());
    QFileDialog::saveFileContent(bytes, QStringLiteral("modbus_registers.csv"));
#else
    QString selectedFilter;
    const QString filter = tr("CSV (*.csv);;JSON (*.json)");
    const QString filePath = QFileDialog::getSaveFileName(this, tr("Экспорт регистров Modbus"),
                                                          QStringLiteral("modbus_registers.csv"),
                                                          filter, &selectedFilter);
    if (filePath.isEmpty()) return;

    const bool asCsv = filePath.endsWith(QLatin1String(".csv"), Qt::CaseInsensitive) ||
                       selectedFilter.contains(QLatin1String("CSV"), Qt::CaseInsensitive);

    if (asCsv) {
        const ModbusRegisterMap map = ModbusRegisterSerializer::fromJsonObject(1, root);
        QString err;
        if (!ModbusCsvImporter::saveFile(1, filePath, map, &err)) {
            AQP::warning(this, tr("Ошибка экспорта CSV"), err);
        }
    } else {
        QFile f(filePath);
        if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            AQP::warning(this, tr("Ошибка экспорта JSON"), tr("Не удалось открыть файл для записи: %1").arg(filePath));
            return;
        }
        f.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    }
#endif
}
