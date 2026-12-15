#ifndef TEST_JSON_VALIDATOR_H
#define TEST_JSON_VALIDATOR_H

#include <QObject>
#include <QtTest>

class TestJsonValidator : public QObject
{
    Q_OBJECT
private slots:
    void testSyntaxValidationAndSignals();
    void testFormattingBeautifyAndMinify();
    void testStructureValidation();
};

#endif // TEST_JSON_VALIDATOR_H
