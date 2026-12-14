#ifndef CORE_MODBUS_REGISTER_H
#define CORE_MODBUS_REGISTER_H

#include <QString>
#include <QStringList>
#include <QVector>
#include <QMap>

#include "core-modbus-lib-global.h"

class CORE_MODBUS_LIB_EXPORT ModbusRegister
{
public:
    ModbusRegister() = default;

    enum ModbusColumn {
        MC_RegisterName = 0,
        MC_RegisterType,
        MC_RegisterDataType,
        MC_Address,
        MC_DataLength,
        MC_Access,
        MC_Scale,
        MC_TransactionGroup,
        MC_Comment,
        MC_ColumnCount
    };

    static QStringList columnHeaders();
    static QStringList columnKeys();
    static QVector<QMap<QString, QString>> tableHeaderSpec();
    static QStringList get_new_modbus_register_settings();

    /// Возвращает стандартную длину в 16-битных регистрах для типа данных (для String -> 1 по умолчанию)
    static int defaultDataLengthForType(const QString& dataType);
};

#endif // CORE_MODBUS_REGISTER_H
