#include "ModbusCsvImporter.h"

#include <QFile>
#include <QFileInfo>
#include <QTextStream>
#include <QStringList>
#include <QTemporaryFile>
#include <cmath>

#include "ModbusBase.h"
#include "ModbusDataConverter.h"
#include "ModbusRegisterSerializer.h"

// ────────────────────────────────────────────────────────────────
//  Низкоуровневый парсер одной CSV-строки.
//  Разделитель — ';'. Поле в кавычках ("..."). Кавычка внутри поля — "".
// ────────────────────────────────────────────────────────────────
static QStringList parseCsvLine(const QString& line) {
    QStringList fields;
    QString current;
    bool inQuotes = false;

    for (int i = 0; i < line.size(); ++i) {
        const QChar c = line[i];
        if (inQuotes) {
            if (c == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    current.append('"');
                    ++i;
                } else {
                    inQuotes = false;
                }
            } else {
                current.append(c);
            }
        } else {
            if (c == '"') {
                inQuotes = true;
            } else if (c == ';') {
                fields.append(current);
                current.clear();
            } else {
                current.append(c);
            }
        }
    }
    fields.append(current);
    return fields;
}

// ────────────────────────────────────────────────────────────────
//  Маппинги Region / DataTypeDevice
// ────────────────────────────────────────────────────────────────
struct RegionInfo {
    QModbusDataUnit::RegisterType type;
    bool valid = false;
};

static RegionInfo parseRegion(const QString& r) {
    const QString u = r.trimmed().toUpper();
    if (u == "COILS" || u == "COIL")                           return { QModbusDataUnit::Coils, true };
    if (u == "DISCRETE_INPUTS" || u == "DISCRETEINPUT")        return { QModbusDataUnit::DiscreteInputs, true };
    if (u == "INPUT_REGISTERS" || u == "INPUTREGISTER")        return { QModbusDataUnit::InputRegisters, true };
    if (u == "HOLDING_REGISTERS" || u == "HOLDINGREGISTER")    return { QModbusDataUnit::HoldingRegisters, true };
    return { QModbusDataUnit::Invalid, false };
}

static QString regionToCsv(QModbusDataUnit::RegisterType type) {
    switch (type) {
    case QModbusDataUnit::Coils:            return QStringLiteral("COILS");
    case QModbusDataUnit::DiscreteInputs:   return QStringLiteral("DISCRETE_INPUTS");
    case QModbusDataUnit::InputRegisters:   return QStringLiteral("INPUT_REGISTERS");
    case QModbusDataUnit::HoldingRegisters: return QStringLiteral("HOLDING_REGISTERS");
    default:                                return QStringLiteral("HOLDING_REGISTERS");
    }
}

// Возвращает пару (внутреннее имя типа для ModbusDataConverter, valueCount).
// valueCount = -1 для STRING — считается отдельно из LengthString.
static std::pair<QString, int> parseDataTypeDevice(const QString& t) {
    const QString s = t.trimmed();

    // ── Промышленные имена IEC 61131-3 (UPPERCASE) ──
    if (s == "BOOL")   return { QStringLiteral("bool"),   1 };
    if (s == "WORD")   return { QStringLiteral("ushort"), 1 };
    if (s == "INT")    return { QStringLiteral("short"),  1 };
    if (s == "DWORD")  return { QStringLiteral("uint"),   2 };
    if (s == "DINT")   return { QStringLiteral("int"),    2 };
    if (s == "LWORD")  return { QStringLiteral("ulong"),  4 };
    if (s == "LINT")   return { QStringLiteral("long"),   4 };
    if (s == "REAL")   return { QStringLiteral("float"),  2 };
    if (s == "LREAL")  return { QStringLiteral("double"), 4 };
    if (s == "STRING") return { QStringLiteral("string"), -1 };

    // ── Внутренние имена ModbusRegisterDataType_to_text ──
    if (s == "Bool")       return { QStringLiteral("bool"),   1 };
    if (s == "UShort")     return { QStringLiteral("ushort"), 1 };
    if (s == "Short")      return { QStringLiteral("short"),  1 };
    if (s == "UInt32")     return { QStringLiteral("uint"),   2 };
    if (s == "Int32")      return { QStringLiteral("int"),    2 };
    if (s == "ULongLong")  return { QStringLiteral("ulong"),  4 };
    if (s == "LongLong")   return { QStringLiteral("long"),   4 };
    if (s == "Float")      return { QStringLiteral("float"),  2 };
    if (s == "Double")     return { QStringLiteral("double"), 4 };
    if (s == "String")     return { QStringLiteral("string"), -1 };
    return { QString(), 0 };
}

