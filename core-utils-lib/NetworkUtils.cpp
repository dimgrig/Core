#include "NetworkUtils.h"
#include <QNetworkInterface>
#include <QNetworkAddressEntry>
#include <QTcpSocket>
#include <QHostAddress>
#include <QElapsedTimer>

#if QT_VERSION >= QT_VERSION_CHECK(6, 4, 0)
#include <QNetworkInformation>
#endif

#ifdef Q_OS_WASM
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QEventLoop>
#include <QUrl>
#include <emscripten.h>
#endif

// Список надежных публичных серверов для проверки связности.
// Используем IP-адреса, чтобы исключить зависимость от DNS-резолвинга.
struct ConnectivityEndpoint {
    const char* host;
    quint16 port;
};

static const ConnectivityEndpoint g_endpoints[] = {
    // Cloudflare DNS (очень быстрый отклик)
    {"1.1.1.1", 53},
    // Google Public DNS
    {"8.8.8.8", 53},
    // Quad9 DNS
    {"9.9.9.9", 53},
    // Cloudflare HTTP (fallback, если ICMP/53 блокируется)
    {"1.1.1.1", 80},
    // Google HTTP
    {"8.8.8.8", 80}
};

bool NetworkUtils::hasActiveNetworkInterface() {
#ifdef Q_OS_WASM
    // В Wasm QNetworkInterface::allInterfaces() всегда пуст из-за песочницы браузера.
    // Используем QNetworkInformation (читает navigator.onLine).
#if QT_VERSION >= QT_VERSION_CHECK(6, 4, 0)
    if (QNetworkInformation::loadDefaultBackend()) {
        if (auto *info = QNetworkInformation::instance()) {
            return info->reachability() != QNetworkInformation::Reachability::Disconnected;
        }
    }
#endif
    return true;
#else
    const auto interfaces = QNetworkInterface::allInterfaces();
    for (const QNetworkInterface &iface : interfaces) {
        if (iface.flags().testFlag(QNetworkInterface::IsUp) &&
            !iface.flags().testFlag(QNetworkInterface::IsLoopBack)) {

            for (const QNetworkAddressEntry &entry : iface.addressEntries()) {
                if (entry.ip().protocol() != QAbstractSocket::UnknownNetworkLayerProtocol) {
                    return true;
                }
            }
        }
    }
    return false;
#endif
}

bool NetworkUtils::checkTcpConnectivity(int timeoutMs) {
#ifdef Q_OS_WASM
    // В Wasm сырые TCP-сокеты запрещены браузером, используем HTTP HEAD запрос.
    // Если проект собран без ASYNCIFY, QEventLoop.exec() может повесить вкладку,
    // поэтому проверяем возможность использования или делаем запрос.
    static QNetworkAccessManager nam;

    // ВАЖНО: URL должен быть HTTPS (если сайт на HTTPS) и отдавать заголовок CORS
    // Access-Control-Allow-Origin: * (либо быть на том же домене, что и Wasm-приложение).
    QNetworkRequest request(QUrl("https://cloudflare.com"));
    request.setTransferTimeout(timeoutMs);
    request.setAttribute(QNetworkRequest::CacheLoadControlAttribute, QNetworkRequest::AlwaysNetwork);

    QNetworkReply *reply = nam.head(request);
    QEventLoop loop;
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);

    // Работает корректно при включенном Asyncify в Emscripten (-sASYNCIFY)
    loop.exec(QEventLoop::ExcludeUserInputEvents);

    bool success = (reply->error() == QNetworkReply::NoError);
    reply->deleteLater();
    return success;
#else
    QTcpSocket socket;

    // Перебираем endpoints, пока не найдем доступный или не истечет общее время
    for (const auto& ep : g_endpoints) {
        socket.abort(); // Сбрасываем предыдущее состояние

        socket.connectToHost(ep.host, ep.port);

        if (socket.waitForConnected(timeoutMs)) {
            socket.disconnectFromHost();
            return true;
        }
    }

    return false;
#endif
}

bool NetworkUtils::isOnline(int timeoutMs) {
    // Шаг 1: Быстрая проверка — есть ли вообще сетевой интерфейс?
    // Если нет — смысла пытаться стучаться во внешний мир нет.
    if (!hasActiveNetworkInterface()) {
        return false;
    }

    // Шаг 2: Пытаемся установить реальное TCP-соединение
    if (checkTcpConnectivity(timeoutMs)) {
        return true;
    }

// Шаг 3: Fallback для Qt 6.4+ — если TCP заблокирован фаерволом,
// но QNetworkInformation считает, что мы онлайн (Reachability),
// всё равно не доверяем ему полностью. Возвращаем false.
#if QT_VERSION >= QT_VERSION_CHECK(6, 4, 0)
    if (QNetworkInformation::instance()) {
        // Можно добавить логику: если reachability == Online, но TCP не прошел,
        // возможно, это корпоративный фаервол. Но для безопасности возвращаем false.
        return false;
    }
#endif

    return false;
}
