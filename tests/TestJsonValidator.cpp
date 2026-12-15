#include "TestJsonValidator.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>

#include <core-lib/JsonValidator.h>

void TestJsonValidator::testSyntaxValidationAndSignals()
{
    JsonValidator validator;
    QSignalSpy okSpy(&validator, &JsonValidator::validationSuccess);
    QSignalSpy errSpy(&validator, &JsonValidator::validationError);

    // 1. Корректный JSON
    QJsonParseError err;
    QVERIFY(validator.validate(QStringLiteral(R"({"mdum": []})"), err));
    QCOMPARE(err.error, QJsonParseError::NoError);
    QCOMPARE(okSpy.count(), 1);
    QCOMPARE(errSpy.count(), 0);

    // 2. Синтаксически невалидный JSON (незакрытая скобка)
    QVERIFY(!validator.validate(QStringLiteral(R"({"mdum": [)"), err));
    QVERIFY(err.error != QJsonParseError::NoError);
    QCOMPARE(errSpy.count(), 1);

    // 3. Пустая строка
    QVERIFY(!validator.validate(QString(), err));
    QCOMPARE(errSpy.count(), 2);
}

void TestJsonValidator::testFormattingBeautifyAndMinify()
{
    JsonValidator validator;
    const QString compactInput = QStringLiteral(R"({"a":1,"b":[2,3]})");

    const QString pretty = validator.beautify(compactInput);
    QVERIFY(pretty.contains(QLatin1Char('\n')));
    QVERIFY(pretty.contains(QStringLiteral("    ")));

    const QString minified = validator.minify(pretty);
    QCOMPARE(minified, compactInput);

    // Невалидный JSON при форматировании возвращается без изменений
    const QString broken = QStringLiteral("{broken");
    QCOMPARE(validator.beautify(broken), broken);
    QCOMPARE(validator.minify(broken), broken);

    // Статический метод formatJsonDocument
    QJsonObject obj;
    obj[QStringLiteral("key")] = 42;
    const QJsonDocument doc(obj);
    QCOMPARE(JsonValidator::formatJsonDocument(doc, true), QStringLiteral(R"({"key":42})"));
}

void TestJsonValidator::testStructureValidation()
{
    JsonValidator validator;
    QString err;

    // 1. Валидная структура mdum
    const QString validJson = QStringLiteral(R"({
        "mdum": [
            {
                "RegisterName": "Pressure",
                "RegisterType": "InputRegister",
                "RegisterDataType": "Float",
                "Address": 0,
                "DataLength": 2
            }
        ]
    })");
    QVERIFY2(validator.validateStructure(validJson, err), qPrintable(err));

    // 2. Пустой массив mdum — валидно
    QVERIFY(validator.validateStructure(QStringLiteral(R"({"mdum": []})"), err));

    // 3. Корневой элемент не объект (массив)
    QVERIFY(!validator.validateStructure(QStringLiteral(R"([1, 2, 3])"), err));
    QVERIFY(!err.isEmpty());

    // 4. Поле mdum не массив
    QVERIFY(!validator.validateStructure(QStringLiteral(R"({"mdum": "invalid"})"), err));

    // 5. Элемент массива mdum не объект
    QVERIFY(!validator.validateStructure(QStringLiteral(R"({"mdum": [123]})"), err));

    // 6. Отсутствует обязательное поле DataLength
    const QString missingField = QStringLiteral(R"({
        "mdum": [
            {
                "RegisterName": "Pressure",
                "RegisterType": "InputRegister",
                "RegisterDataType": "Float",
                "Address": 0
            }
        ]
    })");
    QVERIFY(!validator.validateStructure(missingField, err));
    QVERIFY(err.contains(QStringLiteral("DataLength")));

    // 7. Address передан строкой вместо числа
    const QString wrongAddressType = QStringLiteral(R"({
        "mdum": [
            {
                "RegisterName": "Pressure",
                "RegisterType": "InputRegister",
                "RegisterDataType": "Float",
                "Address": "0",
                "DataLength": 2
            }
        ]
    })");
    QVERIFY(!validator.validateStructure(wrongAddressType, err));
    QVERIFY(err.contains(QStringLiteral("Address")));

    // 8. DataLength передан строкой вместо числа
    const QString wrongLengthType = QStringLiteral(R"({
        "mdum": [
            {
                "RegisterName": "Pressure",
                "RegisterType": "InputRegister",
                "RegisterDataType": "Float",
                "Address": 0,
                "DataLength": "2"
            }
        ]
    })");
    QVERIFY(!validator.validateStructure(wrongLengthType, err));
    QVERIFY(err.contains(QStringLiteral("DataLength")));
}