static QString internalTypeToCsv(const QString& internalType) {
    const QString t = internalType.trimmed().toLower();
    if (t == QLatin1String("bool"))                                         return QStringLiteral("BOOL");
    if (t == QLatin1String("ushort") || t == QLatin1String("uint16"))       return QStringLiteral("WORD");
    if (t == QLatin1String("short")  || t == QLatin1String("int16"))        return QStringLiteral("INT");
    if (t == QLatin1String("uint")   || t == QLatin1String("uint32"))       return QStringLiteral("DWORD");
    if (t == QLatin1String("int")    || t == QLatin1String("int32"))        return QStringLiteral("DINT");
    if (t == QLatin1String("ulong")  || t == QLatin1String("ulonglong"))    return QStringLiteral("LWORD");
    if (t == QLatin1String("long")   || t == QLatin1String("longlong"))     return QStringLiteral("LINT");
    if (t == QLatin1String("float")  || t == QLatin1String("real"))         return QStringLiteral("REAL");
    if (t == QLatin1String("double") || t == QLatin1String("lreal"))        return QStringLiteral("LREAL");
    if (t == QLatin1String("string"))                                       return QStringLiteral("STRING");
    return internalType.toUpper();
}

static QString escapeCsvField(QString val) {
    val.replace(QLatin1Char('"'), QStringLiteral("\"\""));
    return QLatin1Char('"') + val + QLatin1Char('"');
}

// ────────────────────────────────────────────────────────────────
//  parse / parseText
// ────────────────────────────────────────────────────────────────
QVector<ModbusCsvEntry> ModbusCsvImporter::parse(const QString& path,
                                                 bool* ok,
                                                 QString* error) {
    if (ok) *ok = false;
    if (error) error->clear();

    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        if (error) *error = QStringLiteral("Не удалось открыть файл: %1").arg(path);
        return {};
    }

    QTextStream ts(&f);
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    ts.setCodec("UTF-8");
#endif
    return parseText(ts.readAll(), ok, error);
}

