#include "ModbusRegistersViewWidget.h"

#include <QVBoxLayout>
#include <QJsonDocument>
#include <QSignalBlocker>
#include <algorithm>
#include <climits>
#include <cfloat>

#include <core-lib/Random.h>
#include <core-modbus-lib/ModbusRegisterSerializer.h>

ModbusRegistersViewWidget::ModbusRegistersViewWidget(Role role, QWidget* parent)
    : QWidget(parent)
    , m_role(role)
    , m_hideEmptyGroups(role == Role::Client)
{
    setupUi();
}

void ModbusRegistersViewWidget::setRole(Role role)
{
    if (m_role != role) {
        m_role = role;
        m_hideEmptyGroups = (role == Role::Client);
    }
}

void ModbusRegistersViewWidget::setupUi()
{
    auto* rootLayout = new QHBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);

    m_splitter = new QSplitter(Qt::Horizontal, this);
    m_splitter->setChildrenCollapsible(false);

    m_gbDi   = createGroupWithScroll(QStringLiteral("DiscreteInputs"),   m_glDi);
    m_gbCoil = createGroupWithScroll(QStringLiteral("Coils"),            m_glCoil);
    m_gbIr   = createGroupWithScroll(QStringLiteral("InputRegisters"),   m_glIr);
    m_gbHr   = createGroupWithScroll(QStringLiteral("HoldingRegisters"), m_glHr);

    m_splitter->addWidget(m_gbDi);
    m_splitter->addWidget(m_gbCoil);
    m_splitter->addWidget(m_gbIr);
    m_splitter->addWidget(m_gbHr);

    // Прозрачный поглотитель свободного места справа внутри сплиттера,
    // чтобы последнюю группу тоже можно было тянуть ручкой сплиттера
    auto* tailSpacer = new QWidget(m_splitter);
    tailSpacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    m_splitter->addWidget(tailSpacer);

    m_splitter->setStretchFactor(0, 0);
    m_splitter->setStretchFactor(1, 0);
    m_splitter->setStretchFactor(2, 0);
    m_splitter->setStretchFactor(3, 0);
    m_splitter->setStretchFactor(4, 1);

    rootLayout->addWidget(m_splitter);
}


QGroupBox* ModbusRegistersViewWidget::createGroupWithScroll(const QString& title, QGridLayout*& outGrid)
{
    auto* gb = new QGroupBox(title, m_splitter);
    auto* gbLayout = new QVBoxLayout(gb);
    gbLayout->setContentsMargins(4, 6, 4, 4);

    auto* scrollArea = new QScrollArea(gb);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

    auto* innerWidget = new QWidget(scrollArea);
    outGrid = new QGridLayout(innerWidget);
    outGrid->setContentsMargins(4, 4, 4, 4);
    outGrid->setSpacing(6);
    outGrid->setColumnStretch(0, 0);
    outGrid->setColumnStretch(1, 0);
    outGrid->setColumnStretch(2, 1);

    scrollArea->setWidget(innerWidget);
    gbLayout->addWidget(scrollArea);

    return gb;
}

bool ModbusRegistersViewWidget::isGroupReadOnly(QModbusDataUnit::RegisterType regType) const
{
    if (m_role == Role::Server) {
        return false; // На сервере все 4 группы редактируемы
    }
    return (regType == QModbusDataUnit::DiscreteInputs ||
            regType == QModbusDataUnit::InputRegisters);
}

void ModbusRegistersViewWidget::clear()
{
    emit widgetsCleared();

    m_registerWidgets.clear();
    m_registerTypes.clear();
    m_dataTypes.clear();
    m_scales.clear();

    m_diChecks.clear();
    m_coilChecks.clear();
    m_irDoubleSpins.clear();
    m_hrDoubleSpins.clear();
    m_irLineEdits.clear();
    m_hrLineEdits.clear();

    auto purgeGrid = [](QGridLayout* gl) {
        if (!gl) return;
        QLayoutItem* item = nullptr;
        while ((item = gl->takeAt(0)) != nullptr) {
            if (item->widget()) {
                delete item->widget();
            }
            delete item;
        }
        // Сбрасываем растяжение строк
        for (int r = 0; r < gl->rowCount(); ++r) {
            gl->setRowStretch(r, 0);
        }
    };

    purgeGrid(m_glDi);
    purgeGrid(m_glCoil);
    purgeGrid(m_glIr);
    purgeGrid(m_glHr);
}

