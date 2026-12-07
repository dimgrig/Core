#ifndef IUSERSPROVIDER_H
#define IUSERSPROVIDER_H

#include <QObject>
#include <QString>
#include <QStringList>
#include "core-widgets-lib-global.h"

class CORE_WIDGETS_LIB_EXPORT IUsersProvider : public QObject {
    Q_OBJECT
public:
    explicit IUsersProvider(QObject* parent = nullptr) : QObject(parent) {}
    ~IUsersProvider() override = default;

    /// Асинхронная проверка логина/пароля. Результат приходит сигналами loginSucceeded / loginFailed.
    virtual void authenticate(const QString& login, const QString& password) = 0;

    /// Асинхронный запрос автологина (пользователя по умолчанию).
    virtual void requestAutoLogin() = 0;

    /// Асинхронная загрузка списка пользователей (формат "Роль: Логин") и логина по умолчанию.
    virtual void fetchUsers() = 0;

    /// CRUD-операции управления пользователями
    virtual void addUser(const QString& login, const QString& role, const QString& password) = 0;
    virtual void updateUserPassword(const QString& login, const QString& role, const QString& newPassword) = 0;
    virtual void deleteUser(const QString& login, const QString& role) = 0;

    virtual void setDefaultUser(const QString& login, const QString& password) = 0;
    virtual void clearDefaultUser() = 0;

signals:
    void loginSucceeded(const QString& login, const QString& role);
    void loginFailed(const QString& reason);

    void autoLoginResult(bool enabled, const QString& login, const QString& role);

    void usersLoaded(const QStringList& formattedUsers, const QString& defaultUserLogin);
    void userOperationError(const QString& message);
    void defaultUserUpdated(const QString& defaultUserLogin);
};

#endif // IUSERSPROVIDER_H
