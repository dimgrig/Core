#ifndef TEST_CORE_WIDGETS_H
#define TEST_CORE_WIDGETS_H

#include <QObject>
#include <QtTest>

class TestCoreWidgets : public QObject
{
    Q_OBJECT
private slots:
    void testDetailListWidget();
    void testDynamicListWidgetAndPanel();
    void testMultiSelectWidget();
    void testUniversalFormWidget();
};

#endif // TEST_CORE_WIDGETS_H