void ModbusRegistersViewWidget::populate(const std::map<int, std::map<QString, QModbusDataUnit>>& mdum,
                                         const std::map<int, std::map<QString, QString>>& regDataTypes,
                                         const std::map<int, std::map<QString, ModbusScale>>& regScales)
{
    clear();

    QVector<RegisterInfo> registers;
    for (const auto& [serverAddress, regMap] : mdum) {
        for (const auto& [regName, mdu] : regMap) {
            RegisterInfo info;
            info.name    = regName;
            info.mdu     = mdu;
            info.address = mdu.startAddress();
            info.dataType = QStringLiteral("double");

            if (regDataTypes.count(serverAddress)) {
                auto dtIt = regDataTypes.at(serverAddress).find(regName);
                if (dtIt != regDataTypes.at(serverAddress).end()) {
                    info.dataType = dtIt->second;
                }
            }
            if (regScales.count(serverAddress)) {
                auto scIt = regScales.at(serverAddress).find(regName);
                if (scIt != regScales.at(serverAddress).end()) {
                    info.scale = scIt->second;
                }
            }
            registers.append(info);
        }
    }

    std::sort(registers.begin(), registers.end(),
              [](const RegisterInfo& a, const RegisterInfo& b) {
                  return a.address < b.address;
              });

    int rowDi = 0, rowCoil = 0, rowIr = 0, rowHr = 0;

    for (const auto& info : registers) {
        QGridLayout* targetGrid = nullptr;
        int* targetRow = nullptr;

        switch (info.mdu.registerType()) {
        case QModbusDataUnit::DiscreteInputs:   targetGrid = m_glDi;   targetRow = &rowDi;   break;
        case QModbusDataUnit::Coils:            targetGrid = m_glCoil; targetRow = &rowCoil; break;
        case QModbusDataUnit::InputRegisters:   targetGrid = m_glIr;   targetRow = &rowIr;   break;
        case QModbusDataUnit::HoldingRegisters: targetGrid = m_glHr;   targetRow = &rowHr;   break;
        default: break;
        }

        if (!targetGrid || !targetRow) continue;

        QWidget* valueWidget = createRegisterWidget(info);
        if (!valueWidget) continue;

        auto* label = new QLabel(info.name, targetGrid->parentWidget());
        label->setToolTip(tr("Адрес: %1").arg(info.address));

        targetGrid->addWidget(label, *targetRow, 0, Qt::AlignLeft | Qt::AlignVCenter);
        targetGrid->addWidget(valueWidget, *targetRow, 1, Qt::AlignLeft | Qt::AlignVCenter);

        m_registerWidgets[info.name] = valueWidget;
        m_registerTypes[info.name]   = info.mdu.registerType();
        m_dataTypes[info.name]       = info.dataType;
        m_scales[info.name]          = info.scale;

        (*targetRow)++;
    }

    // Прижимаем все строки в каждой группе к верху (чтобы малое число регистров не растягивалось!)
    m_glDi->setRowStretch(rowDi, 1);
    m_glCoil->setRowStretch(rowCoil, 1);
    m_glIr->setRowStretch(rowIr, 1);
    m_glHr->setRowStretch(rowHr, 1);

    if (m_hideEmptyGroups) {
        m_gbDi->setVisible(rowDi > 0);
        m_gbCoil->setVisible(rowCoil > 0);
        m_gbIr->setVisible(rowIr > 0);
        m_gbHr->setVisible(rowHr > 0);
    } else {
        m_gbDi->show();
        m_gbCoil->show();
        m_gbIr->show();
        m_gbHr->show();
    }

    QList<int> sizes;
    auto groupIdealWidth = [](QGroupBox* gb, QGridLayout* gl) -> int {
        if (!gb || gb->isHidden() || !gl || !gl->parentWidget()) return 0;
        gl->activate();
        return qMax(180, gl->parentWidget()->sizeHint().width() + 32);
    };

    sizes << groupIdealWidth(m_gbDi, m_glDi)
          << groupIdealWidth(m_gbCoil, m_glCoil)
          << groupIdealWidth(m_gbIr, m_glIr)
          << groupIdealWidth(m_gbHr, m_glHr)
          << 10000; // всё оставшееся место забирает tailSpacer

    m_splitter->setSizes(sizes);

    emit widgetsCreated();
}

