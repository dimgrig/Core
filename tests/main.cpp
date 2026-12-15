#include <QtTest>

#include "Approximation.h"
#include "Auth.h"
#include "enum_macro.h"
#include "functions.h"
#include "functions_degrees.h"
#include "Logger.h"
#include "macroses.h"
#include "MathParser.h"
#include "Profiler.h"
#include "templates.h"
#include "TestRunner.h"
#include "User.h"

#include "modbus_functions.h"
#include "ModbusDataConverter.h"
#include "ModbusRegisterSerializer.h"
#include "ModbusCsvImporter.h"

#include "TestAuth.h"
#include "TestCalibrationEditor.h"
#include "TestCalibrationModels.h"
#include "TestCoreWidgets.h"
#include "TestJournal.h"
#include "TestJsonValidator.h"
#include "TestModbusIntegration.h"
#include "TestModbusRegistersEditor.h"
#include "TestProxyModels.h"
#include "TestSmtpClient.h"
#include "TestTableViews.h"

int main(int argc, char *argv[])
{
    {
        QCoreApplication::setApplicationName("core-tests"); // важно для AppConfigLocation
        QCoreApplication::setOrganizationName("ACS");

#ifdef Q_OS_WIN
        ;
#else
        CoreConfig::setUserDataDir(QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation));
#endif
    }

    int status = 0;
    QApplication app(argc, argv);
    Logger::log_init();

    Profiler::_enable = true;
    TestRunner::_enable = true;

    qCDebug(logDebug) << "=============================================";
    qCDebug(logDebug) << "=================Core tests==================";
    qCDebug(logDebug) << "=============================================";

    TestRunner tr;
    RUN_TEST(tr, TemplatesTest);
    RUN_TEST(tr, FunctionsTest);
    RUN_TEST(tr, FunctionsDegreesTest);
    RUN_TEST(tr, EnumMacroTest);
    RUN_TEST(tr, MacrosesTest);
    RUN_TEST(tr, ApproximationTest);
    RUN_TEST(tr, MathParserTest);

    RUN_TEST(tr, UserTest);

    RUN_TEST(tr, ModbusFunctionsTest);
    RUN_TEST(tr, ModbusDataConverterTest);
    RUN_TEST(tr, ModbusCsvImporterTest);
    RUN_TEST(tr, ModbusRegisterSerializerTest);

    JournalBaseTest jbt;
    status |= QTest::qExec(&jbt, argc, argv);

    JournalAccessTest jat;
    status |= QTest::qExec(&jat, argc, argv);

    TestAuth ta;
    status |= QTest::qExec(&ta, argc, argv);

#if !defined(CORE_IS_WASM) && !defined(__EMSCRIPTEN__)
    {
        TestModbusIntegration tmi;
        status |= QTest::qExec(&tmi, argc, argv);
    }
#endif

    TestSmtpClient tsc;
    status |= QTest::qExec(&tsc, argc, argv);

    TestTableViews ttv;
    status |= QTest::qExec(&ttv, argc, argv);

    TestProxyModels tpm;
    status |= QTest::qExec(&tpm, argc, argv);

    TestCalibrationModels tcm;
    status |= QTest::qExec(&tcm, argc, argv);

    TestCoreWidgets tcw;
    status |= QTest::qExec(&tcw, argc, argv);

    TestJsonValidator tjv;
    status |= QTest::qExec(&tjv, argc, argv);

    TestModbusRegistersEditor tmre;
    status |= QTest::qExec(&tmre, argc, argv);

    TestCalibrationEditor tce;
    status |= QTest::qExec(&tce, argc, argv);

    qCDebug(logDebug) << "=============================================";
    qCDebug(logDebug) << "=================Core tests done=============";
    qCDebug(logDebug) << "=============================================";

    return status;
}
