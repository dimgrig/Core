#include "JsonEditorWidget.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QTimer>

#include <core-lib/Logger.h>
#include <core-widgets-lib/aqp.h>

#include "ModbusRegistersTableModel.h"

JsonEditorWidget::JsonEditorWidget(QWidget *parent)
    : QWidget(parent)
{
    setup_ui();

    m_validator = new JsonValidator(this);
    m_validationTimer = new QTimer(this);
    m_validationTimer->setSingleShot(true);
    m_validationTimer->setInterval(1000);

    QFont font("Consolas", 10);
    m_textEditor->setFont(font);
    m_normalStyle = m_textEditor->styleSheet();

    flashBackground(QColor(255, 255, 255));
    connect_signal_slot();

    setJson("{\n    \"mdum\": []\n}");
}

void JsonEditorWidget::setup_ui()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    m_splitter = new QSplitter(Qt::Vertical, this);

    QGroupBox *editorGroup = new QGroupBox("Редактор JSON", this);
    QVBoxLayout *editorLayout = new QVBoxLayout(editorGroup);

    QHBoxLayout *toolbarLayout = new QHBoxLayout();

    m_btnFormat = new QPushButton("Форматировать", this);
    m_btnFormat->setToolTip("Форматировать JSON с отступами");

    m_btnValidate = new QPushButton("Проверить", this);
    m_btnValidate->setToolTip("Проверить JSON на корректность");

    m_btnApply = new QPushButton("Применить", this);
    m_btnApply->setToolTip("Применить изменения к таблице");
    m_btnApply->setEnabled(false);

    toolbarLayout->addWidget(m_btnFormat);
    toolbarLayout->addWidget(m_btnValidate);
    toolbarLayout->addWidget(m_btnApply);
    toolbarLayout->addStretch();

    m_textEditor = new QPlainTextEdit(this);
    m_textEditor->setPlaceholderText("Введите JSON здесь...");
    m_textEditor->setLineWrapMode(QPlainTextEdit::NoWrap);

    editorLayout->addLayout(toolbarLayout);
    editorLayout->addWidget(m_textEditor);

    QGroupBox *validationGroup = new QGroupBox("Валидация", this);
    QVBoxLayout *validationLayout = new QVBoxLayout(validationGroup);

    m_validationOutput = new QTextEdit(this);
    m_validationOutput->setReadOnly(true);
    m_validationOutput->setMaximumHeight(100);
    m_validationOutput->setPlaceholderText("Здесь будут отображаться сообщения о валидации...");

    validationLayout->addWidget(m_validationOutput);

    m_splitter->addWidget(editorGroup);
    m_splitter->addWidget(validationGroup);
    m_splitter->setStretchFactor(0, 3);
    m_splitter->setStretchFactor(1, 1);

    QHBoxLayout *statusLayout = new QHBoxLayout();
    m_statusLabel = new QLabel("Готов", this);
    statusLayout->addWidget(m_statusLabel);
    statusLayout->addStretch();

    mainLayout->addWidget(m_splitter);
    mainLayout->addLayout(statusLayout);
}

void JsonEditorWidget::connect_signal_slot()
{
    connect(m_textEditor, &QPlainTextEdit::textChanged, this, &JsonEditorWidget::onTextChanged);
    connect(m_btnFormat, &QPushButton::clicked, this, &JsonEditorWidget::formatJson);
    connect(m_btnValidate, &QPushButton::clicked, this, &JsonEditorWidget::validateJson);
    connect(m_btnApply, &QPushButton::clicked, this, &JsonEditorWidget::applyChanges);
    connect(m_validationTimer, &QTimer::timeout, this, &JsonEditorWidget::validateJson);
}

void JsonEditorWidget::updateFromModel()
{
    if (!m_tableModel || m_isUpdatingToModel)
        return;

    m_isUpdatingFromModel = true;

    try {
        QString jsonString = m_tableModel->getJsonString();
        if (jsonString.isEmpty()) {
            jsonString = "{\n    \"mdum\": []\n}";
        }

        const QString formattedJson = formatJsonForDisplay(jsonString);
        m_textEditor->setPlainText(formattedJson);
        m_lastValidJson = formattedJson;
        m_hasUnsavedChanges = false;

        validateJson();
        m_statusLabel->setText("Данные загружены из модели");
        flashBackground(QColor(230, 240, 230));
    } catch (const std::exception &e) {
        qCDebug(logWarning()) << "Ошибка при обновлении из модели:" << e.what();
        m_validationOutput->setText(QString("Ошибка загрузки данных: %1").arg(e.what()));
    }

    m_isUpdatingFromModel = false;
}

