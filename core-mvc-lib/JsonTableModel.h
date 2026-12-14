#ifndef CORE_JSON_TABLE_MODEL_H
#define CORE_JSON_TABLE_MODEL_H

#include <QObject>
#include <QVector>
#include <QMap>
#include <QAbstractTableModel>
#include <QJsonDocument>
#include <QJsonArray>

#include <core-modbus-lib/ModbusRegister.h>
#include "core-mvc-lib-global.h"

class CORE_MVC_LIB_EXPORT JsonTableModel : public QAbstractTableModel {
    Q_OBJECT
public:
    typedef QMap<QString, QString> Heading;
    typedef QVector<Heading> Header;

    explicit JsonTableModel(const Header& header = ModbusRegister::tableHeaderSpec(),
                            QObject *parent = nullptr);

    bool setJson(const QString &data);
    bool setJson(const QJsonDocument& document);
    bool setJson(const QJsonArray& array);

    QJsonArray getJsonArray() const { return _json; }
    QString getJsonString() const;

    bool is_modified() const { return _is_modified; }
    void set_modified(bool is_modified = false);

    bool is_editable() const { return _is_editable; }
    void set_editable(bool is_editable = false);

    bool insertRows(int row, int count, const QModelIndex &parent = QModelIndex()) override;
    bool removeRows(int row, int count, const QModelIndex &parent = QModelIndex()) override;

signals:
    void Json(const QString &data);
    void modified(bool modified);

public slots:
    void save();

private slots:
    void data_changed(const QModelIndex &topLeft, const QModelIndex &bottomRight);
    void mark_as_modified();

protected:
    virtual QJsonObject getJsonObject(const QModelIndex &index) const;
    QJsonObject createEmptyRow() const;

    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;
    bool setData(const QModelIndex &index, const QVariant &value, int role) override;

private:
    Header _header;
    QJsonArray _json;

    bool _is_modified = false;
    bool _is_editable = false;
};

#endif // CORE_JSON_TABLE_MODEL_H
