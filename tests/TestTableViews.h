#ifndef TESTTABLEVIEWS_H
#define TESTTABLEVIEWS_H

#include <QtTest/QtTest>

class TestTableViews : public QObject {
    Q_OBJECT
private slots:
    void testBaseTableViewExportAndColumns();
    void testSelectedRowValue();
    void testGetTableDataAndColumnVectors();
    void testAddRowAndHook();
    void testPasteInsertAndHook();
    void testDeleteAndEditableGuard();
    void testJournalExportStreams();
};

#endif // TESTTABLEVIEWS_H
