#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QObject>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QDebug>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>
#include <QDate>
#include "usersession.h"

class DatabaseManager : public QObject
{
    Q_OBJECT
public:
    explicit DatabaseManager(QObject *parent = nullptr);
    ~DatabaseManager();

    bool connectToDatabase();
    void disconnect();
    void syncRequisiteStatuses();   // привести «свободен»/«Используется» в соответствие со связями

    // Расписание и показы
    QStringList getSpectaclesList();
    bool addShow(int spectacleId, const QString &date, const QString &time, const QString &hall);
    bool deleteShow(int spectacleId, const QString &date, const QString &time);  // только будущие показы
    int getSpectacleIdByName(const QString &name);
    QVariantList getShowsList();

    // Вкладки (Спектакли, Актеры, Реквизит)
    QVariantList getRepertoireList();
    QVariantList getActorsList();
    QVariantList getRequisiteList();
    QVariantList getRequisiteUsage(int requisiteCode);   // в каких спектаклях используется

    // Карточка спектакля: роли с назначенными актёрами и закреплённый реквизит
    QVariantList getSpectacleRoles(int spectacleId);
    QVariantList getSpectacleRoleChoices(int spectacleId);   // только роли этого спектакля
    bool addSpectacleRole(int spectacleId, const QString &name, const QString &roleType);
    QVariantList getSpectacleRequisite(int spectacleId);
    bool unassignRole(int actorId, int roleId);
    bool linkRequisite(int spectacleId, int requisiteCode, int count, const QString &place);
    bool unlinkRequisite(int spectacleId, int requisiteCode);

    // Авторизация и данные для ролей
    bool authenticate(const QString &login, const QString &password, UserInfo &out);
    QVariantList getMyAssignments(int actorId);          // роли конкретного актера
    QVariantList getRequestsList(int staffId = -1);      // заявки; -1 = все

    // Бизнес-правила (дублируют триггеры БД, чтобы показать понятное сообщение до обращения к базе)
    QString validateShow(int spectacleId, const QString &date, const QString &time, const QString &hall);
    bool setShowStatus(int spectacleId, const QString &date, const QString &time, const QString &newStatus);
    static QString nextShowStatus(const QString &current);   // "" если дальше переходить некуда
    bool hasActorAssignments(int actorId);
    bool deleteActor(int actorId);

    // Добавление записей. Каждый метод проверяет правила (CHECK-ограничения и триггеры БД)
    // и при нарушении возвращает false, а текст причины доступен через lastErrorMessage().
    bool addSpectacle(const QString &title, const QString &genre, const QString &director,
                      int ageRating, int duration);
    bool addActor(const QString &name, const QDate &birthDate, const QString &role,
                  const QString &rank, qlonglong phone);
    bool addRequisite(const QString &name, const QString &description, const QString &state, int value);
    QVariantList getRequestAuthors();                    // кто вправе оформлять заявки (для администратора)
    bool addRequest(int staffId, int requisiteCode, const QString &reason, const QDate &dueDate);
    QVariantList getRoleChoices();                       // роли всех спектаклей для назначения
    bool assignRole(int actorId, int roleId, const QString &castType, const QDate &approved);

    // Изменение и удаление (удаление спектакля — только если все показы в будущем)
    bool updateSpectacle(int spectacleId, const QString &title, const QString &genre,
                         const QString &director, int ageRating, int duration);
    bool updateActor(int actorId, const QString &name, const QDate &birthDate,
                     const QString &role, const QString &rank, qlonglong phone);
    bool deleteSpectacle(int spectacleId);

    // Команда, залы, пользователи
    QVariantList getPersonnel(int mode = 0);             // 0 - все, 1 - администрация, 2 - технический персонал
    QVariantList getHallsOverview();
    QVariantList getUsersList();
    bool changeOwnPassword(const QString &login, const QString &oldPassword, const QString &newPassword);
    bool resetPassword(int userId, const QString &newPassword);
    bool addUser(const QString &login, const QString &password, const QString &role, int linkId);
    bool deleteUser(int userId, const QString &currentLogin);

    QString serverName() const { return m_server; }
    QString databaseName() const { return m_dbName; }
    bool isConnected() const { return m_db.isOpen(); }

    // Текст последней ошибки БД (в том числе сообщение из RAISERROR триггера)
    QString lastErrorMessage() const { return m_lastError; }

private:
    void setError(const QSqlError &e);
    bool fail(const QString &message);                   // запомнить текст ошибки и вернуть false
    bool execInsert(QSqlQuery &q);
    int nextId(const QString &table, const QString &column);
    bool exists(const QString &sql, const QVariantMap &params);
    QSqlDatabase m_db;
    QString m_lastError;
    QString m_server = "Aether";
    QString m_dbName = "OK";
};

#endif // DATABASEMANAGER_H
