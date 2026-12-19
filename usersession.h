#ifndef USERSESSION_H
#define USERSESSION_H

#include <QString>

enum class Role { Admin, Actor, Staff };

// Номера совпадают с индексами страниц в QStackedWidget
enum class Page { Schedule = 0, Spectacles, Actors, Requisite, MyRoles, Requests,
                  Administration, TechStaff, Halls, Settings, Afisha };

struct UserInfo
{
    Role role = Role::Admin;
    QString login;
    QString displayName;
    int actorId = -1;   // для актера: Актер.Id_актера
    int staffId = -1;   // для техперсонала: Персонал.id_персонала

    // Матрица прав: какие разделы доступны роли
    bool canOpen(Page p) const
    {
        switch (role) {
        case Role::Admin:
            return p != Page::MyRoles;                       // всё, кроме личной страницы актера
        case Role::Actor:
            return p == Page::Schedule || p == Page::Spectacles || p == Page::MyRoles
                   || p == Page::Settings || p == Page::Afisha;
        case Role::Staff:
            return p == Page::Requisite || p == Page::Requests || p == Page::Settings
                   || p == Page::Afisha;
        }
        return false;
    }

    bool isAdmin() const { return role == Role::Admin; }
    bool canEditSchedule() const { return role == Role::Admin; }
    bool canAddRequisite() const { return role == Role::Admin || role == Role::Staff; }
    bool canCreateRequest() const { return role == Role::Admin || role == Role::Staff; }
    bool seesAllRequests() const { return role == Role::Admin; }

    QString roleTitle() const
    {
        switch (role) {
        case Role::Admin: return QStringLiteral("Администрация");
        case Role::Actor: return QStringLiteral("Актер");
        case Role::Staff: return QStringLiteral("Технический персонал");
        }
        return {};
    }
};

#endif // USERSESSION_H
