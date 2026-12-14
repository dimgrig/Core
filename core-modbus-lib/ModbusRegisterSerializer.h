#ifndef MODBUSREGISTERSERIALIZER_H
#define MODBUSREGISTERSERIALIZER_H

#include <QString>
#include <QMap>
#include <QJsonObject>
#include <QJsonArray>

#include "ModbusBase.h"

#if defined(CORE_ENABLE_SERIAL) || !defined(__EMSCRIPTEN__)
    #include <QModbusDataUnit>
#else
    #include "WasmModbusStubs.h"
#endif

#include "core-modbus-lib-global.h"

CORE_MODBUS_LIB_EXPORT void ModbusRegisterSerializerTest();

struct CORE_MODBUS_LIB_EXPORT ModbusRegisterMap {
    std::map<int, std::map<QString, QModbusDataUnit>>            mdum;
    std::map<int, std::map<QString, QString>>                    types;
    std::map<int, std::map<QString, ModbusRegisterAccess>>       access;
    std::map<int, std::map<QString, ModbusScale>>                scales;
    std::map<int, std::map<QString, QStringList>>                groups;
    std::map<int, std::map<QString, QString>>                    comments;
    std::map<int, std::map<QString, QString>>                    stringTypes;
};


class CORE_MODBUS_LIB_EXPORT ModbusRegisterSerializer {
public:
    // Сериализует карту регистров и типов данных в JSON строку
    static QString serialize(int serverAddress, const ModbusRegisterMap& map);

    // Десериализует JSON строку в пару (mdum, regDataTypes)
    static ModbusRegisterMap deserialize(int serverAddress, const QString& json);

    // Вспомогательные методы для работы с QJsonObject
    static QJsonObject toJsonObject(int serverAddress, const ModbusRegisterMap& map);
    static ModbusRegisterMap fromJsonObject(int serverAddress, const QJsonObject& obj);
};

#endif // MODBUSREGISTERSERIALIZER_H
