#include "ModbusRegisterSerializer.h"

#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>

#include "ModbusBase.h"

static QString normalizeRegisterDataType(const QString& raw) {
    static const QHash<QString, QString> map = {
                                                {"BOOL",   "bool"},
                                                {"WORD",   "ushort"},
                                                {"INT",    "short"},      // INT (IEC) — 16-bit signed
                                                {"DWORD",  "uint"},
                                                {"DINT",   "int"},
                                                {"LWORD",  "ulong"},
                                                {"LINT",   "long"},
                                                {"REAL",   "float"},
                                                {"LREAL",  "double"},
                                                {"STRING", "string"},
                                                };
    return map.value(raw, raw);
}

static std::map<int, std::map<QString, QString>> buildRegisterToGroup(
    const std::map<int, std::map<QString, QStringList>>& transactionalGroup)
{
    std::map<int, std::map<QString, QString>> reg2group;
    for (const auto& [addr, group] : transactionalGroup) {
        for (const auto& [groupName, regNames] : group) {
            for (const QString& reg : regNames) {
                reg2group[addr][reg] = groupName;
            }
        }
    }
    return reg2group;
}

QString ModbusRegisterSerializer::serialize(int serverAddress, const ModbusRegisterMap& map) {
    QJsonObject root = toJsonObject(serverAddress, map);
    return QJsonDocument(root).toJson(QJsonDocument::Compact);
}

QJsonObject ModbusRegisterSerializer::toJsonObject(int serverAddress, const ModbusRegisterMap& map) {
    Q_UNUSED(serverAddress);
    auto regToGroup = buildRegisterToGroup(map.groups);
    QJsonArray array;
    for (const auto& [addr, _mdum] : map.mdum) {
        std::vector<std::pair<QString, QModbusDataUnit>> sortedRegs(_mdum.begin(), _mdum.end());
        std::sort(sortedRegs.begin(), sortedRegs.end(), [](const auto& a, const auto& b) {
            if (a.second.startAddress() != b.second.startAddress())
                return a.second.startAddress() < b.second.startAddress();
            if (a.second.registerType() != b.second.registerType())
                return a.second.registerType() < b.second.registerType();
            return a.first < b.first;
        });

        for (const auto& [name, unit] : sortedRegs) {
            QJsonObject obj;
            obj["RegisterName"] = name;
            obj["RegisterType"] = ModbusRegisterType_to_text(static_cast<ModbusRegisterType>(unit.registerType()));
            obj["Address"]      = unit.startAddress();
            obj["DataLength"]   = static_cast<int>(unit.valueCount());

            if (map.types.count(addr) && map.types.at(addr).count(name))
                obj["RegisterDataType"] = map.types.at(addr).at(name);
            else
                obj["RegisterDataType"] = "Undefined";

            if (map.access.count(addr) && map.access.at(addr).count(name))
                obj["Access"] = ModbusRegisterAccess_to_text(map.access.at(addr).at(name));
            else
                obj["Access"] = "ReadWrite";

            if (map.scales.count(addr) && map.scales.at(addr).count(name)) {
                const ModbusScale& sc = map.scales.at(addr).at(name);
                if (sc.isFactor())
                    obj["Scale"] = sc.factor;             // число — обратная совместимость
                else if (sc.isRange())
                    obj["Scale"] = sc.toString();         // строка "0;100;0;1"
            }

            if (regToGroup.count(addr) && regToGroup[addr].count(name)) {
                obj["TransactionGroup"] = regToGroup[addr][name];
            }

            if (map.comments.count(addr) && map.comments.at(addr).count(name)) {
                const QString cmt = map.comments.at(addr).at(name);
                if (!cmt.isEmpty())
                    obj["Comment"] = cmt;
            }
            if (map.stringTypes.count(addr) && map.stringTypes.at(addr).count(name)) {
                const QString st = map.stringTypes.at(addr).at(name);
                if (!st.isEmpty())
                    obj["TypeString"] = st;
            }

            array.append(obj);
        }
    }
    QJsonObject root;
    root["mdum"] = array;
    return root;
}

