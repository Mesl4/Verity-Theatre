#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QDate>
#include <QHash>
#include <QVariantList>
#include <QVariantMap>
#include <QList>
#include <QPair>
#include <QString>
#include "usersession.h"

class DatabaseManager;
class QVBoxLayout;
class QStackedWidget;
class QButtonGroup;
class QScrollArea;
class QPushButton;
class QLabel;
class QLineEdit;
class QComboBox;
class QFrame;
class QEvent;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    MainWindow(DatabaseManager *db, const UserInfo &user, QWidget *parent = nullptr);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

signals:
    void logoutRequested();

private slots:
    void onTabChanged(int index);
    void openAddEventDialog();
    void openAddSpectacle();
    void openAddActor();
    void openAddRequisite();
    void openCreateRequest();
    void openAddUser();

private:
    // Построение интерфейса
    QWidget *buildSidebar();
    QWidget *buildSchedulePage();
    QWidget *buildListPage(const QString &title, QVBoxLayout *&listLayout, QPushButton *action = nullptr,
                           const QString &searchPlaceholder = QString(),
                           const QList<QPair<QString, int>> &searchFields = {});
    QScrollArea *makeScrollArea(QVBoxLayout *&listLayout);
    void applyListSearch(QVBoxLayout *layout);

    // Фабрики карточек: каждая знает, как выглядит одна запись и какие поля в ней искать
    QWidget *makeSpectacleCard(const QVariantMap &m);
    QWidget *makeActorCard(const QVariantMap &m);
    QWidget *makeRequisiteCard(const QVariantMap &m);
    QWidget *makeRoleCard(const QVariantMap &m);
    QWidget *makeRequestCard(const QVariantMap &m);
    QWidget *makePersonnelCard(const QVariantMap &m);
    QWidget *makeHallCard(const QVariantMap &m);
    QWidget *makeAfishaCard(const QVariantMap &show);
    QFrame *makeScheduleDayCard(const QVariantMap &show);
    QFrame *makeScheduleGridCard(const QVariantMap &show);
    void attachStatusMenu(QFrame *card, const QVariantMap &show);

    using CardFactory = QWidget *(MainWindow::*)(const QVariantMap &);
    void fillCardList(QVBoxLayout *layout, const QVariantList &items, CardFactory factory,
                      const QString &emptyText);

    struct ListSearch {
        QLineEdit *field;
        QComboBox *filter;
        QLabel *summary;
        QList<int> fields;   // поле для каждого пункта комбобокса
    };
    QHash<QVBoxLayout *, ListSearch> m_listSearches;

    // Загрузка данных из БД
    void refreshSchedule();
    void refreshAfisha();
    void refreshSpectacles();
    void refreshActors();
    void refreshRequisite();
    void refreshMyRoles();
    void refreshRequests();
    void refreshPage(Page page);
    void refreshAdministration();
    void refreshTechStaff();
    void refreshHalls();
    void refreshSettings();
    void shiftPeriod(int direction);
    void openAssignRole(int actorId, const QString &actorName);
    void openEditSpectacle(int spectacleId, const QString &title);
    void openEditActor(int actorId, const QString &name);
    void openSpectacleDetail(int spectacleId, const QString &title);

    static void clearLayout(QLayout *layout);
    static void addEmptyHint(QVBoxLayout *layout, const QString &text);

    // Режимы расписания (кнопки «Неделя» и «День» в меню имеют id вне диапазона Page)
    enum class ScheduleMode { Month, Week, Day };
    static constexpr int kWeekMode = 100;
    static constexpr int kDayMode = 101;
    ScheduleMode m_scheduleMode = ScheduleMode::Month;
    QDate m_scheduleDate = QDate::currentDate();
    QLabel *m_periodLabel = nullptr;
    QWidget *m_hallHeader = nullptr;

    DatabaseManager *m_db;
    UserInfo m_user;
    QStackedWidget *m_stack = nullptr;
    QButtonGroup *m_tabs = nullptr;

    QVBoxLayout *m_scheduleLayout = nullptr;
    QVBoxLayout *m_spectaclesLayout = nullptr;
    QVBoxLayout *m_actorsLayout = nullptr;
    QVBoxLayout *m_requisiteLayout = nullptr;
    QVBoxLayout *m_myRolesLayout = nullptr;
    QVBoxLayout *m_requestsLayout = nullptr;
    QVBoxLayout *m_administrationLayout = nullptr;
    QVBoxLayout *m_techStaffLayout = nullptr;
    QVBoxLayout *m_hallsLayout = nullptr;
    QVBoxLayout *m_settingsLayout = nullptr;
    QVBoxLayout *m_afishaLayout = nullptr;
};

#endif // MAINWINDOW_H
