#include "DateTimeRangeWidget.h"

#include <QHBoxLayout>
#include <QVBoxLayout>

#include "Logger.h"

DateTimeRangeWidget::DateTimeRangeWidget(QWidget* parent) :
    QWidget(parent)
{
    m_startCheck = new QCheckBox(tr("Начало:"), this);
    m_endCheck   = new QCheckBox(tr("Конец:"), this);

    m_startEdit = new QDateTimeEdit(this);
    m_endEdit   = new QDateTimeEdit(this);

    m_startEdit->setDisplayFormat(_format);
    m_endEdit->setDisplayFormat(_format);

    m_startEdit->setCalendarPopup(true);
    m_endEdit->setCalendarPopup(true);

    QDateTime now = QDateTime::currentDateTime();
    m_startEdit->setDateTime(now.addDays(-1));
    m_endEdit->setDateTime(now);

    m_startCheck->setChecked(true);
    m_endCheck->setChecked(true);

    connect(m_startCheck, &QCheckBox::toggled, m_startEdit, &QWidget::setEnabled);
    connect(m_endCheck, &QCheckBox::toggled, m_endEdit, &QWidget::setEnabled);

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(5, 5, 5, 5);

    QHBoxLayout *startLayout = new QHBoxLayout();
    startLayout->addWidget(m_startCheck);
    startLayout->addWidget(m_startEdit);
    mainLayout->addLayout(startLayout);

    QHBoxLayout *endLayout = new QHBoxLayout();
    endLayout->addWidget(m_endCheck);
    endLayout->addWidget(m_endEdit);
    mainLayout->addLayout(endLayout);
}

void DateTimeRangeWidget::resetSelection() {
    m_startCheck->setChecked(false);
    m_endCheck->setChecked(false);
    emit selectionChanged(QDateTime(), QDateTime());
}

void DateTimeRangeWidget::setSelection(const QDateTime& start, const QDateTime& end) {
    if (!start.isValid() && !end.isValid()) {
        // Фильтр не задан — оставляем оба чекбокса включёнными со значениями по умолчанию
        m_startCheck->setChecked(true);
        m_endCheck->setChecked(true);
        return;
    }

    m_startCheck->setChecked(start.isValid());
    if (start.isValid()) {
        m_startEdit->setDateTime(start);
    }

    m_endCheck->setChecked(end.isValid());
    if (end.isValid()) {
        m_endEdit->setDateTime(end);
    }
}