QVector<ModbusCsvEntry> ModbusCsvImporter::parseText(const QString& csvContent,
                                                     bool* ok,
                                                     QString* error) {
    if (ok) *ok = false;
    if (error) error->clear();

    QString copy = csvContent;
    QTextStream ts(&copy, QIODevice::ReadOnly);

    // Первая непустая строка — заголовок.
    QString headerLine;
    while (!ts.atEnd()) {
        headerLine = ts.readLine();
        if (!headerLine.trimmed().isEmpty()) break;
    }
    if (headerLine.trimmed().isEmpty()) {
        if (error) *error = QStringLiteral("CSV пуст");
        return {};
    }

    QStringList headerFields = parseCsvLine(headerLine);
    for (QString& h : headerFields) h = h.trimmed();
    headerFields[0].remove(QChar(0xFEFF)); // BOM

    auto colIndex = [&](const QString& name) -> int {
        for (int i = 0; i < headerFields.size(); ++i) {
            if (headerFields[i].compare(name, Qt::CaseInsensitive) == 0) return i;
        }
        return -1;
    };

    struct ColMap {
        int name, region, address, dataTypeDevice, dataTypeScada,
            access, typeString, lengthString, scale, comment;
    } col;

    col.name           = colIndex("Name");
    col.region         = colIndex("Region");
    col.address        = colIndex("Address");
    col.dataTypeDevice = colIndex("DataTypeDevice");
    col.dataTypeScada  = colIndex("DataTypeScada");
    col.access         = colIndex("Access");
    col.typeString     = colIndex("TypeString");
    col.lengthString   = colIndex("LengthString");
    col.scale          = colIndex("Scale");
    col.comment        = colIndex("Comment");

    QStringList missingCols;
    if (col.name < 0)           missingCols << "Name";
    if (col.region < 0)         missingCols << "Region";
    if (col.address < 0)        missingCols << "Address";
    if (col.dataTypeDevice < 0) missingCols << "DataTypeDevice";
    if (col.access < 0)         missingCols << "Access";
    if (col.lengthString < 0)   missingCols << "LengthString";
    if (col.scale < 0)          missingCols << "Scale";

    if (!missingCols.isEmpty()) {
        if (error) *error = QStringLiteral("Отсутствуют колонки: %1").arg(missingCols.join(", "));
        return {};
    }

    QVector<ModbusCsvEntry> result;

    while (!ts.atEnd()) {
        const QString line = ts.readLine();
        if (line.trimmed().isEmpty()) continue;

        const QStringList fields = parseCsvLine(line);
        auto field = [&](int idx) -> QString {
            return (idx >= 0 && idx < fields.size()) ? fields[idx] : QString();
        };

        ModbusCsvEntry e;
        e.name           = field(col.name).trimmed();
        e.region         = field(col.region).trimmed();
        e.address        = field(col.address).trimmed().toInt();
        e.dataTypeDevice = field(col.dataTypeDevice).trimmed();
        e.dataTypeScada  = field(col.dataTypeScada).trimmed();
        e.access         = field(col.access).trimmed();
        e.typeString     = field(col.typeString).trimmed();
        e.lengthString   = field(col.lengthString).trimmed().toInt();
        e.scale          = field(col.scale).trimmed();
        e.comment        = field(col.comment);

        if (e.name.isEmpty()) continue;
        result.append(e);
    }

    if (ok) *ok = true;
    return result;
}