void JsonEditorWidget::updateToModel()
{
    if (!m_tableModel || m_isUpdatingFromModel)
        return;

    m_isUpdatingToModel = true;

    try {
        const QString jsonText = getJson();
        QString structError;
        if (!m_validator->validateStructure(jsonText, structError)) {
            throw std::runtime_error(structError.toStdString());
        }

        if (m_tableModel->setJson(jsonText)) {
            m_lastValidJson = jsonText;
            m_hasUnsavedChanges = false;
            m_statusLabel->setText("Данные успешно применены к модели");
            emit applyRequested(jsonText);
            flashBackground(QColor(230, 255, 230));
        } else {
            throw std::runtime_error("Модель не приняла данные");
        }
    } catch (const std::exception &e) {
        const QString errorMessage = tr("Ошибка применения данных: %1").arg(e.what());
        m_validationOutput->setText(errorMessage);
        m_statusLabel->setText(tr("Ошибка применения данных"));
        flashBackground(QColor(255, 230, 230), 60000);
        AQP::warning(this, tr("Ошибка применения"),
                     tr("Не удалось применить JSON к модели:\n%1").arg(e.what()));
    }

    m_isUpdatingToModel = false;
}

QString JsonEditorWidget::formatJsonForDisplay(const QString &jsonText) const
{
    if (jsonText.trimmed().isEmpty()) {
        return "{\n    \"mdum\": []\n}";
    }

    QString formatted = m_validator->beautify(jsonText);
    QJsonParseError error;
    QJsonDocument doc = QJsonDocument::fromJson(formatted.toUtf8(), &error);
    if (error.error != QJsonParseError::NoError) {
        return jsonText;
    }

    if (doc.isObject()) {
        QJsonObject obj = doc.object();
        if (!obj.contains("mdum")) {
            QJsonObject newObj;
            newObj.insert("mdum", QJsonArray());
            doc.setObject(newObj);
            formatted = doc.toJson(QJsonDocument::Indented);
        }
    } else {
        QJsonObject newObj;
        newObj.insert("mdum", QJsonArray());
        doc.setObject(newObj);
        formatted = doc.toJson(QJsonDocument::Indented);
    }

    return formatted;
}

void JsonEditorWidget::flashBackground(const QColor& color, int duration)
{
    const QString style = QString(
                              "QPlainTextEdit {"
                              "    background-color: %1;"
                              "    border: 2px solid %2;"
                              "    border-radius: 3px;"
                              "}"
                              ).arg(color.name())
                              .arg(color.darker(120).name());

    m_textEditor->setStyleSheet(style);

    QTimer::singleShot(duration, this, [this]() {
        m_textEditor->setStyleSheet(m_normalStyle);
    });
}

void JsonEditorWidget::setJson(const QString &jsonText)
{
    if (m_isUpdatingFromModel) return;

    m_isUpdatingToModel = true;

    if (jsonText.trimmed().isEmpty()) {
        m_textEditor->setPlainText("{\n    \"mdum\": []\n}");
        m_lastValidJson = "{\n    \"mdum\": []\n}";
    } else {
        QString formatted = m_validator->beautify(jsonText);
        QJsonParseError error;
        QJsonDocument doc = QJsonDocument::fromJson(formatted.toUtf8(), &error);

        if (error.error == QJsonParseError::NoError && doc.isObject()) {
            QJsonObject obj = doc.object();
            if (!obj.contains("mdum")) {
                QJsonObject newObj;
                newObj.insert("mdum", QJsonArray());
                doc.setObject(newObj);
                formatted = doc.toJson(QJsonDocument::Indented);
            }
        }

        m_textEditor->setPlainText(formatted);
        m_lastValidJson = formatted;
    }

    m_isUpdatingToModel = false;
    validateJson();
}

QString JsonEditorWidget::getJson() const
{
    return m_textEditor->toPlainText();
}