void ModbusRegistersViewWidget::updateFromJson(int serverAddress, const QJsonObject& json)
{
    if (json == m_lastJson && !m_registerWidgets.isEmpty()) {
        return;
    }

    const QString compact = QString::fromUtf8(QJsonDocument(json).toJson(QJsonDocument::Compact));
    auto map = ModbusRegisterSerializer::deserialize(serverAddress, compact);
    auto mdum = map.mdum;
    auto regDataTypes = map.types;
    auto regScales = map.scales;

    m_lastJson = json;
    populate(mdum, regDataTypes, regScales);
}

QWidget* ModbusRegistersViewWidget::createRegisterWidget(const RegisterInfo& info)
{
    const QString dt = info.dataType.toLower();

    switch (info.mdu.registerType()) {
    case QModbusDataUnit::DiscreteInputs:
    case QModbusDataUnit::Coils:
        return createCheckBox(info);

    case QModbusDataUnit::InputRegisters:
    case QModbusDataUnit::HoldingRegisters: {
        if (dt.contains("string")) {
            return createLineEdit(info);
        }
        if (dt.contains("double") || dt.contains("float")) {
            return createDoubleSpinBox(info);
        }
        if (dt.contains("short") || dt.contains("int16") ||
            dt.contains("ushort") || dt.contains("uint16")) {
            // В режиме Server или при наличии масштабирования удобнее QDoubleSpinBox
            if (m_role == Role::Server ||
                !info.scale.isNone() ||
                info.name.contains("* 0.1") ||
                info.name.contains("* 0.01")) {
                return createDoubleSpinBox(info);
            }
            return createSpinBox(info);
        }
        if (dt.contains("int") || dt.contains("long") || dt.contains("uint")) {
            return createDoubleSpinBox(info);
        }
        return nullptr;
    }
    default:
        return nullptr;
    }
}

QDoubleSpinBox* ModbusRegistersViewWidget::createDoubleSpinBox(const RegisterInfo& info)
{
    auto* dsb = new QDoubleSpinBox();
    dsb->setObjectName(QStringLiteral("dsb_") + info.name);
    dsb->setMinimumSize({90, 22});
    dsb->setMaximumWidth(150);

    const bool readOnly = isGroupReadOnly(info.mdu.registerType());
    dsb->setProperty("modbusRegister", info.name);
    dsb->setProperty("modbusDataType", info.dataType);
    dsb->setProperty("modbusDirection", readOnly ? "ReadOnly" : "ReadWrite");

    const QString dt = info.dataType.toLower();
    if (dt.contains("float") || dt.contains("double")) {
        dsb->setDecimals(2);
        dsb->setSingleStep(0.01);
        dsb->setRange(-DBL_MAX, DBL_MAX);
    } else if (dt.contains("ulong") || dt.contains("uint64")) {
        dsb->setDecimals(0);
        dsb->setSingleStep(1);
        dsb->setRange(0.0, static_cast<double>(ULONG_MAX));
    } else if (dt.contains("long") || dt.contains("int64")) {
        dsb->setDecimals(0);
        dsb->setSingleStep(1);
        dsb->setRange(static_cast<double>(LONG_MIN), static_cast<double>(LONG_MAX));
    } else if (dt.contains("uint") || dt.contains("uint32")) {
        dsb->setDecimals(0);
        dsb->setSingleStep(1);
        dsb->setRange(0.0, static_cast<double>(UINT_MAX));
    } else if (dt.contains("int") || dt.contains("int32")) {
        dsb->setDecimals(0);
        dsb->setSingleStep(1);
        dsb->setRange(static_cast<double>(INT_MIN), static_cast<double>(INT_MAX));
    } else if (dt.contains("ushort") || dt.contains("uint16")) {
        dsb->setDecimals(0);
        dsb->setSingleStep(1);
        dsb->setRange(0.0, static_cast<double>(USHRT_MAX));
    } else if (dt.contains("short") || dt.contains("int16")) {
        dsb->setDecimals(0);
        dsb->setSingleStep(1);
        dsb->setRange(static_cast<double>(SHRT_MIN), static_cast<double>(SHRT_MAX));
    }
    ModbusScale eff = info.scale;
    if (eff.isNone()) {
        if (info.name.contains("* 0.01"))     eff = ModbusScale::makeFactor(0.01);
        else if (info.name.contains("* 0.1")) eff = ModbusScale::makeFactor(0.1);
    }
    if (eff.isFactor()) {
        const double f = eff.factor;
        dsb->setRange(dsb->minimum() * f, dsb->maximum() * f);
        dsb->setSingleStep(f);
        int dec = (f >= 0.1) ? 1 : (f >= 0.01) ? 2 : (f >= 0.001) ? 3 : 4;
        if (dec > dsb->decimals()) dsb->setDecimals(dec);
    } else if (eff.isRange()) {
        dsb->setRange(eff.dstMin, eff.dstMax);
        const double span = eff.dstMax - eff.dstMin;
        dsb->setSingleStep(span > 0.0 ? span / 100.0 : 0.01);
        int dec = (span >= 100.0) ? 0 : (span >= 10.0) ? 1 : (span >= 1.0) ? 2 : 3;
        dsb->setDecimals(dec);
    }
    if (info.mdu.valueCount() > 0) {
        const QVariant v = ModbusDataConverter::registersToVariant(
            info.mdu.values(), info.name, info.dataType, BigEndian, eff);
        dsb->setValue(v.toDouble());
    }
    if (info.mdu.registerType() == QModbusDataUnit::InputRegisters) {
        m_irDoubleSpins.push_back(dsb);
    } else {
        m_hrDoubleSpins.push_back(dsb);
    }
    if (readOnly) {
        dsb->setEnabled(false);
    } else {
        const QString regName = info.name;
        connect(dsb, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
                this, [this, regName](double val) {
                    emit registerValueChanged(regName, val);
                });
        connect(dsb, &QDoubleSpinBox::editingFinished,
                this, [dsb]() {
                    dsb->setProperty("baseMean", dsb->value());
                });
    }
    return dsb;
}

