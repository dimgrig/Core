#ifndef CORE_MODBUS_CLIENT_WIDGET_H
#define CORE_MODBUS_CLIENT_WIDGET_H

#include <QWidget>
#include <QJsonObject>
#include <QMap>
#include <QPointer>
#include <map>

#include "ModbusRegistersViewWidget.h"
#include "core-widgets-lib-global.h"

class CORE_WIDGETS_LIB_EXPORT ModbusClientWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ModbusClientWidget(QWidget *parent = nullptr);
    ~ModbusClientWidget() override = default;

    bool areWidgetsCreated() const { return m_view && m_view->hasWidgets(); }
    bool hasWidgets() const { return m_view && m_view->hasWidgets(); }

    void setupUI();
    void clearUI();

    void createFromRegisters(const std::map<int, std::map<QString, QModbusDataUnit>> &modbus,
                             const std::map<int, std::map<QString, QString>> &reg_data_type);

    void updateFromJson(int serverAddress, const QJsonObject &json);

    QModbusDataUnit::RegisterType getRegisterType(const QString& name) const;
    QString getRegisterDataType(const QString& name) const;
    QWidget* getRegisterWidget(const QString& name) const;
    QStringList getRegisterNames() const;
    QMap<QString, QPointer<QWidget>> getRegisterWidgets() const;

    ModbusRegistersViewWidget* viewWidget() const { return m_view; }

    void setRegisterValues(const std::map<int, std::map<QString, QModbusDataUnit>> &modbus);

signals:
    void widgetsCleared();
    void widgetsCreated();
    void registerValueChanged(const QString &registerName, const QVariant &value);

public slots:
    void onRegisterValueChange(const QString &registerName, const QVariant &value);

private:
    ModbusRegistersViewWidget* m_view = nullptr;
};

#endif // CORE_MODBUS_CLIENT_WIDGET_H
