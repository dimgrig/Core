#include "aqp.h"
#include <QApplication>
#include <QColorDialog>
#include <QDir>
#include <QFile>
#include <QInputDialog>
#include <QHash>
#include <QPushButton>
#include <QRegularExpression>
#include <QSet>
#include <QStringList>
#include <QTextStream>
#include <QTimer>

#include "templates.h"
#include "MessageBox.h"

static QHash<QString, QSet<QString> > formatForMimeType;

void readMimeTypeData(const QString &filename)
{
    // static — чтобы регулярка компилировалась один раз (её дорого создавать).
    static const QRegularExpression whitespace(QStringLiteral("\\s+"));

    QFile file(filename);
    if (file.open(QIODevice::ReadOnly|QIODevice::Text)) {
        QTextStream in(&file);
        while (!in.atEnd()) {
            QString line = in.readLine();
            QStringList parts = line.split(whitespace);
            if (parts.isEmpty())
                continue;

#if QT_VERSION > QT_VERSION_CHECK(6, 0, 0)
            QStringList suffixesList = parts.mid(1);
            QSet<QString> suffixes(suffixesList.begin(), suffixesList.end());
#else
    #if QT_VERSION > QT_VERSION_CHECK(5, 15, 8)
                QSet<QString> suffixes = QListToQSet(parts.mid(1));
    #else
                QSet<QString> suffixes = QSet<QString>::fromList(parts.mid(1));
    #endif
#endif
            formatForMimeType[parts.at(0)].unite(suffixes);
        }
    }
}


void initializeFormatForMimeType()
{
    if (formatForMimeType.isEmpty()) {
        QString filename("/etc/mime.types");
        if (QFile::exists(filename))
            readMimeTypeData(filename);
        readMimeTypeData(":/mime.types");
    }
}


