#ifndef CORE_MODBUS_REGISTERS_TABLE_MODEL_H
#define CORE_MODBUS_REGISTERS_TABLE_MODEL_H

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMap>
#include <QStringList>
#include <QVector>

#include <core-modbus-lib/ModbusRegister.h>
#include "BaseVirtualTableModel.h"
#include "core-mvc-lib-global.h"

class CORE_MVC_LIB_EXPORT ModbusRegistersTableModel : public BaseVirtualTableModel {
    Q_OBJECT
public:
    typedef QMap<QString, QString> Heading;
    typedef QVector<Heading> Header;

    explicit ModbusRegistersTableModel(const Header& header = ModbusRegister::tableHeaderSpec(),
                                       QObject* parent = nullptr);
    ~ModbusRegistersTableModel() override = default;

    // ── Контракт BaseVirtualTableModel ──
    int         baseColumnCount()    const override { return static_cast<int>(_header.size()); }
    int         virtualColumnCount() const override { return 0; }
    QStringList columnHeaders()      const override;
    int         entityCount()        const override { return static_cast<int>(_json.size()); }
    QVariant    realData(int row, int realColumn, int role) const override;
    QVariant    virtualData(int row, int virtualColumn, int role) const override;

    // ── Переопределение редактирования и строк ──
    bool setData(const QModelIndex& index, const QVariant& value, int role = Qt::EditRole) override;
    bool insertRows(int row, int count, const QModelIndex& parent = QModelIndex()) override;
    bool removeRows(int row, int count, const QModelIndex& parent = QModelIndex()) override;

    // ── Работа с JSON ──
    bool setJson(const QString& data);
    bool setJson(const QJsonDocument& document);
    bool setJson(const QJsonArray& array);

    QJsonArray getJsonArray() const { return _json; }
    QString getJsonString() const;

signals:
    void Json(const QString& data);

public slots:
    bool save() override;

private slots:
    void mark_as_modified();

protected:
    virtual QJsonObject getJsonObject(const QModelIndex& index) const;
    QJsonObject createEmptyRow() const;

private:
    Header _header;
    QJsonArray _json;
};

#endif // CORE_MODBUS_REGISTERS_TABLE_MODEL_H
