#include "ModbusClientWidget.h"

#include <QVBoxLayout>
#include <QLabel>
#include <core-journal-lib/Categories.h>
#include <core-journal-lib/JournalAccess.h>

ModbusClientWidget::ModbusClientWidget(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
}

void ModbusClientWidget::setupUI()
{
    if (layout()) {
        delete layout();
    }

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    m_view = new ModbusRegistersViewWidget(ModbusRegistersViewWidget::Role::Client, this);
    layout->addWidget(m_view);

    connect(m_view, &ModbusRegistersViewWidget::widgetsCleared,
            this, &ModbusClientWidget::widgetsCleared);
    connect(m_view, &ModbusRegistersViewWidget::widgetsCreated,
            this, &ModbusClientWidget::widgetsCreated);
    connect(m_view, &ModbusRegistersViewWidget::registerValueChanged,
            this, &ModbusClientWidget::registerValueChanged);
}

void ModbusClientWidget::clearUI()
{
    if (m_view) {
        m_view->clear();
    }
}

void ModbusClientWidget::createFromRegisters(const std::map<int, std::map<QString, QModbusDataUnit>> &modbus,
                                             const std::map<int, std::map<QString, QString>> &reg_data_type)
{
    if (m_view) {
        m_view->populate(modbus, reg_data_type);
    }
}

void ModbusClientWidget::updateFromJson(int serverAddress, const QJsonObject &json)
{
    if (!m_view) return;

    try {
        m_view->updateFromJson(serverAddress, json);
    } catch (const std::exception &e) {
        if (auto* j = JournalAccess::journal()) {
            j->critical(Category::Modbus, QString("Не удалось обновить Modbus клиент %1").arg(e.what()));
        }
        m_view->clear();
    }
}

void ModbusClientWidget::onRegisterValueChange(const QString &registerName, const QVariant &value)
{
    if (m_view) {
        m_view->setRegisterValue(registerName, value);
    }
}

QModbusDataUnit::RegisterType ModbusClientWidget::getRegisterType(const QString& name) const
{
    return m_view ? m_view->getRegisterType(name) : QModbusDataUnit::Invalid;
}

QString ModbusClientWidget::getRegisterDataType(const QString& name) const
{
    return m_view ? m_view->getRegisterDataType(name) : QString();
}

QWidget* ModbusClientWidget::getRegisterWidget(const QString& name) const
{
    return m_view ? m_view->getRegisterWidget(name) : nullptr;
}

QStringList ModbusClientWidget::getRegisterNames() const
{
    return m_view ? m_view->getRegisterNames() : QStringList();
}

QMap<QString, QPointer<QWidget>> ModbusClientWidget::getRegisterWidgets() const
{
    return m_view ? m_view->getRegisterWidgets() : QMap<QString, QPointer<QWidget>>();
}

void ModbusClientWidget::setRegisterValues(const std::map<int, std::map<QString, QModbusDataUnit>> &modbus)
{
    if (m_view) {
        m_view->setRegisterValues(modbus);
    }
}
