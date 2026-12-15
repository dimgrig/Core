#include "ModbusRegistersTableModel.h"

#include <QList>
#include <algorithm>

static QString toUiRegisterDataType(const QString& raw)
{
    const QString t = raw.trimmed().toLower();
    if (t == QLatin1String("bool"))                                         return QStringLiteral("Bool");
    if (t == QLatin1String("ushort") || t == QLatin1String("uint16") || t == QLatin1String("word"))
        return QStringLiteral("UShort");
    if (t == QLatin1String("short")  || t == QLatin1String("int16"))        return QStringLiteral("Short");
    if (t == QLatin1String("uint")   || t == QLatin1String("uint32") || t == QLatin1String("dword"))
        return QStringLiteral("UInt32");
    if (t == QLatin1String("int")    || t == QLatin1String("int32")  || t == QLatin1String("dint"))
        return QStringLiteral("Int32");
    if (t == QLatin1String("ulong")  || t == QLatin1String("ulonglong") || t == QLatin1String("lword"))
        return QStringLiteral("ULongLong");
    if (t == QLatin1String("long")   || t == QLatin1String("longlong")  || t == QLatin1String("lint"))
        return QStringLiteral("LongLong");
    if (t == QLatin1String("float")  || t == QLatin1String("real"))         return QStringLiteral("Float");
    if (t == QLatin1String("double") || t == QLatin1String("lreal"))        return QStringLiteral("Double");
    if (t == QLatin1String("string"))                                       return QStringLiteral("String");
    return raw;
}

ModbusRegistersTableModel::ModbusRegistersTableModel(const Header& header, QObject* parent)
    : BaseVirtualTableModel(parent)
    , _header(header)
{
    m_isEditable = false;
    connect(this, &QAbstractTableModel::rowsInserted, this, &ModbusRegistersTableModel::mark_as_modified);
    connect(this, &QAbstractTableModel::rowsRemoved,  this, &ModbusRegistersTableModel::mark_as_modified);
    connect(this, &QAbstractTableModel::modelReset,   this, &ModbusRegistersTableModel::mark_as_modified);
}

QStringList ModbusRegistersTableModel::columnHeaders() const
{
    QStringList titles;
    titles.reserve(static_cast<int>(_header.size()));
    for (const auto& h : _header) {
        titles.append(h.value(QStringLiteral("title")));
    }
    return titles;
}

QVariant ModbusRegistersTableModel::realData(int row, int realColumn, int role) const
{
    if (role != Qt::DisplayRole && role != Qt::EditRole)
        return QVariant();
    if (row < 0 || row >= static_cast<int>(_json.size()) || realColumn < 0 || realColumn >= static_cast<int>(_header.size()))
        return QVariant();

    const QJsonObject obj = _json.at(row).toObject();
    const QString& key = _header.at(realColumn)[QStringLiteral("index")];

    if (obj.contains(key)) {
        const QJsonValue v = obj.value(key);
        if (v.isString()) {
            return v.toString();
        }
        if (v.isDouble()) {
            if (key == QLatin1String("Address") || key == QLatin1String("DataLength")) {
                return static_cast<int>(v.toDouble());
            }
            return QString::number(v.toDouble());
        }
    }
    if (key == QLatin1String("Access")) {
        return QStringLiteral("ReadWrite");
    }
    return QVariant();
}

QVariant ModbusRegistersTableModel::virtualData(int row, int virtualColumn, int role) const
{
    Q_UNUSED(row);
    Q_UNUSED(virtualColumn);
    Q_UNUSED(role);
    return QVariant();
}

bool ModbusRegistersTableModel::setJson(const QString& data)
{
    const QJsonDocument document = QJsonDocument::fromJson(data.toUtf8());
    return setJson(document);
}

bool ModbusRegistersTableModel::setJson(const QJsonDocument& document)
{
    if (!document.isNull() && document.isObject()) {
        const QJsonObject mdumObj = document.object();
        return setJson(mdumObj.value(QStringLiteral("mdum")).toArray());
    }
    return false;
}

bool ModbusRegistersTableModel::setJson(const QJsonArray& array)
{
    QList<QJsonObject> rows;
    rows.reserve(array.size());
    for (const QJsonValue& val : array) {
        if (val.isObject()) {
            QJsonObject obj = val.toObject();
            if (obj.contains(QLatin1String("RegisterDataType"))) {
                obj[QStringLiteral("RegisterDataType")] =
                    toUiRegisterDataType(obj.value(QLatin1String("RegisterDataType")).toString());
            }
            rows.append(obj);
        }
    }

    std::sort(rows.begin(), rows.end(), [](const QJsonObject& a, const QJsonObject& b) {
        const int addrA = a.value(QLatin1String("Address")).toInt();
        const int addrB = b.value(QLatin1String("Address")).toInt();
        if (addrA != addrB)
            return addrA < addrB;

        const QString typeA = a.value(QLatin1String("RegisterType")).toString();
        const QString typeB = b.value(QLatin1String("RegisterType")).toString();
        if (typeA != typeB)
            return typeA < typeB;

        return a.value(QLatin1String("RegisterName")).toString() <
               b.value(QLatin1String("RegisterName")).toString();
    });

    QJsonArray sortedArray;
    for (const QJsonObject& obj : rows) {
        sortedArray.append(obj);
    }

    beginResetModel();
    _json = sortedArray;
    endResetModel();

    set_modified(false);
    return true;
}

