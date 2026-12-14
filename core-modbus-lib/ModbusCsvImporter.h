#ifndef MODBUSCSVIMPORTER_H
#define MODBUSCSVIMPORTER_H

#include <QString>
#include <QVector>

#include "core-modbus-lib-global.h"

struct ModbusRegisterMap;

// Одна строка CSV-файла с описанием регистра.
// Формат заголовка (порядок любой, все колонки обязательны):
//   Name;Region;Address;DataTypeDevice;DataTypeScada;Access;
//   TypeString;LengthString;Scale;Comment
struct CORE_MODBUS_LIB_EXPORT ModbusCsvEntry {
    QString name;
    QString region;          // COILS, DISCRETE_INPUTS, INPUT_REGISTERS, HOLDING_REGISTERS
    int     address = 0;
    QString dataTypeDevice;  // BOOL, WORD, INT, DWORD, DINT, REAL, LREAL, LWORD, LINT, STRING
    QString dataTypeScada;
    QString access;          // ReadOnly / ReadWrite
    QString typeString;      // ASCII, UTF-8, ...
    int     lengthString = 0;
    QString scale;           // "0.1" или "0;100;0;1" (MasterSCADA 4D)
    QString comment;
};

CORE_MODBUS_LIB_EXPORT void ModbusCsvImporterTest();

class CORE_MODBUS_LIB_EXPORT ModbusCsvImporter {
public:
    // Разбирает CSV-файл с диска
    static QVector<ModbusCsvEntry> parse(const QString& path,
                                         bool* ok = nullptr,
                                         QString* error = nullptr);

    // Разбирает CSV из строки в памяти (удобно для WASM getOpenFileContent и тестов)
    static QVector<ModbusCsvEntry> parseText(const QString& csvContent,
                                             bool* ok = nullptr,
                                             QString* error = nullptr);

    // Преобразует строки CSV в ModbusRegisterMap (mdum/types/access/scales/comments/stringTypes)
    static ModbusRegisterMap toRegisterMap(int serverAddress,
                                           const QVector<ModbusCsvEntry>& entries,
                                           QStringList* warnings = nullptr);

    // Удобная обёртка: parse + toRegisterMap
    static ModbusRegisterMap loadFile(int serverAddress,
                                      const QString& path,
                                      bool* ok = nullptr,
                                      QString* error = nullptr,
                                      QStringList* warnings = nullptr);

    // Загрузка из текста в памяти (для WASM)
    static ModbusRegisterMap loadFromText(int serverAddress,
                                          const QString& csvContent,
                                          bool* ok = nullptr,
                                          QString* error = nullptr,
                                          QStringList* warnings = nullptr);

    // Экспорт ModbusRegisterMap в строку CSV (промышленный формат с заголовком Name;Region;...;Comment)
    static QString exportToCsv(int serverAddress, const ModbusRegisterMap& map);

    // Сохранение ModbusRegisterMap в CSV-файл на диск
    static bool saveFile(int serverAddress,
                         const QString& path,
                         const ModbusRegisterMap& map,
                         QString* error = nullptr);
};

#endif // MODBUSCSVIMPORTER_H
