#ifndef CORE_JSON_EDITOR_WIDGET_H
#define CORE_JSON_EDITOR_WIDGET_H

#include <QAbstractItemModel>
#include <QWidget>
#include <QSplitter>
#include <QPlainTextEdit>
#include <QTextEdit>
#include <QPushButton>
#include <QLabel>
#include <QTimer>

#include <core-lib/JsonValidator.h>
#include "core-mvc-lib-global.h"

class ModbusRegistersTableModel;

class CORE_MVC_LIB_EXPORT JsonEditorWidget : public QWidget
{
    Q_OBJECT
public:
    explicit JsonEditorWidget(QWidget *parent = nullptr);

    void setJson(const QString &jsonText);
    QString getJson() const;

    void setJsonObject(const QJsonObject &jsonObject);
    QJsonObject getJsonObject() const;

    bool isValid() const;
    QString validationError() const;

    void setTableModel(ModbusRegistersTableModel *model);

signals:
    void jsonChanged(const QJsonObject &json);
    void jsonValidated(bool isValid, const QString &error = QString());
    void applyRequested(const QString &json);

public slots:
    void applyChanges();
    void formatJson();
    void validateJson();

    void updateFromModel();
    void updateToModel();

private slots:
    void onTextChanged();
    void onValidationResult(bool isValid, const QString &error);
    void updateStatusBar();

private:
    void setup_ui();
    void connect_signal_slot();

    QString formatJsonForDisplay(const QString &jsonText) const;
    void flashBackground(const QColor& color, int duration = 1000);

    QSplitter *m_splitter = nullptr;
    QPlainTextEdit *m_textEditor = nullptr;
    QTextEdit *m_validationOutput = nullptr;
    QPushButton *m_btnApply = nullptr;
    QPushButton *m_btnFormat = nullptr;
    QPushButton *m_btnValidate = nullptr;
    QLabel *m_statusLabel = nullptr;

    ModbusRegistersTableModel *m_tableModel = nullptr;
    JsonValidator *m_validator = nullptr;
    QTimer *m_validationTimer = nullptr;

    QString m_lastValidJson;
    QString m_normalStyle;

    bool m_isUpdatingFromModel = false;
    bool m_isUpdatingToModel = false;
    bool m_hasUnsavedChanges = false;
};

#endif // CORE_JSON_EDITOR_WIDGET_H
