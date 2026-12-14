#ifndef CORE_JSON_VALIDATOR_H
#define CORE_JSON_VALIDATOR_H

#include <QObject>
#include <QJsonDocument>
#include <QJsonParseError>

#include "core-mvc-lib-global.h"

class CORE_MVC_LIB_EXPORT JsonValidator : public QObject
{
    Q_OBJECT
public:
    explicit JsonValidator(QObject *parent = nullptr);

    bool validate(const QString &jsonText, QJsonParseError &error);
    QString format(const QString &jsonText, bool compact = false) const;
    QString beautify(const QString &jsonText) const;
    QString minify(const QString &jsonText) const;

    static QString formatJsonDocument(const QJsonDocument &doc, bool compact = false);

    bool validateStructure(const QString &jsonText, QString &error) const;

signals:
    void validationError(QString error);
    void validationSuccess();
};

#endif // CORE_JSON_VALIDATOR_H