ModbusRegisterMap ModbusRegisterSerializer::deserialize(int serverAddress, const QString& json) {
    QJsonDocument doc = QJsonDocument::fromJson(json.toUtf8());
    if (doc.isNull()) return {};
    if (doc.isObject()) return fromJsonObject(serverAddress, doc.object());
    if (doc.isArray()) {
        QJsonObject root;
        root["mdum"] = doc.array();
        return fromJsonObject(serverAddress, root);
    }
    return {};
}

ModbusRegisterMap ModbusRegisterSerializer::fromJsonObject(int serverAddress, const QJsonObject& obj) {
    ModbusRegisterMap result;
    const QJsonArray array = obj["mdum"].toArray();

    for (const QJsonValue& val : array) {
        const QJsonObject o = val.toObject();
        const QString name = o["RegisterName"].toString();
        const QString regTypeStr = o["RegisterType"].toString();
        const int address = o["Address"].toInt();
        const int length  = o["DataLength"].toInt();
        const QString dataType = normalizeRegisterDataType(o["RegisterDataType"].toString());

        ModbusRegisterType regType = ModbusRegisterType_from_text(regTypeStr.toStdString().c_str());
        QModbusDataUnit::RegisterType qType = static_cast<QModbusDataUnit::RegisterType>(regType);
        QModbusDataUnit unit(qType, address, static_cast<quint16>(length));
        result.mdum[serverAddress][name] = unit;

        if (!dataType.isEmpty() && dataType != "Undefined")
            result.types[serverAddress][name] = dataType;

        const QString accessStr = o["Access"].toString();
        result.access[serverAddress][name] = ModbusRegisterAccess_from_text(accessStr.toStdString().c_str());

        if (o.contains("Scale") && !o["Scale"].isNull()) {
            const QJsonValue sv = o["Scale"];
            if (sv.isDouble()) {
                result.scales[serverAddress][name] = ModbusScale::makeFactor(sv.toDouble());
            } else if (sv.isString()) {
                ModbusScale sc = ModbusScale::parse(sv.toString());
                if (!sc.isNone())
                    result.scales[serverAddress][name] = sc;
            }
        }

        if (o.contains("TransactionGroup")) {
            const QString groupName = o["TransactionGroup"].toString();
            if (!groupName.isEmpty())
                result.groups[serverAddress][groupName].append(name);
        }

        if (o.contains("Comment")) {
            const QString cmt = o["Comment"].toString();
            if (!cmt.isEmpty())
                result.comments[serverAddress][name] = cmt;
        }
        if (o.contains("TypeString")) {
            const QString st = o["TypeString"].toString();
            if (!st.isEmpty())
                result.stringTypes[serverAddress][name] = st;
        }

    }

    // Удаляем группы с 1 регистром — они не имеют смысла для атомарной записи
    for (auto& [addr, grp] : result.groups) {
        Q_UNUSED(addr);
        for (auto it = grp.begin(); it != grp.end(); ) {
            if (it->second.size() < 2) it = grp.erase(it);
            else ++it;
        }
    }

    return result;
}

