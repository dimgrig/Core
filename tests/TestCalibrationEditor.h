#ifndef TEST_CALIBRATION_EDITOR_H
#define TEST_CALIBRATION_EDITOR_H

#include <QObject>
#include <QtTest>

class TestCalibrationEditor : public QObject
{
    Q_OBJECT
private slots:
    void testCalibrationPointsViewAndDelegate();
    void testCalibrationRangesViewAndDelegate();
    void testCalibrationRangesDialogSelectionAndReset();
    void testCalibrationPointsWidgetCalculate();
};

#endif // TEST_CALIBRATION_EDITOR_H