QString ModbusRegistersTableModel::getJsonString() const
{
    QJsonObject rootObject;
    rootObject.insert(QStringLiteral("mdum"), _json);
    const QJsonDocument document(rootObject);
    return document.toJson(QJsonDocument::Indented);
}

bool ModbusRegistersTableModel::insertRows(int row, int count, const QModelIndex& parent)
{
    if (count <= 0 || row < 0 || row > static_cast<int>(_json.size()))
        return false;

    beginInsertRows(parent, row, row + count - 1);
    for (int i = 0; i < count; ++i) {
        _json.insert(row + i, createEmptyRow());
    }
    endInsertRows();
    return true;
}

bool ModbusRegistersTableModel::removeRows(int row, int count, const QModelIndex& parent)
{
    if (count <= 0 || row < 0 || row + count > static_cast<int>(_json.size()))
        return false;

    beginRemoveRows(parent, row, row + count - 1);
    for (int i = 0; i < count; ++i) {
        _json.removeAt(row);
    }
    endRemoveRows();
    return true;
}

bool ModbusRegistersTableModel::save()
{
    QJsonObject mdumObj;
    mdumObj.insert(QStringLiteral("mdum"), QJsonValue(_json));
    const QJsonDocument document(mdumObj);
    emit Json(QString::fromUtf8(document.toJson(QJsonDocument::Compact)));

    return BaseVirtualTableModel::save();
}

QJsonObject ModbusRegistersTableModel::getJsonObject(const QModelIndex& index) const
{
    return _json.at(index.row()).toObject();
}

QJsonObject ModbusRegistersTableModel::createEmptyRow() const
{
    QJsonObject emptyRow;
    for (const auto& heading : _header) {
        const QString& key = heading[QStringLiteral("index")];
        if (key == QLatin1String("RegisterName")) {
            emptyRow[key] = QStringLiteral("Новый регистр");
        } else if (key == QLatin1String("RegisterType")) {
            emptyRow[key] = QStringLiteral("HoldingRegister");
        } else if (key == QLatin1String("RegisterDataType")) {
            emptyRow[key] = QStringLiteral("Float");
        } else if (key == QLatin1String("Address")) {
            emptyRow[key] = 0;
        } else if (key == QLatin1String("DataLength")) {
            emptyRow[key] = 2;
        } else if (key == QLatin1String("Access")) {
            emptyRow[key] = QStringLiteral("ReadWrite");
        } else {
            emptyRow[key] = QString();
        }
    }
    return emptyRow;
}

bool ModbusRegistersTableModel::setData(const QModelIndex& index, const QVariant& value, int role)
{
    if (!index.isValid() || role != Qt::EditRole)
        return false;

    const int row = index.row();
    const int col = index.column();
    if (row < 0 || row >= static_cast<int>(_json.size()) || col < 0 || col >= static_cast<int>(_header.size()))
        return false;

    QJsonObject obj = _json.at(row).toObject();
    const QString& key = _header.at(col)[QStringLiteral("index")];

    if (key == QLatin1String("Address") || key == QLatin1String("DataLength")) {
        obj[key] = value.toInt();
    } else {
        obj[key] = value.toString();
    }

    if (key == QLatin1String("RegisterDataType")) {
        const QString newType = value.toString();
        if (newType.compare(QLatin1String("String"), Qt::CaseInsensitive) != 0) {
            obj[QStringLiteral("DataLength")] = ModbusRegister::defaultDataLengthForType(newType);
        }
    }

    _json[row] = obj;
    emit dataChanged(index, index, {role});

    if (key == QLatin1String("RegisterDataType")) {
        for (int c = 0; c < static_cast<int>(_header.size()); ++c) {
            if (_header.at(c)[QStringLiteral("index")] == QLatin1String("DataLength")) {
                const QModelIndex lenIdx = this->index(row, c);
                emit dataChanged(lenIdx, lenIdx, {role});
                break;
            }
        }
    }

    set_modified(true);
    return true;
}

void ModbusRegistersTableModel::mark_as_modified()
{
    set_modified(true);
}