void JsonEditorWidget::setJsonObject(const QJsonObject &jsonObject)
{
    if (m_isUpdatingFromModel) return;

    m_isUpdatingToModel = true;

    if (jsonObject.isEmpty()) {
        m_textEditor->setPlainText("{\n    \"mdum\": []\n}");
        m_lastValidJson = "{\n    \"mdum\": []\n}";
    } else {
        QJsonDocument doc(jsonObject);
        if (doc.isObject()) {
            QJsonObject obj = doc.object();
            if (!obj.contains("mdum")) {
                obj.insert("mdum", QJsonArray());
                doc.setObject(obj);
            }
        }

        const QString jsonText = QString::fromUtf8(doc.toJson(QJsonDocument::Compact));
        const QString formatted = m_validator->beautify(jsonText);
        m_textEditor->setPlainText(formatted);
        m_lastValidJson = formatted;
    }

    m_isUpdatingToModel = false;
    validateJson();
}

QJsonObject JsonEditorWidget::getJsonObject() const
{
    const QJsonDocument doc = QJsonDocument::fromJson(m_textEditor->toPlainText().toUtf8());
    if (!doc.isNull() && doc.isObject()) {
        return doc.object();
    }
    return QJsonObject();
}

bool JsonEditorWidget::isValid() const
{
    QJsonParseError error;
    return m_validator->validate(getJson(), error);
}

QString JsonEditorWidget::validationError() const
{
    QJsonParseError error;
    m_validator->validate(getJson(), error);
    return error.errorString();
}

void JsonEditorWidget::setTableModel(ModbusRegistersTableModel *model)
{
    if (m_tableModel == model)
        return;

    m_tableModel = model;

    if (m_tableModel) {
        updateFromModel();

        auto sync = [this]() {
            if (!m_isUpdatingToModel) {
                updateFromModel();
            }
        };
        connect(m_tableModel, &ModbusRegistersTableModel::dataChanged, this, sync);
        connect(m_tableModel, &ModbusRegistersTableModel::rowsInserted, this, sync);
        connect(m_tableModel, &ModbusRegistersTableModel::rowsRemoved, this, sync);
        connect(m_tableModel, &ModbusRegistersTableModel::modelReset, this, sync);
    }
}

void JsonEditorWidget::applyChanges()
{
    updateToModel();
}

void JsonEditorWidget::formatJson()
{
    const QString jsonText = getJson();
    const QString formatted = m_validator->beautify(jsonText);
    if (formatted != jsonText) {
        m_textEditor->setPlainText(formatted);
        m_statusLabel->setText("JSON отформатирован");
    }
}

void JsonEditorWidget::validateJson()
{
    const QString jsonText = getJson();
    QJsonParseError error;
    const bool valid = m_validator->validate(jsonText, error);
    m_validationOutput->clear();
    if (valid) {
        const QJsonDocument doc = QJsonDocument::fromJson(jsonText.toUtf8());
        const QJsonArray mdum = doc.object()["mdum"].toArray();
        const QString message = QString("✓ JSON валиден\n")
                                + QString("Элементов в массиве mdum: %1\n").arg(mdum.size())
                                + QString("Размер: %1 байт").arg(jsonText.toUtf8().size());
        m_validationOutput->setText(message);
        flashBackground(QColor(230, 255, 230));
        m_btnApply->setEnabled(true);
    } else {
        const QString errorMessage = QString("✗ Ошибка JSON (позиция %1):\n%2")
                                         .arg(error.offset)
                                         .arg(error.errorString());
        m_validationOutput->setText(errorMessage);
        m_validationOutput->moveCursor(QTextCursor::Start);
        flashBackground(QColor(255, 230, 230), 60000);
        m_btnApply->setEnabled(false);
    }
    updateStatusBar();
    emit jsonValidated(valid, error.errorString());
}

void JsonEditorWidget::onTextChanged()
{
    if (m_isUpdatingToModel) return;
    m_validationTimer->start();
    flashBackground(QColor(255, 255, 255));
    m_statusLabel->setText("Редактирование...");
    const QJsonDocument doc = QJsonDocument::fromJson(getJson().toUtf8());
    if (!doc.isNull() && doc.isObject()) {
        emit jsonChanged(doc.object());
    }
}

void JsonEditorWidget::onValidationResult(bool isValid, const QString &error)
{
    Q_UNUSED(isValid);
    Q_UNUSED(error);
    updateStatusBar();
}

void JsonEditorWidget::updateStatusBar()
{
    const QString jsonText = getJson();
    const int lines = jsonText.count('\n') + 1;
    const int chars = jsonText.length();
    QString status = QString("Строк: %1 | Символов: %2 | ").arg(lines).arg(chars);
    status += isValid() ? "✓ Валиден" : "✗ Ошибка";
    m_statusLabel->setText(status);
}
