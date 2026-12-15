#ifndef TEST_PROXY_MODELS_H
#define TEST_PROXY_MODELS_H

#include <QObject>
#include <QtTest>

class TestProxyModels : public QObject
{
    Q_OBJECT
private slots:
    void testNumericIdProxyModel();
    void testStringIdProxyModel();
    void testTextFilterProxyModel();
};

#endif // TEST_PROXY_MODELS_H
