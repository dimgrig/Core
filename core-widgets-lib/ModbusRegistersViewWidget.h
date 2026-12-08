#ifndef MODBUSREGISTERSVIEWWIDGET_H
#define MODBUSREGISTERSVIEWWIDGET_H

#include <QWidget>
#include <QSplitter>
#include <QGroupBox>
#include <QGridLayout>
#include <QScrollArea>
#include <QLabel>
#include <QCheckBox>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QLineEdit>
#include <QJsonObject>
#include <QMap>
#include <QPointer>
#include <vector>
#include <map>

#if defined(CORE_ENABLE_SERIAL) || !defined(__EMSCRIPTEN__)
#include <QModbusDataUnit>
#else
#include <core-modbus-lib/WasmModbusStubs.h>
#endif

#include <core-modbus-lib/ModbusScale.h>
#include <core-modbus-lib/ModbusDataConverter.h>

#include "core-widgets-lib-global.h"

class CORE_WIDGETS_LIB_EXPORT ModbusRegistersViewWidget : public QWidget
{
    Q_OBJECT
public:
    enum class Role {
        Client, // DI и IR только для чтения; Coils и HR редактируемые
        Server  // Все 4 группы редактируемые (локальная симуляция / слейв)
    };
    Q_ENUM(Role)

    explicit ModbusRegistersViewWidget(Role role = Role::Client, QWidget* parent = nullptr);
    ~ModbusRegistersViewWidget() override = default;

    Role role() const { return m_role; }
    void setRole(Role role);

    /// Скрывать ли пустые группы (по умолчанию true для Client, false для Server)
    void setHideEmptyGroups(bool hide) { m_hideEmptyGroups = hide; }
    bool hideEmptyGroups() const { return m_hideEmptyGroups; }

    /// Перестраивает виджеты из карт регистров (как в ModbusBase / ModbusRegisterSerializer)
    void populate(const std::map<int, std::map<QString, QModbusDataUnit>>& mdum,
                  const std::map<int, std::map<QString, QString>>& regDataTypes,
                  const std::map<int, std::map<QString, ModbusScale>>& regScales = {});

    /// Перестраивает или обновляет из JSON-описания регистров
    void updateFromJson(int serverAddress, const QJsonObject& json);

    /// Инициализирует начальные демонстрационные значения (для тестового сервера)
    void initDefaultServerValues();

    /// Применяет случайное отклонение (СКО в %) ко всем числовым IR и HR (для тестового сервера)
    void applyRandomization(double skoPercent);

    void clear();
    bool hasWidgets() const { return !m_registerWidgets.isEmpty(); }

    // ── Доступ к виджетам и метаданным (совместимо с ModbusBindingsController) ──
    QModbusDataUnit::RegisterType getRegisterType(const QString& name) const;
    QString getRegisterDataType(const QString& name) const;
    QWidget* getRegisterWidget(const QString& name) const;
    QStringList getRegisterNames() const;
    QMap<QString, QPointer<QWidget>> getRegisterWidgets() const { return m_registerWidgets; }

    QSplitter* splitter() const { return m_splitter; }

    void setRegisterValues(const std::map<int, std::map<QString, QModbusDataUnit>>& mdum, BytesFormat format = BigEndian);

    void emitAllCurrentValues();

public slots:
    /// Программное обновление значения виджета без повторного испускания сигнала изменения
    void setRegisterValue(const QString& registerName, const QVariant& value);
    void setRegisterFromUnit(const QString& registerName,
                             const QModbusDataUnit& mdu,
                             BytesFormat format = BigEndian);

    void resetRandomizationBase();
signals:
    void widgetsCleared();
    void widgetsCreated();
    void registerValueChanged(const QString& registerName, const QVariant& value);
    void registerStringChanged(const QString& registerName, const QString& value);

private:
    struct RegisterInfo {
        QString name;
        QModbusDataUnit mdu;
        QString dataType;
        ModbusScale scale;
        int address = 0;
    };

    void setupUi();
    QGroupBox* createGroupWithScroll(const QString& title, QGridLayout*& outGrid);

    QWidget* createRegisterWidget(const RegisterInfo& info);
    QDoubleSpinBox* createDoubleSpinBox(const RegisterInfo& info);
    QSpinBox* createSpinBox(const RegisterInfo& info);
    QCheckBox* createCheckBox(const RegisterInfo& info);
    QLineEdit* createLineEdit(const RegisterInfo& info);

    bool isGroupReadOnly(QModbusDataUnit::RegisterType regType) const;

    Role m_role = Role::Client;
    bool m_hideEmptyGroups = true;

    QSplitter* m_splitter = nullptr;

    QGroupBox* m_gbDi   = nullptr;
    QGroupBox* m_gbCoil = nullptr;
    QGroupBox* m_gbIr   = nullptr;
    QGroupBox* m_gbHr   = nullptr;

    QGridLayout* m_glDi   = nullptr;
    QGridLayout* m_glCoil = nullptr;
    QGridLayout* m_glIr   = nullptr;
    QGridLayout* m_glHr   = nullptr;

    QMap<QString, QPointer<QWidget>> m_registerWidgets;
    QMap<QString, QModbusDataUnit::RegisterType> m_registerTypes;
    QMap<QString, QString> m_dataTypes;
    QMap<QString, ModbusScale> m_scales;

    std::vector<QCheckBox*>      m_diChecks;
    std::vector<QCheckBox*>      m_coilChecks;
    std::vector<QDoubleSpinBox*> m_irDoubleSpins;
    std::vector<QDoubleSpinBox*> m_hrDoubleSpins;
    std::vector<QLineEdit*>      m_irLineEdits;
    std::vector<QLineEdit*>      m_hrLineEdits;

    QJsonObject m_lastJson;
};

#endif // MODBUSREGISTERSVIEWWIDGET_H
