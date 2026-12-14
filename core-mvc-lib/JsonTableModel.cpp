#include "JsonTableModel.h"

#include <QJsonObject>

static QString toUiRegisterDataType(const QString& raw) {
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

JsonTableModel::JsonTableModel(const JsonTableModel::Header& header, QObject *parent)
    : QAbstractTableModel(parent)
    , _header(header)
{
    connect(this, &QAbstractTableModel::dataChanged, this, &JsonTableModel::data_changed);
    connect(this, &QAbstractTableModel::rowsInserted, this, &JsonTableModel::mark_as_modified);
    connect(this, &QAbstractTableModel::rowsRemoved, this, &JsonTableModel::mark_as_modified);
    connect(this, &QAbstractTableModel::modelReset, this, &JsonTableModel::mark_as_modified);
}

bool JsonTableModel::setJson(const QString &data) {
    QJsonDocument document = QJsonDocument::fromJson(data.toUtf8());
    return this->setJson(document);
}

bool JsonTableModel::setJson(const QJsonDocument &document) {
    if (!document.isNull() && document.isObject()) {
        QJsonObject mdum_object = document.object();
        QJsonArray mdum_array = mdum_object["mdum"].toArray();
        return setJson(mdum_array);
    }
    return false;
}

bool JsonTableModel::setJson(const QJsonArray& array) {
    QList<QJsonObject> rows;
    rows.reserve(array.size());
    for (const QJsonValue& val : array) {
        if (val.isObject()) {
            QJsonObject obj = val.toObject();
            if (obj.contains(QLatin1String("RegisterDataType"))) {
                obj[QLatin1String("RegisterDataType")] =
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

    _is_modified = false;
    emit modified(false);

    return true;
}


QString JsonTableModel::getJsonString() const {
    QJsonObject rootObject;
    rootObject.insert("mdum", _json);
    QJsonDocument document(rootObject);
    return document.toJson(QJsonDocument::Indented);
}

void JsonTableModel::set_modified(bool is_modified) {
    if (_is_modified != is_modified) {
        _is_modified = is_modified;
        emit modified(_is_modified);
    }
}

void JsonTableModel::set_editable(bool is_editable) {
    _is_editable = is_editable;
}

bool JsonTableModel::insertRows(int row, int count, const QModelIndex &parent) {
    if (row < 0 || row > _json.size())
        return false;

    beginInsertRows(parent, row, row + count - 1);

    for (int i = 0; i < count; ++i) {
        QJsonObject newRow = createEmptyRow();
        _json.insert(row + i, newRow);
    }

    endInsertRows();
    return true;
}

bool JsonTableModel::removeRows(int row, int count, const QModelIndex &parent) {
    if (row < 0 || row + count > _json.size())
        return false;

    beginRemoveRows(parent, row, row + count - 1);

    for (int i = 0; i < count; ++i) {
        _json.removeAt(row);
    }

    endRemoveRows();
    return true;
}

void JsonTableModel::save() {
    QJsonObject mdum_object;
    mdum_object.insert(QString("mdum"), QJsonValue(this->_json));
    QJsonDocument document(mdum_object);
    QString data = document.toJson(QJsonDocument::Compact);
    emit Json(data);

    _is_modified = false;
    emit modified(false);
}

QVariant JsonTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (role != Qt::DisplayRole)
        return QVariant();

    if (orientation == Qt::Horizontal && section >= 0 && section < _header.size()) {
        return _header[section]["title"];
    }
    return QVariant();
}

int JsonTableModel::rowCount(const QModelIndex &parent) const {
    Q_UNUSED(parent);
    return _json.size();
}

int JsonTableModel::columnCount(const QModelIndex &parent) const {
    Q_UNUSED(parent);
    return _header.size();
}

QJsonObject JsonTableModel::getJsonObject(const QModelIndex &index) const
{
    const QJsonValue& value = _json[index.row()];
    return value.toObject();
}

QJsonObject JsonTableModel::createEmptyRow() const
{
    QJsonObject emptyRow;

    for (const auto &heading : _header) {
        const QString &key = heading["index"];

        if (key == "RegisterName") {
            emptyRow[key] = QStringLiteral("Новый регистр");
        } else if (key == "RegisterType") {
            emptyRow[key] = QStringLiteral("HoldingRegister");
        } else if (key == "RegisterDataType") {
            emptyRow[key] = QStringLiteral("Float");
        } else if (key == "Address") {
            emptyRow[key] = 0;
        } else if (key == "DataLength") {
            emptyRow[key] = 2;
        } else if (key == "Access") {
            emptyRow[key] = QStringLiteral("ReadWrite");
        } else {
            emptyRow[key] = QString();
        }
    }

    return emptyRow;
}

QVariant JsonTableModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid())
        return QVariant();

    if (role == Qt::DisplayRole || role == Qt::EditRole) {
        QJsonObject obj = getJsonObject(index);
        const QString& key = _header[index.column()]["index"];
        if (obj.contains(key)) {
            QJsonValue v = obj[key];

            if (v.isString()) {
                return v.toString();
            } else if (v.isDouble()) {
                if (key == QLatin1String("Address") || key == QLatin1String("DataLength")) {
                    return static_cast<int>(v.toDouble());
                }
                return QString::number(v.toDouble());
            }
        }
        if (key == QLatin1String("Access")) {
            return QStringLiteral("ReadWrite");
        }
    }
    return QVariant();
}

Qt::ItemFlags JsonTableModel::flags(const QModelIndex &index) const {
    if (!index.isValid())
        return Qt::ItemIsEnabled;

    Qt::ItemFlags default_flags = QAbstractItemModel::flags(index) | Qt::ItemIsEditable;

    if (!is_editable()) {
        default_flags &= ~Qt::ItemIsEditable;
    }

    return default_flags;
}

bool JsonTableModel::setData(const QModelIndex &index, const QVariant &value, int role) {
    if (!index.isValid() || role != Qt::EditRole)
        return false;

    QJsonObject obj = getJsonObject(index);
    const QString& key = _header[index.column()]["index"];

    if (key == QLatin1String("Address") || key == QLatin1String("DataLength")) {
        obj[key] = value.toInt();
    } else {
        obj[key] = value.toString();
    }

    // При смене типа данных автоматически пересчитываем стандартную длину в регистрах (кроме String)
    if (key == QLatin1String("RegisterDataType")) {
        const QString newType = value.toString();
        if (newType.compare(QLatin1String("String"), Qt::CaseInsensitive) != 0) {
            const int autoLen = ModbusRegister::defaultDataLengthForType(newType);
            obj[QStringLiteral("DataLength")] = autoLen;
        }
    }

    _json[index.row()] = obj;
    emit dataChanged(index, index);

    if (key == QLatin1String("RegisterDataType")) {
        for (int c = 0; c < _header.size(); ++c) {
            if (_header[c]["index"] == QLatin1String("DataLength")) {
                const QModelIndex lenIdx = this->index(index.row(), c);
                emit dataChanged(lenIdx, lenIdx);
                break;
            }
        }
    }

    if (!_is_modified) {
        _is_modified = true;
        emit modified(true);
    }

    return true;
}

void JsonTableModel::data_changed(const QModelIndex &topLeft, const QModelIndex &bottomRight) {
    Q_UNUSED(topLeft);
    Q_UNUSED(bottomRight);

    if (!_is_modified) {
        _is_modified = true;
        emit modified(true);
    }
}

void JsonTableModel::mark_as_modified() {
    if (!_is_modified) {
        _is_modified = true;
        emit modified(true);
    }
}