// ────────────────────────────────────────────────────────────────
//  toRegisterMap
// ────────────────────────────────────────────────────────────────
ModbusRegisterMap ModbusCsvImporter::toRegisterMap(int serverAddress,
                                                   const QVector<ModbusCsvEntry>& entries,
                                                   QStringList* warnings) {
    ModbusRegisterMap map;
    for (const ModbusCsvEntry& e : entries) {
        const RegionInfo rinfo = parseRegion(e.region);
        if (!rinfo.valid) {
            if (warnings) warnings->append(
                    QStringLiteral("%1: неизвестный Region '%2'").arg(e.name, e.region));
            continue;
        }
        const auto [typeStr, valueCountFixed] = parseDataTypeDevice(e.dataTypeDevice);
        if (typeStr.isEmpty()) {
            if (warnings) warnings->append(
                    QStringLiteral("%1: неизвестный DataTypeDevice '%2'").arg(e.name, e.dataTypeDevice));
            continue;
        }
        if (e.address < 0) {
            if (warnings) warnings->append(
                    QStringLiteral("%1: отрицательный Address %2").arg(e.name).arg(e.address));
            continue;
        }
        int valueCount = valueCountFixed;
        if (typeStr == "string") {
            if (e.lengthString <= 0) {
                if (warnings) warnings->append(
                        QStringLiteral("%1: STRING без LengthString").arg(e.name));
                continue;
            }
            valueCount = (e.lengthString + 1) / 2;
        }
        if (rinfo.type == QModbusDataUnit::Coils ||
            rinfo.type == QModbusDataUnit::DiscreteInputs) {
            if (typeStr != "bool") {
                if (warnings) warnings->append(
                        QStringLiteral("%1: для %2 допустим только BOOL, получено %3")
                            .arg(e.name, e.region, e.dataTypeDevice));
                continue;
            }
            valueCount = 1;
        }
        QModbusDataUnit unit(rinfo.type, e.address, static_cast<quint16>(valueCount));
        map.mdum[serverAddress][e.name]   = unit;
        map.types[serverAddress][e.name]  = typeStr;
        map.access[serverAddress][e.name] = ModbusRegisterAccess_from_text(e.access.toStdString().c_str());
        if (!e.scale.isEmpty()) {
            ModbusScale sc = ModbusScale::parse(e.scale);
            if (!sc.isNone())
                map.scales[serverAddress][e.name] = sc;
        }
        if (!e.comment.isEmpty()) {
            map.comments[serverAddress][e.name] = e.comment;
        }
        if (!e.typeString.isEmpty()) {
            map.stringTypes[serverAddress][e.name] = e.typeString;
        }
    }
    return map;
}
// ────────────────────────────────────────────────────────────────
//  loadFile / loadFromText
// ────────────────────────────────────────────────────────────────
ModbusRegisterMap ModbusCsvImporter::loadFile(int serverAddress,
                                              const QString& path,
                                              bool* ok,
                                              QString* error,
                                              QStringList* warnings) {
    bool parseOk = false;
    QVector<ModbusCsvEntry> entries = parse(path, &parseOk, error);
    if (!parseOk) {
        if (ok) *ok = false;
        return {};
    }
    ModbusRegisterMap map = toRegisterMap(serverAddress, entries, warnings);
    if (ok) *ok = !map.mdum.empty();
    if (ok && !*ok && error && error->isEmpty())
        *error = QStringLiteral("CSV не содержит валидных регистров");
    return map;
}
ModbusRegisterMap ModbusCsvImporter::loadFromText(int serverAddress,
                                                  const QString& csvContent,
                                                  bool* ok,
                                                  QString* error,
                                                  QStringList* warnings) {
    bool parseOk = false;
    QVector<ModbusCsvEntry> entries = parseText(csvContent, &parseOk, error);
    if (!parseOk) {
        if (ok) *ok = false;
        return {};
    }
    ModbusRegisterMap map = toRegisterMap(serverAddress, entries, warnings);
    if (ok) *ok = !map.mdum.empty();
    if (ok && !*ok && error && error->isEmpty())
        *error = QStringLiteral("CSV не содержит валидных регистров");
    return map;
}
// ────────────────────────────────────────────────────────────────
//  exportToCsv / saveFile
// ────────────────────────────────────────────────────────────────
QString ModbusCsvImporter::exportToCsv(int serverAddress, const ModbusRegisterMap& map) {
    QStringList lines;
    lines << QStringLiteral("\"Name\";\"Region\";\"Address\";\"DataTypeDevice\";\"DataTypeScada\";"
                            "\"Access\";\"TypeString\";\"LengthString\";\"Scale\";\"Comment\"");
    const auto devIt = map.mdum.find(serverAddress);
    if (devIt == map.mdum.end()) {
        return lines.join(QLatin1Char('\n')) + QLatin1Char('\n');
    }

    std::vector<std::pair<QString, QModbusDataUnit>> sortedRegs(devIt->second.begin(), devIt->second.end());
    std::sort(sortedRegs.begin(), sortedRegs.end(), [](const auto& a, const auto& b) {
        if (a.second.startAddress() != b.second.startAddress())
            return a.second.startAddress() < b.second.startAddress();
        if (a.second.registerType() != b.second.registerType())
            return a.second.registerType() < b.second.registerType();
        return a.first < b.first;
    });

    for (const auto& [name, unit] : sortedRegs) {
        const QString region = regionToCsv(unit.registerType());
        QString rawType = QStringLiteral("WORD");
        if (map.types.count(serverAddress) && map.types.at(serverAddress).count(name)) {
            rawType = map.types.at(serverAddress).at(name);
        }
        const QString dtCsv = internalTypeToCsv(rawType);
        QString accessStr = QStringLiteral("ReadWrite");
        if (map.access.count(serverAddress) && map.access.at(serverAddress).count(name)) {
            accessStr = ModbusRegisterAccess_to_text(map.access.at(serverAddress).at(name));
        }
        QString typeString;
        QString lengthString;
        if (dtCsv == QLatin1String("STRING")) {
            typeString = (map.stringTypes.count(serverAddress) && map.stringTypes.at(serverAddress).count(name))
            ? map.stringTypes.at(serverAddress).at(name)
            : QStringLiteral("ASCII");
            lengthString = QString::number(unit.valueCount() * 2);
        }
        QString scaleStr;
        if (map.scales.count(serverAddress) && map.scales.at(serverAddress).count(name)) {
            const ModbusScale& sc = map.scales.at(serverAddress).at(name);
            if (sc.isFactor())
                scaleStr = QString::number(sc.factor, 'g', 12);
            else if (sc.isRange())
                scaleStr = sc.toString();
        }
        QString commentStr;
        if (map.comments.count(serverAddress) && map.comments.at(serverAddress).count(name)) {
            commentStr = map.comments.at(serverAddress).at(name);
        }
        const QStringList row = {
            escapeCsvField(name),
            escapeCsvField(region),
            escapeCsvField(QString::number(unit.startAddress())),
            escapeCsvField(dtCsv),
            escapeCsvField(dtCsv),
            escapeCsvField(accessStr),
            escapeCsvField(typeString),
            escapeCsvField(lengthString),
            escapeCsvField(scaleStr),
            escapeCsvField(commentStr)
        };
        lines << row.join(QLatin1Char(';'));
    }
    return lines.join(QLatin1Char('\n')) + QLatin1Char('\n');
}
bool ModbusCsvImporter::saveFile(int serverAddress,
                                 const QString& path,
                                 const ModbusRegisterMap& map,
                                 QString* error) {
    if (error) error->clear();
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        if (error) *error = QStringLiteral("Не удалось открыть файл для записи: %1").arg(path);
        return false;
    }
    const QString csv = exportToCsv(serverAddress, map);
    QByteArray bytes("\xEF\xBB\xBF", 3); // UTF-8 BOM для корректного открытия в Excel
    bytes.append(csv.toUtf8());
    if (f.write(bytes) != bytes.size()) {
        if (error) *error = QStringLiteral("Ошибка записи в файл: %1").arg(path);
        return false;
    }
    return true;
}
// ────────────────────────────────────────────────────────────────
//  Тест
// ────────────────────────────────────────────────────────────────
static const QByteArray kMinimalCsv =
    "\"Name\";\"Region\";\"Address\";\"DataTypeDevice\";\"DataTypeScada\";"
    "\"Access\";\"TypeString\";\"LengthString\";\"Scale\";\"Comment\"\n"
    "\"Coil1\";\"COILS\";\"0\";\"BOOL\";\"BOOL\";\"ReadWrite\";\"\";\"\";\"\";\"Coil1\"\n"
    "\"input1\";\"DISCRETE_INPUTS\";\"0\";\"BOOL\";\"BOOL\";\"ReadOnly\";\"\";\"\";\"\";\"input1\"\n"
    "\"ir1\";\"INPUT_REGISTERS\";\"0\";\"WORD\";\"WORD\";\"ReadOnly\";\"\";\"\";\"\";\"ir1\"\n"
    "\"ir5\";\"INPUT_REGISTERS\";\"6\";\"REAL\";\"REAL\";\"ReadOnly\";\"\";\"\";\"\";\"ir5\"\n"
    "\"hr7\";\"HOLDING_REGISTERS\";\"10\";\"LREAL\";\"LREAL\";\"ReadWrite\";\"\";\"\";\"\";\"hr7\"\n"
    "\"InputString\";\"INPUT_REGISTERS\";\"26\";\"STRING\";\"STRING\";\"ReadOnly\";\"ASCII\";\"20\";\"\";\"InputString\"\n"
    "\"hr_scaled\";\"HOLDING_REGISTERS\";\"30\";\"INT\";\"INT\";\"ReadWrite\";\"\";\"\";\"0.1\";\"scaled\"\n";

