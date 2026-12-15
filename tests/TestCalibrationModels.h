#ifndef TEST_CALIBRATION_MODELS_H
#define TEST_CALIBRATION_MODELS_H

#include <QObject>
#include <QtTest>

class TestCalibrationModels : public QObject
{
    Q_OBJECT
private slots:
    void testCalibrationPointsModelCrudAndSko();
    void testCalibrationRangesModelCrudAndVirtualValues();
    void testPersistenceHandlersSelectAndSave();
};

#endif // TEST_CALIBRATION_MODELS_H
