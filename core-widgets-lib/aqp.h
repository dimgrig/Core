#ifndef AQP_HPP
#define AQP_HPP

#include <iostream>

#include <QApplication>
#include <QByteArray>
#include <QLineEdit>
#include <QList>
#include <QMessageBox>
#include <QSet>
#if QT_VERSION >= 0x040600
#include <QScopedPointer>
#else
#include <QSharedPointer>
#endif
#include <QString>
#include <QVector>
#ifdef Q_CC_MSVC
#include <math.h>
#else
#include <cmath>
#endif
#include <exception>

#include <core-lib/Logger.h>

#include "core-widgets-lib-global.h"

#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    class QStringList;
#endif

namespace AQP {

class CORE_WIDGETS_LIB_EXPORT Error : public std::exception
{
public:
    explicit Error(const QString &message) throw()
        : message(message) {
        qCDebug(logCritical()) << message;
    }
    ~Error() throw() {}

    const char *what() const throw() {
        return message_c;
    }

private:
    const char *message_c;
    QString message;
};

CORE_WIDGETS_LIB_EXPORT void information(QWidget *parent, const QString &title,
        const QString &text, const QString &detailedText=QString());
CORE_WIDGETS_LIB_EXPORT void error(QWidget *parent, const QString &title,
        const QString &text, const QString &detailedText=QString());
CORE_WIDGETS_LIB_EXPORT void warning(QWidget *parent, const QString &title,
        const QString &text, const QString &detailedText=QString(), int delay = 0, int close = 0);
CORE_WIDGETS_LIB_EXPORT bool question(QWidget *parent, const QString &title,
        const QString &text, const QString &detailedText=QString(),
        const QString &yesText=QObject::tr("&Да"),
        const QString &noText=QObject::tr("&Нет"));
CORE_WIDGETS_LIB_EXPORT bool okToDelete(QWidget *parent, const QString &title,
        const QString &text, const QString &detailedText=QString());
CORE_WIDGETS_LIB_EXPORT void questionAsync(QWidget *parent, const QString &title,
                                           const QString &text, std::function<void(bool)> callback,
                                           const QString &detailedText = QString(),
                                           const QString &yesText = QObject::tr("&Да"),
                                           const QString &noText = QObject::tr("&Нет"));
CORE_WIDGETS_LIB_EXPORT void okToDeleteAsync(QWidget *parent, const QString &title,
                                             const QString &text, std::function<void(bool)> callback,
                                             const QString &detailedText = QString());
CORE_WIDGETS_LIB_EXPORT void getTextAsync(QWidget *parent, const QString &title,
                                          const QString &label, std::function<void(const QString &text, bool ok)> callback,
                                          QLineEdit::EchoMode mode = QLineEdit::Normal,
                                          const QString &defaultText = QString());
CORE_WIDGETS_LIB_EXPORT void getIntAsync(QWidget *parent, const QString &title,
                                         const QString &label, int value, int minValue, int maxValue, int step,
                                         std::function<void(int value, bool ok)> callback);
CORE_WIDGETS_LIB_EXPORT void getDoubleAsync(QWidget *parent, const QString &title,
                                            const QString &label, double value, double minValue, double maxValue, int decimals,
                                            std::function<void(double value, bool ok)> callback);
CORE_WIDGETS_LIB_EXPORT void getColorAsync(QWidget *parent, const QColor &initial,
                                           const QString &title, std::function<void(const QColor &color)> callback);
CORE_WIDGETS_LIB_EXPORT void getItemAsync(QWidget *parent, const QString &title,
                                          const QString &label, const QStringList &items, int current, bool editable,
                                          std::function<void(const QString &item, bool ok)> callback);

template<typename T>
bool okToClearData(bool (T::*saveData)(), T *parent,
        const QString &title, const QString &text,
        const QString &detailedText=QString())
{
    Q_ASSERT(saveData && parent);
#if QT_VERSION >= 0x040600
    QScopedPointer<QMessageBox> messageBox(new QMessageBox(parent));
#else
    QSharedPointer<QMessageBox> messageBox(new QMessageBox(parent));
#endif
    messageBox->setWindowModality(Qt::WindowModal);
    messageBox->setIcon(QMessageBox::Question);
    messageBox->setWindowTitle(QString("%1 - %2")
            .arg(QApplication::applicationName()).arg(title));
    messageBox->setText(text);
    if (!detailedText.isEmpty())
        messageBox->setInformativeText(detailedText);
    messageBox->addButton(QMessageBox::Save);
    messageBox->addButton(QMessageBox::Discard);
    messageBox->addButton(QMessageBox::Cancel);
    messageBox->setDefaultButton(QMessageBox::Save);
    messageBox->exec();
    if (messageBox->clickedButton() ==
        messageBox->button(QMessageBox::Cancel))
        return false;
    if (messageBox->clickedButton() ==
        messageBox->button(QMessageBox::Save))
        return (parent->*saveData)();
    return true;
}

const int MSecPerSecond = 1000;

CORE_WIDGETS_LIB_EXPORT void hoursMinutesSecondsForMSec(const int msec, int *hours,
                                int *minutes, int *seconds);

CORE_WIDGETS_LIB_EXPORT QString applicationPathOf(const QString &path=QString());
CORE_WIDGETS_LIB_EXPORT QString filenameFilter(const QString &name,
                       const QList<QByteArray> formats);
CORE_WIDGETS_LIB_EXPORT QString filenameFilter(const QString &name,
                       const QStringList &mimeTypes);
CORE_WIDGETS_LIB_EXPORT QSet<QString> suffixesForMimeTypes(const QStringList &mimeTypes);

CORE_WIDGETS_LIB_EXPORT QVector<int> chunkSizes(const int size, const int chunkCount);

} // namespace AQP

#endif // AQP_HPP
