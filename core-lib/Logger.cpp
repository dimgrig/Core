#include "Logger.h"

#include <QMutex>
#include <QMutexLocker>

#include "CoreConfig.h"

#ifdef Q_OS_MACOS
#  include <mach-o/dyld.h>
std::string getExecutablePath() {
    uint32_t size = 0;
    _NSGetExecutablePath(nullptr, &size);
    std::vector<char> buf(size);
    if (_NSGetExecutablePath(buf.data(), &size) == 0)
        return std::string(buf.data());
    return "";
}
#elif defined(Q_OS_UNIX)
#  include <unistd.h>
std::string getExecutablePath() {
    char buffer[PATH_MAX];
    ssize_t len = readlink("/proc/self/exe", buffer, sizeof(buffer)-1);
    if (len != -1) {
        buffer[len] = '\0';
        return std::string(buffer);
    }
    return "";
}
#endif

#ifdef Q_OS_WIN
#include <windows.h>
std::string getExecutablePath() {
    // Начинаем с буфера стандартного размера
    std::vector<wchar_t> buffer(MAX_PATH);
    DWORD len = GetModuleFileNameW(NULL, buffer.data(), (DWORD)buffer.size());

    // Если буфер мал, увеличиваем его (маловероятно для пути к exe, но для надёжности)
    while (len == buffer.size() && GetLastError() == ERROR_INSUFFICIENT_BUFFER) {
        buffer.resize(buffer.size() * 2);
        len = GetModuleFileNameW(NULL, buffer.data(), (DWORD)buffer.size());
    }

    if (len == 0) return ""; // ошибка

    // Преобразуем UTF-16 в UTF-8
    int size_needed = WideCharToMultiByte(CP_UTF8, 0, buffer.data(), (int)len, NULL, 0, NULL, NULL);
    std::string result(size_needed, 0);
    WideCharToMultiByte(CP_UTF8, 0, buffer.data(), (int)len, &result[0], size_needed, NULL, NULL);
    return result;
}
#endif
std::string getExecutableDirectory() {
    std::string fullPath = getExecutablePath(); // ваша функция
    size_t pos = fullPath.find_last_of("/\\");
    if (pos != std::string::npos) {
        return fullPath.substr(0, pos);
    }
    return ""; // на случай ошибки
}

#if defined(__EMSCRIPTEN__)
Q_LOGGING_CATEGORY(logDebug,    "Debug")
Q_LOGGING_CATEGORY(logInfo,     "Info")
Q_LOGGING_CATEGORY(logWarning,  "Warning")
Q_LOGGING_CATEGORY(logCritical, "Critical")
Q_LOGGING_CATEGORY(logFatal,    "Fatal")
#else
namespace {
QLoggingCategory& createCategory(const char* name) {
    static QLoggingCategory* cat = new QLoggingCategory(name);
    return *cat;
}
}

QLoggingCategory &logDebug   = createCategory("Debug");
QLoggingCategory &logInfo    = createCategory("Info");
QLoggingCategory &logWarning = createCategory("Warning");
QLoggingCategory &logCritical= createCategory("Critical");
QLoggingCategory &logFatal   = createCategory("Fatal");
#endif

QScopedPointer<QFile> logFile;
static QMutex s_logMutex;

bool Logger::__log_enable = false;
bool Logger::__log_to_file = false;
bool Logger::__log_date = false;
std::string Logger::__log_file = "log";
int Logger::__log_keep_days = 1000;
LOG_LEV Logger::__log_level = LOG_LEV::DEBUG;