void ModbusCsvImporterTest() {
    // 1. Минимальный корректный CSV
    {
        QTemporaryFile f;
        f.open();
        f.write(kMinimalCsv);
        f.close();
        bool ok = false;
        QString error;
        auto entries = ModbusCsvImporter::parse(f.fileName(), &ok, &error);
        ASSERT(ok);
        ASSERT(error.isEmpty());
        ASSERT_EQUAL(entries.size(), 7);
        ASSERT_EQUAL(entries[0].name, QString("Coil1"));
        ASSERT_EQUAL(entries[0].region, QString("COILS"));
        ASSERT_EQUAL(entries[0].address, 0);
        ASSERT_EQUAL(entries[0].dataTypeDevice, QString("BOOL"));
        ASSERT_EQUAL(entries[0].access, QString("ReadWrite"));
        ASSERT_EQUAL(entries[5].name, QString("InputString"));
        ASSERT_EQUAL(entries[5].typeString, QString("ASCII"));
        ASSERT_EQUAL(entries[5].lengthString, 20);
        ASSERT_EQUAL(entries[6].scale, QString("0.1"));
    }
    // 2. toRegisterMap + round-trip exportToCsv -> loadFromText
    {
        QTemporaryFile f;
        f.open();
        f.write(kMinimalCsv);
        f.close();
        bool ok = false;
        QStringList warnings;
        auto map = ModbusCsvImporter::loadFile(1, f.fileName(), &ok, nullptr, &warnings);
        ASSERT(ok);
        ASSERT(warnings.isEmpty());
        ASSERT_EQUAL(static_cast<int>(map.mdum[1].size()), 7);
        ASSERT_EQUAL(map.comments[1]["hr_scaled"], QString("scaled"));
        ASSERT_EQUAL(map.stringTypes[1]["InputString"], QString("ASCII"));
        // Экспортируем обратно в CSV и импортируем повторно
        const QString exportedCsv = ModbusCsvImporter::exportToCsv(1, map);
        bool reOk = false;
        QStringList reWarnings;
        auto mapRoundTrip = ModbusCsvImporter::loadFromText(1, exportedCsv, &reOk, nullptr, &reWarnings);
        ASSERT(reOk);
        ASSERT(reWarnings.isEmpty());
        ASSERT_EQUAL(static_cast<quint16>(mapRoundTrip.mdum[1].size()), 7);
        ASSERT_EQUAL(mapRoundTrip.types[1]["ir5"], QString("float"));
        ASSERT_EQUAL(mapRoundTrip.comments[1]["hr_scaled"], QString("scaled"));
        ASSERT_EQUAL(mapRoundTrip.stringTypes[1]["InputString"], QString("ASCII"));
        // Round-trip через ModbusDataConverter
        auto regs = ModbusDataConverter::variantToRegisters(QVariant(3.14f), "ir5", map.types[1]["ir5"], BigEndian);
        ASSERT_EQUAL(regs.size(), 2);
        auto back = ModbusDataConverter::registersToVariant(regs, "ir5", map.types[1]["ir5"], BigEndian);
        ASSERT(std::abs(back.toFloat() - 3.14f) < 1e-4);
    }
    // 3. Невалидный CSV (неизвестный Region) — запись пропускается с warning
    {
        const QByteArray badCsv =
            "\"Name\";\"Region\";\"Address\";\"DataTypeDevice\";\"DataTypeScada\";"
            "\"Access\";\"TypeString\";\"LengthString\";\"Scale\";\"Comment\"\n"
            "\"x\";\"UNKNOWN_REGION\";\"0\";\"WORD\";\"WORD\";\"ReadWrite\";\"\";\"\";\"\";\"x\"\n"
            "\"y\";\"COILS\";\"0\";\"WORD\";\"WORD\";\"ReadWrite\";\"\";\"\";\"\";\"y\"\n"
            "\"z\";\"INPUT_REGISTERS\";\"0\";\"WORD\";\"WORD\";\"ReadOnly\";\"\";\"\";\"\";\"z\"\n";
        QTemporaryFile f;
        f.open();
        f.write(badCsv);
        f.close();
        QStringList warnings;
        auto map = ModbusCsvImporter::loadFile(1, f.fileName(), nullptr, nullptr, &warnings);
        ASSERT_EQUAL(warnings.size(), 2);
        ASSERT_EQUAL(static_cast<quint16>(map.mdum[1].size()), 1);
        ASSERT(map.mdum[1].count("z") == 1);
    }
    // 4. Ошибочный файл — нечитаемый
    {
        bool ok = true;
        QString error;
        auto entries = ModbusCsvImporter::parse("/nonexistent/path.csv", &ok, &error);
        ASSERT(!ok);
        ASSERT(!error.isEmpty());
        ASSERT(entries.isEmpty());
    }
}