QSpinBox* ModbusRegistersViewWidget::createSpinBox(const RegisterInfo& info)
{
    auto* sb = new QSpinBox();
    sb->setObjectName(QStringLiteral("sb_") + info.name);
    sb->setMinimumSize({90, 22});
    sb->setMaximumWidth(150);

    const bool readOnly = isGroupReadOnly(info.mdu.registerType());
    sb->setProperty("modbusRegister", info.name);
    sb->setProperty("modbusDataType", info.dataType);
    sb->setProperty("modbusDirection", readOnly ? "ReadOnly" : "ReadWrite");
    sb->setSingleStep(1);
    const QString dt = info.dataType.toLower();
    if (dt.contains("ushort") || dt.contains("uint16")) {
        sb->setRange(0, USHRT_MAX);
    } else if (dt.contains("short") || dt.contains("int16")) {
        sb->setRange(SHRT_MIN, SHRT_MAX);
    } else {
        sb->setRange(INT_MIN, INT_MAX);
    }
    if (info.mdu.valueCount() > 0) {
        const QVariant v = ModbusDataConverter::registersToVariant(
            info.mdu.values(), info.name, info.dataType, BigEndian, info.scale);
        sb->setValue(v.toInt());
    }
    if (readOnly) {
        sb->setEnabled(false);
    } else {
        const QString regName = info.name;
        connect(sb, QOverload<int>::of(&QSpinBox::valueChanged),
                this, [this, regName](int val) {
                    emit registerValueChanged(regName, val);
                });
    }
    return sb;
}

QCheckBox* ModbusRegistersViewWidget::createCheckBox(const RegisterInfo& info)
{
    auto* cb = new QCheckBox();
    cb->setObjectName(QStringLiteral("cb_") + info.name);
    const bool readOnly = isGroupReadOnly(info.mdu.registerType());
    cb->setProperty("modbusRegister", info.name);
    cb->setProperty("modbusDataType", "bool");
    cb->setProperty("modbusDirection", readOnly ? "ReadOnly" : "ReadWrite");
    if (info.mdu.valueCount() > 0) {
        cb->setChecked(info.mdu.value(0) != 0);
    }
    if (info.mdu.registerType() == QModbusDataUnit::DiscreteInputs) {
        m_diChecks.push_back(cb);
    } else {
        m_coilChecks.push_back(cb);
    }
    if (readOnly) {
        cb->setEnabled(false);
    } else {
        const QString regName = info.name;
        connect(cb, &QCheckBox::clicked,
                this, [this, regName](bool checked) {
                    emit registerValueChanged(regName, checked);
                });
    }
    return cb;
}
QLineEdit* ModbusRegistersViewWidget::createLineEdit(const RegisterInfo& info)
{
    auto* le = new QLineEdit();
    le->setObjectName(QStringLiteral("le_") + info.name);
    const bool readOnly = isGroupReadOnly(info.mdu.registerType());
    le->setProperty("modbusRegister", info.name);
    le->setProperty("modbusDataType", "string");
    le->setProperty("modbusDirection", readOnly ? "ReadOnly" : "ReadWrite");
    if (info.mdu.valueCount() > 0) {
        const QVariant v = ModbusDataConverter::registersToVariant(
            info.mdu.values(), info.name, info.dataType, BigEndian, info.scale);
        le->setText(v.toString());
    }
    if (info.mdu.registerType() == QModbusDataUnit::InputRegisters) {
        m_irLineEdits.push_back(le);
    } else {
        m_hrLineEdits.push_back(le);
    }
    if (readOnly) {
        le->setReadOnly(true);
    } else {
        const QString regName = info.name;
        connect(le, &QLineEdit::textChanged,
                this, [this, regName](const QString& text) {
                    emit registerStringChanged(regName, text);
                });
    }
    return le;
}

