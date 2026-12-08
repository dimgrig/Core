#ifndef DATETIMERANGEWIDGET_H
#define DATETIMERANGEWIDGET_H

#include <QCheckBox>
#include <QDateTimeEdit>
#include <QPushButton>
#include <QTextCharFormat>

#include <core-lib/CoreConfig.h>

#include "core-widgets-lib-global.h"

class CORE_WIDGETS_LIB_EXPORT DateTimeRangeWidget : public QWidget {
    Q_OBJECT
public:
    DateTimeRangeWidget(QWidget* parent = nullptr);

    void resetSelection();

    QDateTime startDateTime() const { return m_startCheck->isChecked() ? m_startEdit->dateTime() : QDateTime(); }
    QDateTime endDateTime() const { return m_endCheck->isChecked() ? m_endEdit->dateTime() : QDateTime(); }

    void set_format(QString format) { _format = format; }
    QString get_format() const { return _format; }

signals:
    void selectionChanged(const QDateTime& start, const QDateTime& end);

public slots:
    void setSelection(const QDateTime& start, const QDateTime& end);

private:
    QCheckBox *m_startCheck = nullptr;
    QCheckBox *m_endCheck = nullptr;
    QDateTimeEdit *m_startEdit = nullptr;
    QDateTimeEdit *m_endEdit = nullptr;

    QString _format = DATE_TIME_FORMAT_WITHOUT_MS;
};

#endif // DATETIMERANGEWIDGET_H
