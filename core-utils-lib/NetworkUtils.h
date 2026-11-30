#ifndef NETWORKUTILS_H
#define NETWORKUTILS_H

#include <QObject>
#include "core-utils-lib-global.h"

class CORE_UTILS_LIB_EXPORT NetworkUtils : public QObject {
    Q_OBJECT
public:
    explicit NetworkUtils(QObject *parent = nullptr) = delete;

    /**
     * @brief Проверяет наличие РЕАЛЬНОГО подключения к интернету.
     *
     * В отличие от QNetworkInformation, эта функция не просто проверяет
     * наличие активного сетевого интерфейса (что может быть LAN без WAN
     * или режим точки доступа), а пытается установить TCP-соединение
     * с надежными публичными серверами.
     *
     * @param timeoutMs Таймаут на попытку подключения к одному серверу (по умолчанию 2000 мс).
     * @return true, если удалось подключиться хотя бы к одному серверу.
     */
    static bool isOnline(int timeoutMs = 2000);

private:
    static bool hasActiveNetworkInterface();
    static bool checkTcpConnectivity(int timeoutMs);
};

#endif // NETWORKUTILS_H