namespace AQP {

void information(QWidget *parent, const QString &title,
                 const QString &text, const QString &detailedText)
{
//#if QT_VERSION >= 0x040600
//    QScopedPointer<QMessageBox> messageBox(new QMessageBox(parent));
//#else
//    QSharedPointer<QMessageBox> messageBox(new QMessageBox(parent));
//#endif
//    //messageBox->setOption(QMessageBox::Option::DontUseNativeDialog, true);
    MessageBox *messageBox = new MessageBox(parent);
    if (parent)
        messageBox->setWindowModality(Qt::NonModal);
    messageBox->setAttribute(Qt::WA_DeleteOnClose, true);
    messageBox->setWindowTitle(QString("%1 - %2")
            .arg(QApplication::applicationName()).arg(title));
    messageBox->setText(text);
    if (!detailedText.isEmpty())
        messageBox->setInformativeText(detailedText);
    messageBox->setIcon(QMessageBox::Information);
    messageBox->addButton(QMessageBox::Ok);
    messageBox->show();
}

void error(QWidget *parent, const QString &title,
           const QString &text, const QString &detailedText)
{
#if QT_VERSION >= 0x040600
    QScopedPointer<MessageBox> messageBox(new MessageBox(parent));
#else
    QSharedPointer<MessageBox> messageBox(new MessageBox(parent));
#endif
    messageBox->setWindowModality(Qt::NonModal);
    messageBox->setAttribute(Qt::WA_DeleteOnClose, true);
    messageBox->setWindowTitle(QString("%1 - %2")
                                   .arg(QApplication::applicationName()).arg(title));
    messageBox->setText(text);
    if (!detailedText.isEmpty())
        messageBox->setInformativeText(detailedText);
    messageBox->setIcon(QMessageBox::Critical);
    messageBox->addButton(QMessageBox::Ok);
    messageBox->show();
}

void warning(QWidget *parent, const QString &title,
             const QString &text, const QString &detailedText, int delay, int close) {
//#if QT_VERSION >= 0x040600
//    QScopedPointer<MessageBox> messageBox(new MessageBox(parent));
//#else
//    QSharedPointer<MessageBox> messageBox(new MessageBox(parent));
//#endif
//    if (parent)
//        messageBox->setWindowModality(Qt::WindowModal);
//    else
//        messageBox->setWindowModality(Qt::NonModal);
    MessageBox *messageBox = new MessageBox(parent);
    messageBox->setWindowModality(Qt::NonModal);
    messageBox->setAttribute(Qt::WA_DeleteOnClose, true);
    messageBox->setWindowTitle(QString("%1 - %2")
                                   .arg(QApplication::applicationName()).arg(title));
    messageBox->setText(text);
    if (!detailedText.isEmpty())
        messageBox->setInformativeText(detailedText);
    messageBox->setIcon(QMessageBox::Warning);
    messageBox->addButton(QMessageBox::Ok);

    messageBox->set_delay(delay);
    messageBox->set_close(close);
    messageBox->show();
}

bool question(QWidget *parent, const QString &title,
              const QString &text, const QString &detailedText,
              const QString &yesText, const QString &noText)
{
#if QT_VERSION >= 0x040600
    QScopedPointer<QMessageBox> messageBox(new QMessageBox(parent));
#else
    QSharedPointer<QMessageBox> messageBox(new QMessageBox(parent));
#endif
    if (parent)
        messageBox->setWindowModality(Qt::WindowModal);
    messageBox->setWindowTitle(QString("%1 - %2")
            .arg(QApplication::applicationName()).arg(title));
    messageBox->setText(text);
    if (!detailedText.isEmpty())
        messageBox->setInformativeText(detailedText);
    messageBox->setIcon(QMessageBox::Question);
    QAbstractButton *yesButton = messageBox->addButton(yesText,
            QMessageBox::AcceptRole);
    messageBox->addButton(noText, QMessageBox::RejectRole);
    messageBox->setDefaultButton(
            qobject_cast<QPushButton*>(yesButton));
    messageBox->exec();
    return messageBox->clickedButton() == yesButton;
}

bool okToDelete(QWidget *parent, const QString &title,
                const QString &text, const QString &detailedText)
{
#if QT_VERSION >= 0x040600
    QScopedPointer<QMessageBox> messageBox(new QMessageBox(parent));
#else
    QSharedPointer<QMessageBox> messageBox(new QMessageBox(parent));
#endif
    if (parent)
        messageBox->setWindowModality(Qt::WindowModal);
    messageBox->setIcon(QMessageBox::Question);
    messageBox->setWindowTitle(QString("%1 - %2")
            .arg(QApplication::applicationName()).arg(title));
    messageBox->setText(text);
    if (!detailedText.isEmpty())
        messageBox->setInformativeText(detailedText);
    QAbstractButton *deleteButton = messageBox->addButton(
            QObject::tr("У&далить"), QMessageBox::AcceptRole);
    messageBox->addButton(QObject::tr("Отме&на"),
                          QMessageBox::RejectRole);
    messageBox->setDefaultButton(
            qobject_cast<QPushButton*>(deleteButton));
    messageBox->exec();
    return messageBox->clickedButton() == deleteButton;
}

void questionAsync(QWidget *parent, const QString &title,
                   const QString &text, std::function<void(bool)> callback,
                   const QString &detailedText,
                   const QString &yesText, const QString &noText)
{
    MessageBox *messageBox = new MessageBox(parent);
    if (parent)
        messageBox->setWindowModality(Qt::WindowModal);
    messageBox->setAttribute(Qt::WA_DeleteOnClose, true);
    messageBox->setWindowTitle(QString("%1 - %2")
                                   .arg(QApplication::applicationName()).arg(title));
    messageBox->setText(text);
    if (!detailedText.isEmpty())
        messageBox->setInformativeText(detailedText);
    messageBox->setIcon(QMessageBox::Question);

    QAbstractButton *yesButton = messageBox->addButton(yesText, QMessageBox::AcceptRole);
    messageBox->addButton(noText, QMessageBox::RejectRole);
    messageBox->setDefaultButton(qobject_cast<QPushButton*>(yesButton));

    QObject::connect(messageBox, &QMessageBox::finished, messageBox,
                     [messageBox, yesButton, callback](int) {
                         if (callback) {
                             callback(messageBox->clickedButton() == yesButton);
                         }
                     });

    messageBox->open();
}

void okToDeleteAsync(QWidget *parent, const QString &title,
                     const QString &text, std::function<void(bool)> callback,
                     const QString &detailedText)
{
    questionAsync(parent, title, text, std::move(callback), detailedText,
                  QObject::tr("У&далить"), QObject::tr("Отме&на"));
}

void getTextAsync(QWidget *parent, const QString &title,
                  const QString &label, std::function<void(const QString &, bool)> callback,
                  QLineEdit::EchoMode mode, const QString &defaultText)
{
    auto *dialog = new QInputDialog(parent);
    if (parent)
        dialog->setWindowModality(Qt::WindowModal);
    dialog->setAttribute(Qt::WA_DeleteOnClose, true);
    dialog->setWindowTitle(title);
    dialog->setLabelText(label);
    dialog->setTextEchoMode(mode);
    dialog->setTextValue(defaultText);
    dialog->setOkButtonText(QObject::tr("OK"));
    dialog->setCancelButtonText(QObject::tr("Отмена"));

    QObject::connect(dialog, &QInputDialog::finished, dialog, [dialog, callback](int result) {
        if (callback) {
            callback(dialog->textValue(), result == QDialog::Accepted);
        }
    });

    dialog->open();
}

void getIntAsync(QWidget *parent, const QString &title,
                 const QString &label, int value, int minValue, int maxValue, int step,
                 std::function<void(int, bool)> callback)
{
    auto *dialog = new QInputDialog(parent);
    if (parent)
        dialog->setWindowModality(Qt::WindowModal);
    dialog->setAttribute(Qt::WA_DeleteOnClose, true);
    dialog->setWindowTitle(title);
    dialog->setLabelText(label);
    dialog->setInputMode(QInputDialog::IntInput);
    dialog->setIntRange(minValue, maxValue);
    dialog->setIntStep(step);
    dialog->setIntValue(value);
    dialog->setOkButtonText(QObject::tr("OK"));
    dialog->setCancelButtonText(QObject::tr("Отмена"));

    QObject::connect(dialog, &QInputDialog::finished, dialog, [dialog, callback](int result) {
        if (callback) {
            callback(dialog->intValue(), result == QDialog::Accepted);
        }
    });

    dialog->open();
}

void getDoubleAsync(QWidget *parent, const QString &title,
                    const QString &label, double value, double minValue, double maxValue, int decimals,
                    std::function<void(double, bool)> callback)
{
    auto *dialog = new QInputDialog(parent);
    if (parent)
        dialog->setWindowModality(Qt::WindowModal);
    dialog->setAttribute(Qt::WA_DeleteOnClose, true);
    dialog->setWindowTitle(title);
    dialog->setLabelText(label);
    dialog->setInputMode(QInputDialog::DoubleInput);
    dialog->setDoubleRange(minValue, maxValue);
    dialog->setDoubleDecimals(decimals);
    dialog->setDoubleValue(value);
    dialog->setOkButtonText(QObject::tr("OK"));
    dialog->setCancelButtonText(QObject::tr("Отмена"));

    QObject::connect(dialog, &QInputDialog::finished, dialog, [dialog, callback](int result) {
        if (callback) {
            callback(dialog->doubleValue(), result == QDialog::Accepted);
        }
    });

    dialog->open();
}

void getColorAsync(QWidget *parent, const QColor &initial,
                   const QString &title, std::function<void(const QColor &)> callback)
{
    auto *dialog = new QColorDialog(initial, parent);
    if (parent)
        dialog->setWindowModality(Qt::WindowModal);
    dialog->setAttribute(Qt::WA_DeleteOnClose, true);
    dialog->setWindowTitle(title);

    QObject::connect(dialog, &QColorDialog::finished, dialog, [dialog, callback](int result) {
        if (callback) {
            callback(result == QDialog::Accepted ? dialog->selectedColor() : QColor());
        }
    });

    dialog->open();
}

void getItemAsync(QWidget *parent, const QString &title,
                  const QString &label, const QStringList &items, int current, bool editable,
                  std::function<void(const QString &, bool)> callback)
{
    auto *dialog = new QInputDialog(parent);
    if (parent)
        dialog->setWindowModality(Qt::WindowModal);
    dialog->setAttribute(Qt::WA_DeleteOnClose, true);
    dialog->setWindowTitle(title);
    dialog->setLabelText(label);
    dialog->setComboBoxItems(items);
    dialog->setComboBoxEditable(editable);
    if (current >= 0 && current < items.size()) {
        dialog->setTextValue(items.at(current));
    }
    dialog->setOkButtonText(QObject::tr("OK"));
    dialog->setCancelButtonText(QObject::tr("Отмена"));

    QObject::connect(dialog, &QInputDialog::finished, dialog, [dialog, callback](int result) {
        if (callback) {
            callback(dialog->textValue(), result == QDialog::Accepted);
        }
    });

    dialog->open();
}

void hoursMinutesSecondsForMSec(const int msec, int *hours,
                                int *minutes, int *seconds)
{
    if (hours)
        *hours = (msec / (60 * 60 * 1000)) % 60;
    if (minutes)
        *minutes = (msec / (60 * 1000)) % 60;
    if (seconds)
        *seconds = (msec / 1000) % 60;
}


QString applicationPathOf(const QString &path)
{
    QDir dir(QApplication::applicationDirPath());
#ifdef Q_WS_WIN
    if (dir.dirName().toLower() == "debug" ||
        dir.dirName().toLower() == "release")
        dir.cdUp();
#elif defined(Q_WS_MAC)
    if (dir.dirName() == "MacOS") {
        dir.cdUp();
        dir.cdUp();
        dir.cdUp();
    }
#endif
    if (!path.isEmpty())
        dir.cd(path);
    return dir.canonicalPath();
}


QString filenameFilter(const QString &name,
                       const QList<QByteArray> formats)
{
    QStringList fileFormatList;
    foreach (const QByteArray &ba, formats)
        fileFormatList += ba;
    if (fileFormatList.isEmpty())
        fileFormatList << "*";
    else
        fileFormatList.sort();
    QString fileFormats = QString("%1 (*.").arg(name);
    fileFormats += fileFormatList.join(" *.") + ")";
    return fileFormats;
}


QString filenameFilter(const QString &name,
                       const QStringList &mimeTypes)
{
    initializeFormatForMimeType();
    QSet<QString> formats;
    foreach (const QString &mimeType, mimeTypes)
        formats.unite(formatForMimeType.value(mimeType));
#if QT_VERSION > QT_VERSION_CHECK(6, 0, 0)
    QStringList fileFormatList = formats.values();
#else
    #if QT_VERSION > QT_VERSION_CHECK(5, 15, 8)
        QStringList fileFormatList = QSetToQStringList(formats);
    #else
        QStringList fileFormatList = QList<QString>::fromSet(formats);
    #endif
#endif

    if (fileFormatList.isEmpty())
        fileFormatList << "*";
    else
        fileFormatList.sort();
    QString fileFormats = QString("%1 (*.").arg(name);
    fileFormats += fileFormatList.join(" *.") + ")";
    return fileFormats;
}


QSet<QString> suffixesForMimeTypes(const QStringList &mimeTypes)
{
    initializeFormatForMimeType();
    QSet<QString> formats;
    foreach (const QString &mimeType, mimeTypes)
        formats.unite(formatForMimeType.value(mimeType));
    if (mimeTypes.count() && mimeTypes.at(0).startsWith("audio/")) {
        // TWEAK: Supported audio formats that are not reported as such:
        formats.insert("wav");
    }
    return formats;
}


QVector<int> chunkSizes(const int size, const int chunkCount)
{
    Q_ASSERT(size > 0 && chunkCount > 0);
    if (chunkCount == 1)
        return QVector<int>() << size;
    QVector<int> result(chunkCount, size / chunkCount);
    if (int remainder = size % chunkCount) {
        int index = 0;
        for (int i = 0; i < remainder; ++i) {
            ++result[index];
            ++index;
            index %= chunkCount;
        }
    }
    return result;
}


} // namespace AQP
