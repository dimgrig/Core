#include "JsonValidator.h"
#include <QJsonObject>
#include <QJsonArray>

JsonValidator::JsonValidator(QObject *parent) : QObject(parent) {}

bool JsonValidator::validate(const QString &jsonText, QJsonParseError &error)
{
    QJsonDocument doc = QJsonDocument::fromJson(jsonText.toUtf8(), &error);
    bool isValid = error.error == QJsonParseError::NoError && !doc.isNull();

    if (!isValid) {
        emit validationError(error.errorString());
    } else {
        emit validationSuccess();
    }

    return isValid;
}

QString JsonValidator::format(const QString &jsonText, bool compact) const
{
    QJsonParseError error;
    QJsonDocument doc = QJsonDocument::fromJson(jsonText.toUtf8(), &error);

    if (error.error != QJsonParseError::NoError || doc.isNull()) {
        return jsonText;
    }

    return formatJsonDocument(doc, compact);
}

QString JsonValidator::beautify(const QString &jsonText) const
{
    return format(jsonText, false);
}

QString JsonValidator::minify(const QString &jsonText) const
{
    return format(jsonText, true);
}

QString JsonValidator::formatJsonDocument(const QJsonDocument &doc, bool compact)
{
    if (compact) {
        return doc.toJson(QJsonDocument::Compact);
    } else {
        return doc.toJson(QJsonDocument::Indented);
    }
}

bool JsonValidator::validateStructure(const QString &jsonText, QString &error) const
{
    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(jsonText.toUtf8(), &parseError);

    if (parseError.error != QJsonParseError::NoError) {
        error = parseError.errorString();
        return false;
    }

    if (!doc.isObject()) {
        error = "JSON должен быть объектом (начинаться с {})";
        return false;
    }

    QJsonObject obj = doc.object();

    if (obj.contains("mdum")) {
        QJsonValue mdumValue = obj["mdum"];
        if (!mdumValue.isArray()) {
            error = "Поле 'mdum' должно быть массивом";
            return false;
        }

        QJsonArray mdumArray = mdumValue.toArray();

        for (int i = 0; i < mdumArray.size(); ++i) {
            QJsonValue item = mdumArray.at(i);
            if (!item.isObject()) {
                error = QString("Элемент %1 в массиве 'mdum' должен быть объектом").arg(i);
                return false;
            }

            QJsonObject itemObj = item.toObject();

            static const QStringList requiredFields = {
                "RegisterName", "RegisterType", "RegisterDataType", "Address", "DataLength"
            };

            for (const QString &field : requiredFields) {
                if (!itemObj.contains(field)) {
                    error = QString("Элемент %1: отсутствует обязательное поле '%2'").arg(i).arg(field);
                    return false;
                }
            }

            QJsonValue addressValue = itemObj["Address"];
            QJsonValue dataLengthValue = itemObj["DataLength"];

            if (!addressValue.isDouble()) {
                error = QString("Элемент %1: поле 'Address' должно быть числом").arg(i);
                return false;
            }

            if (!dataLengthValue.isDouble()) {
                error = QString("Элемент %1: поле 'DataLength' должно быть числом").arg(i);
                return false;
            }
        }
    }

    return true;
}
