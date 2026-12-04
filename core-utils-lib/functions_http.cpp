#include "functions_http.h"

#include <QJsonObject>
#include <QJsonDocument>

#include "Logger.h"

double get_double_value_from_json(QString key, QByteArray json) {
    double res = -1;

    // get the root object
    QJsonDocument itemDoc = QJsonDocument::fromJson(json);
    QJsonObject requestObject = itemDoc.object();

    if (requestObject.contains(key)) {
        res = requestObject.value(key).toDouble();
    }

    return res;
}

int get_int_value_from_json(QString key, QByteArray json) {
    int res = -1;

    // get the root object
    QJsonDocument itemDoc = QJsonDocument::fromJson(json);
    QJsonObject requestObject = itemDoc.object();

    if (requestObject.contains(key)) {
        res = requestObject.value(key).toInt();
    }

    return res;
}

QString get_string_value_from_json(QString key, QByteArray json) {
    QString res = "";

    // get the root object
    QJsonDocument itemDoc = QJsonDocument::fromJson(json);
    QJsonObject requestObject = itemDoc.object();

    if (requestObject.contains(key)) {
        res = requestObject.value(key).toString();
    }

    return res;
}
