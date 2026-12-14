#include "ModbusRegister.h"

QStringList ModbusRegister::columnHeaders()
{
    return {
        QStringLiteral("Имя регистра"),
        QStringLiteral("Тип регистра"),
        QStringLiteral("Тип данных"),
        QStringLiteral("Начальный адрес"),
        QStringLiteral("Количество регистров"),
        QStringLiteral("Доступ"),
        QStringLiteral("Масштаб"),
        QStringLiteral("Группа записи"),
        QStringLiteral("Комментарий")
    };
}

QStringList ModbusRegister::columnKeys()
{
    return {
        QStringLiteral("RegisterName"),
        QStringLiteral("RegisterType"),
        QStringLiteral("RegisterDataType"),
        QStringLiteral("Address"),
        QStringLiteral("DataLength"),
        QStringLiteral("Access"),
        QStringLiteral("Scale"),
        QStringLiteral("TransactionGroup"),
        QStringLiteral("Comment")
    };
}

QVector<QMap<QString, QString>> ModbusRegister::tableHeaderSpec()
{
    QVector<QMap<QString, QString>> header;
    const QStringList titles = columnHeaders();
    const QStringList keys   = columnKeys();
    header.reserve(titles.size());
    for (int i = 0; i < titles.size(); ++i) {
        header.push_back({
            { QStringLiteral("title"), titles.at(i) },
            { QStringLiteral("index"), keys.at(i) }
        });
    }
    return header;
}

QStringList ModbusRegister::get_new_modbus_register_settings()
{
    return {
        QStringLiteral("Имя регистра"),     // MC_RegisterName
        QStringLiteral("HoldingRegister"),  // MC_RegisterType
        QStringLiteral("Float"),            // MC_RegisterDataType
        QStringLiteral("0"),                // MC_Address
        QStringLiteral("2"),                // MC_DataLength
        QStringLiteral("ReadWrite"),        // MC_Access
        QString(),                          // MC_Scale
        QString(),                          // MC_TransactionGroup
        QString()                           // MC_Comment
    };
}

int ModbusRegister::defaultDataLengthForType(const QString& dataType)
{
    const QString t = dataType.trimmed().toLower();
    if (t == QLatin1String("float") || t == QLatin1String("real") ||
        t == QLatin1String("uint")  || t == QLatin1String("uint32") || t == QLatin1String("dword") ||
        t == QLatin1String("int")   || t == QLatin1String("int32")  || t == QLatin1String("dint")) {
        return 2;
    }
    if (t == QLatin1String("double") || t == QLatin1String("lreal") ||
        t == QLatin1String("ulong")  || t == QLatin1String("ulonglong") || t == QLatin1String("lword") ||
        t == QLatin1String("long")   || t == QLatin1String("longlong")  || t == QLatin1String("lint")) {
        return 4;
    }
    return 1; // bool, ushort, short, string (минимум 1)
}
