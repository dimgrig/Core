#include "NetworkUtils.h"
#include <QNetworkInterface>
#include <QNetworkAddressEntry>
#include <QTcpSocket>
#include <QHostAddress>
#include <QElapsedTimer>

#if QT_VERSION >= QT_VERSION_CHECK(6, 4, 0)
#include <QNetworkInformation>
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
}

bool NetworkUtils::checkTcpConnectivity(int timeoutMs) {
#ifdef Q_OS_WASM
    // В Wasm прямые TCP-сокеты недоступны, полагаемся только на QNetworkInformation
    return false;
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