void Logger::log_init()
{
#ifndef Q_OS_WASM
    log_delete();
    LogFileOpening(1);
#endif

    switch (__log_level) {
    case LOG_LEV::DEBUG:
        QLoggingCategory::setFilterRules("*.debug=false\n"
                                         "Debug.debug=true\n"
                                         "Info.debug=true\n"
                                         "Warning.debug=true\n"
                                         "Critical.debug=true\n"
                                         "Fatal.debug=true\n");
        break;
    case LOG_LEV::INFO:
        QLoggingCategory::setFilterRules("*.debug=false\n"
                                         "Info.debug=true\n"
                                         "Warning.debug=true\n"
                                         "Critical.debug=true\n"
                                         "Fatal.debug=true\n");
        break;
    case LOG_LEV::WARNING:
        QLoggingCategory::setFilterRules("*.debug=false\n"
                                         "Warning.debug=true\n"
                                         "Critical.debug=true\n"
                                         "Fatal.debug=true\n");
        break;
    case LOG_LEV::CRITICAL:
        QLoggingCategory::setFilterRules("*.debug=false\n"
                                         "Critical.debug=true\n"
                                         "Fatal.debug=true\n");
        break;
    case LOG_LEV::FATAL:
        QLoggingCategory::setFilterRules("*.debug=false\n"
                                         "Fatal.debug=true\n");
        break;
    case LOG_LEV::NONE_LOG:
        QLoggingCategory::setFilterRules("*.debug=false\n");
        break;
    }

#ifdef Q_OS_WASM
    // В WASM не пишем в файл MEMFS, форматируем только в консоль браузера
    qInstallMessageHandler(LogMessageOutput);
#else
    if (__log_to_file) {
        qInstallMessageHandler(LogMessageOutput);
    }
#endif
}

void Logger::log_delete()
{
#ifdef Q_OS_WASM
    return;
#else
    const QDate today = QDate::currentDate();
    QString exeDir = QString::fromUtf8(getExecutableDirectory().c_str());
    if (exeDir != "") {
        const QString path = exeDir + "/log/";

        QDir dir = QDir(path);
        if (!dir.exists()) {
            dir.mkpath(".");
        } else {
            QDirIterator it(path, QStringList() << "*.txt", QDir::Files, QDirIterator::Subdirectories);
            while (it.hasNext()) {
                it.next();
                QFileInfo fileInfo = it.fileInfo();
                if (fileInfo.lastModified().date().daysTo(today) > __log_keep_days) {
                    QString filepath = fileInfo.absoluteFilePath();
                    QDir deletefile;
                    deletefile.setPath(filepath);
                    deletefile.remove(filepath);
                }

                QDir filedir = fileInfo.dir();
                if (filedir.isEmpty()) {
                    filedir.removeRecursively();
                }
            }
        }
    }
#endif
}

void Logger::LogMessageOutput(QtMsgType type, const QMessageLogContext &context, const QString &msg)
{
    Q_UNUSED(type);
    const QString dt = QDateTime::currentDateTime().toString(LOG_DT_FORMAT);
    const char *cat = context.category ? context.category : "default";

#ifdef Q_OS_WASM
    std::cout << dt.toStdString() << " [" << cat << "] : " << msg.toStdString() << '\n';
#else
    QMutexLocker locker(&s_logMutex);
    LogFileOpening(0);
    if (!logFile.isNull() && logFile->isOpen()) {
        QTextStream out(logFile.data());
        out << dt << " [" << cat << "] : " << msg << "\n";
        out.flush();
    }
    std::cout << dt.toStdString() << " [" << cat << "] : " << msg.toStdString() << std::endl;
#endif
}

void Logger::LogFileOpening(int change)
{
#ifdef Q_OS_WASM
    Q_UNUSED(change);
    return;
#else
    QString DATETIME_SUFFIX = "";
    if (__log_date) {
        if (!logFile.isNull()) {
            const QString filename = QFileInfo(logFile->fileName()).fileName();
            const QStringList filename_parts = filename.split("_");
            if (filename_parts.length() > 1) {
                if (filename_parts.last() != QDate::currentDate().toString("yyyyMMdd") + ".txt") {
                    change = 1;
                }
            }
        }
        DATETIME_SUFFIX = QDate::currentDate().toString("_yyyyMMdd");
    }

    if (change == 0 && !QCoreApplication::instance()) {
        return;
    }

    if (change == 1) {
        QString exeDir = CoreConfig::userDataDir();
        if (exeDir != "") {
            const QString path = exeDir + "/log/";
            QDir dir = QDir(path);
            if (!dir.exists()) {
                dir.mkpath(".");
            }

            logFile.reset(new QFile(exeDir + "/log/" + __log_file.c_str() + DATETIME_SUFFIX + ".txt"));
            logFile.data()->open(QFile::Append | QFile::Text);
        }
    }
#endif
}

void Logger::log_shutdown() {
    QMutexLocker locker(&s_logMutex);

    // Сбросить и закрыть файл
    if (!logFile.isNull()) {
        logFile->flush();
        logFile->close();
        logFile.reset(); // QScopedPointer удалит объект
    }
    // Отключить обработчик сообщений
    qInstallMessageHandler(nullptr);
}