// Тесты — оставляем прежние (адаптируем к новой сигнатуре)
void testSerializeDeserialize() {
    {
        int serverAddress = 1;
        ModbusRegisterMap map;
        map.mdum[serverAddress]["reg1"] = QModbusDataUnit(QModbusDataUnit::HoldingRegisters, 0, 2);
        map.mdum[serverAddress]["reg2"] = QModbusDataUnit(QModbusDataUnit::InputRegisters, 10, 1);
        map.types[serverAddress]["reg1"] = "float";
        map.types[serverAddress]["reg2"] = "uint16";
        map.access[serverAddress]["reg1"] = ModbusRegisterAccess_ReadWrite;
        map.access[serverAddress]["reg2"] = ModbusRegisterAccess_ReadOnly;
        map.scales[serverAddress]["reg1"] = ModbusScale::makeFactor(0.1);
        map.groups[serverAddress]["groupA"] = QStringList{"reg1", "reg2"};

        QString json = ModbusRegisterSerializer::serialize(serverAddress, map);
        ModbusRegisterMap m2 = ModbusRegisterSerializer::deserialize(serverAddress, json);

        ASSERT_EQUAL(m2.mdum.size(), map.mdum.size());
        ASSERT_EQUAL(m2.types.size(), map.types.size());
        ASSERT_EQUAL(m2.access.size(), map.access.size());
        ASSERT_EQUAL(m2.scales.size(), map.scales.size());
        ASSERT_EQUAL(m2.types.at(serverAddress)["reg1"], "float");
        ASSERT_EQUAL(m2.access.at(serverAddress)["reg2"], ModbusRegisterAccess_ReadOnly);
        ASSERT(m2.scales.at(serverAddress)["reg1"].isFactor());
        ASSERT(m2.scales.at(serverAddress)["reg1"].factor > 0.099 &&
               m2.scales.at(serverAddress)["reg1"].factor < 0.101);
    }
    {
        ModbusRegisterMap m;
        m.mdum[1]["r"] = QModbusDataUnit(QModbusDataUnit::HoldingRegisters, 0, 1);
        m.types[1]["r"] = "ushort";
        m.scales[1]["r"] = ModbusScale::makeRange(0, 100, 0, 1);

        QString json = ModbusRegisterSerializer::serialize(1, m);
        auto back = ModbusRegisterSerializer::deserialize(1, json);
        ASSERT(back.scales.at(1).at("r").isRange());
        ASSERT_EQUAL(back.scales.at(1).at("r").srcMin, 0.0);
        ASSERT_EQUAL(back.scales.at(1).at("r").srcMax, 100.0);
        ASSERT_EQUAL(back.scales.at(1).at("r").dstMin, 0.0);
        ASSERT_EQUAL(back.scales.at(1).at("r").dstMax, 1.0);
    }
    {
        {
            const char* json = R"({"mdum":[
            {"RegisterName":"w","RegisterType":"InputRegister","Address":0,"DataLength":1,"RegisterDataType":"WORD"},
            {"RegisterName":"dw","RegisterType":"HoldingRegister","Address":2,"DataLength":2,"RegisterDataType":"DWORD"},
            {"RegisterName":"i","RegisterType":"InputRegister","Address":4,"DataLength":1,"RegisterDataType":"INT"},
            {"RegisterName":"di","RegisterType":"HoldingRegister","Address":5,"DataLength":2,"RegisterDataType":"DINT"},
            {"RegisterName":"r","RegisterType":"InputRegister","Address":7,"DataLength":2,"RegisterDataType":"REAL"},
            {"RegisterName":"lr","RegisterType":"HoldingRegister","Address":9,"DataLength":4,"RegisterDataType":"LREAL"}
        ]})";
            auto m = ModbusRegisterSerializer::deserialize(1, QString::fromUtf8(json));
            ASSERT_EQUAL(m.types[1]["w"],  QString("ushort"));
            ASSERT_EQUAL(m.types[1]["dw"], QString("uint"));
            ASSERT_EQUAL(m.types[1]["i"],  QString("short"));
            ASSERT_EQUAL(m.types[1]["di"], QString("int"));
            ASSERT_EQUAL(m.types[1]["r"],  QString("float"));
            ASSERT_EQUAL(m.types[1]["lr"], QString("double"));
        }
    }
}

void testEmpty() {
    ModbusRegisterMap empty;
    QString json = ModbusRegisterSerializer::serialize(1, empty);
    auto m2 = ModbusRegisterSerializer::deserialize(1, json);
    ASSERT(m2.mdum.empty());
}

void testMalformedJson() {
    auto m = ModbusRegisterSerializer::deserialize(1, "{ not json }");
    ASSERT(m.mdum.empty());
}

void ModbusRegisterSerializerTest() {
    testSerializeDeserialize();
    testEmpty();
    testMalformedJson();
}