void ModbusRegistersViewWidget::initDefaultServerValues()
{
    resetRandomizationBase();

    int cnt = 1;
    for (auto* cb : m_diChecks) {
        if (!cb) continue;
        cb->setChecked((cnt++ % 2) != 0);
        QString n = cb->objectName();
        n.remove(QStringLiteral("cb_"));
        emit registerValueChanged(n, cb->isChecked());
    }
    cnt = 1;
    for (auto* cb : m_coilChecks) {
        if (!cb) continue;
        cb->setChecked((cnt++ % 2) != 0);
        QString n = cb->objectName();
        n.remove(QStringLiteral("cb_"));
        emit registerValueChanged(n, cb->isChecked());
    }

    for (auto* le : m_irLineEdits) {
        QString n = le->objectName();
        n.remove(QStringLiteral("le_"));
        le->setText(n);
    }
    for (auto* le : m_hrLineEdits) {
        QString n = le->objectName();
        n.remove(QStringLiteral("le_"));
        le->setText(n);
    }

    auto setInitialSpinValue = [](QDoubleSpinBox* dsb, int idx) {
        if (!dsb) return;
        double candidate = static_cast<double>(idx) + static_cast<double>(idx) / 10.0;
        if (candidate < dsb->minimum() || candidate > dsb->maximum()) {
            // Если задана кастомная шкала (например, Range 4..20 или Factor 0.01) — берём валидное значение внутри шкалы
            const double span = dsb->maximum() - dsb->minimum();
            if (std::isfinite(span) && span > 0.0) {
                candidate = dsb->minimum() + std::min(span * 0.1 * idx, span * 0.9);
            } else {
                candidate = qBound(dsb->minimum(), dsb->singleStep() * idx, dsb->maximum());
            }
        }
        if (qFuzzyIsNull(candidate) && dsb->maximum() > 0.0) {
            candidate = std::min(dsb->singleStep(), dsb->maximum());
        }
        dsb->setValue(candidate);
        emit dsb->valueChanged(dsb->value());
    };

    int idx = 1;
    for (auto* dsb : m_irDoubleSpins) {
        setInitialSpinValue(dsb, idx++);
    }
    idx = 1;
    for (auto* dsb : m_hrDoubleSpins) {
        setInitialSpinValue(dsb, idx++);
    }
}

void ModbusRegistersViewWidget::applyRandomization(double skoPercent)
{
    if (skoPercent <= 0.0) return;

    auto perturb = [skoPercent](std::vector<QDoubleSpinBox*>& spins) {
        for (auto* dsb : spins) {
            if (!dsb) continue;

            QVariant baseProp = dsb->property("baseMean");
            if (!baseProp.isValid()) {
                baseProp = dsb->value();
                dsb->setProperty("baseMean", baseProp);
            }
            const double baseMean = baseProp.toDouble();
            const double minStdDev = (dsb->decimals() > 0) ? dsb->singleStep() : 0.01;
            const double stdDev = std::max(skoPercent * std::abs(baseMean) / 100.0, minStdDev);

            const double noisyVal = Random::generateNormalNoise(baseMean, stdDev);
            dsb->setValue(std::clamp(noisyVal, dsb->minimum(), dsb->maximum()));
        }
    };

    perturb(m_irDoubleSpins);
    perturb(m_hrDoubleSpins);
}

void ModbusRegistersViewWidget::setRegisterValues(const std::map<int, std::map<QString, QModbusDataUnit>>& mdum,
                                                  BytesFormat format)
{
    for (const auto& [serverAddress, regMap] : mdum) {
        Q_UNUSED(serverAddress);
        for (const auto& [regName, mdu] : regMap) {
            setRegisterFromUnit(regName, mdu, format);
        }
    }
}

void ModbusRegistersViewWidget::emitAllCurrentValues()
{
    for (auto* cb : m_diChecks) {
        if (!cb) continue;
        QString n = cb->objectName();
        n.remove(QStringLiteral("cb_"));
        emit registerValueChanged(n, cb->isChecked());
    }
    for (auto* cb : m_coilChecks) {
        if (!cb) continue;
        QString n = cb->objectName();
        n.remove(QStringLiteral("cb_"));
        emit registerValueChanged(n, cb->isChecked());
    }
    for (auto* dsb : m_irDoubleSpins) {
        if (!dsb) continue;
        QString n = dsb->objectName();
        n.remove(QStringLiteral("dsb_"));
        emit registerValueChanged(n, dsb->value());
        connect(dsb, &QDoubleSpinBox::editingFinished, this, [dsb]() {
            dsb->setProperty("baseMean", dsb->value());
        });
    }
    for (auto* dsb : m_hrDoubleSpins) {
        if (!dsb) continue;
        QString n = dsb->objectName();
        n.remove(QStringLiteral("dsb_"));
        emit registerValueChanged(n, dsb->value());
        connect(dsb, &QDoubleSpinBox::editingFinished, this, [dsb]() {
            dsb->setProperty("baseMean", dsb->value());
        });
    }
    for (auto* le : m_irLineEdits) {
        if (!le) continue;
        QString n = le->objectName();
        n.remove(QStringLiteral("le_"));
        emit registerStringChanged(n, le->text());
    }
    for (auto* le : m_hrLineEdits) {
        if (!le) continue;
        QString n = le->objectName();
        n.remove(QStringLiteral("le_"));
        emit registerStringChanged(n, le->text());
    }
}

void ModbusRegistersViewWidget::setRegisterValue(const QString& registerName, const QVariant& value)
{
    auto it = m_registerWidgets.find(registerName);
    if (it == m_registerWidgets.end() || !it.value()) return;
    QWidget* w = it.value();
    QSignalBlocker blocker(w);
    if (auto* dsb = qobject_cast<QDoubleSpinBox*>(w)) {
        dsb->setValue(value.toDouble());
    } else if (auto* sb = qobject_cast<QSpinBox*>(w)) {
        sb->setValue(value.toInt());
    } else if (auto* cb = qobject_cast<QCheckBox*>(w)) {
        cb->setChecked(value.toBool());
    } else if (auto* le = qobject_cast<QLineEdit*>(w)) {
        le->setText(value.toString());
    }
}

void ModbusRegistersViewWidget::setRegisterFromUnit(const QString& registerName,
                                                    const QModbusDataUnit& mdu,
                                                    BytesFormat format)
{
    const QString dataType = m_dataTypes.value(registerName, QStringLiteral("double"));
    const ModbusScale scale = m_scales.value(registerName);
    if (dataType.toLower().contains("bool") ||
        m_registerTypes.value(registerName) == QModbusDataUnit::Coils ||
        m_registerTypes.value(registerName) == QModbusDataUnit::DiscreteInputs) {
        setRegisterValue(registerName, mdu.valueCount() > 0 && mdu.value(0) != 0);
        return;
    }
    const QVariant val = ModbusDataConverter::registersToVariant(
        mdu.values(), registerName, dataType, format, scale);
    setRegisterValue(registerName, val);
}

void ModbusRegistersViewWidget::resetRandomizationBase()
{
    for (auto* dsb : m_irDoubleSpins) {
        if (dsb) dsb->setProperty("baseMean", QVariant());
    }
    for (auto* dsb : m_hrDoubleSpins) {
        if (dsb) dsb->setProperty("baseMean", QVariant());
    }
}

QModbusDataUnit::RegisterType ModbusRegistersViewWidget::getRegisterType(const QString& name) const
{
    return m_registerTypes.value(name, QModbusDataUnit::Invalid);
}

QString ModbusRegistersViewWidget::getRegisterDataType(const QString& name) const
{
    return m_dataTypes.value(name);
}

QWidget* ModbusRegistersViewWidget::getRegisterWidget(const QString& name) const
{
    return m_registerWidgets.value(name, nullptr);
}

QStringList ModbusRegistersViewWidget::getRegisterNames() const
{
    return m_registerWidgets.keys();
}
