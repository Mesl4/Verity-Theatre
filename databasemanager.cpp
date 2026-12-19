#include "databasemanager.h"
#include "domain.h"
#include <QDateTime>
#include <QMap>
#include <QPair>

namespace {
void logQueryError(const QSqlQuery &q)
{
    if (q.lastError().isValid())
        qDebug() << "Ошибка запроса:" << q.lastError().text();
}
} // namespace

#define DB_TABLE(name) "[OK].[dbo]." name

DatabaseManager::DatabaseManager(QObject *parent) : QObject(parent) {}

DatabaseManager::~DatabaseManager() {
    disconnect();
}

bool DatabaseManager::connectToDatabase() {
    m_db = QSqlDatabase::addDatabase("QODBC");

    const QString serverName = m_server;
    const QString dbName = m_dbName;
    QString connectionString = QString(
                                   "DRIVER={ODBC Driver 17 for SQL Server};"
                                   "SERVER=%1;"
                                   "DATABASE=%2;"
                                   "Trusted_Connection=yes;"
                                   ).arg(serverName, dbName);

    m_db.setDatabaseName(connectionString);

    if (!m_db.open()) {
        qDebug() << "Ошибка подключения к базе данных:" << m_db.lastError().text();
        return false;
    }

    qDebug() << "Успешное подключение к базе данных";
    return true;
}

void DatabaseManager::syncRequisiteStatuses()
{
    if (!m_db.isOpen()) return;

    m_db.transaction();

    // Есть связи с спектаклями — значит, реквизит используется
    QSqlQuery used;
    used.prepare("UPDATE " DB_TABLE("Реквизит") " SET Текущее_состояние = N'Используется' "
                 "WHERE Инвентарный_код IN "
                 "(SELECT DISTINCT Инвентарный_код FROM " DB_TABLE("Обеспечение_спектакля") ") "
                 "AND LTRIM(RTRIM(Текущее_состояние)) = N'свободен'");

    // Связей нет — свободен (но не трогаем «в ремонте» и «списан»)
    QSqlQuery free;
    free.prepare("UPDATE " DB_TABLE("Реквизит") " SET Текущее_состояние = N'свободен' "
                 "WHERE Инвентарный_код NOT IN "
                 "(SELECT DISTINCT Инвентарный_код FROM " DB_TABLE("Обеспечение_спектакля") ") "
                 "AND LTRIM(RTRIM(Текущее_состояние)) = N'Используется'");

    if (used.exec() && free.exec())
        m_db.commit();
    else {
        qDebug() << "Ошибка синхронизации статусов реквизита:"
                 << (used.lastError().isValid() ? used.lastError().text() : free.lastError().text());
        m_db.rollback();
    }
}

void DatabaseManager::disconnect() {
    if (m_db.isOpen()) {
        m_db.close();
        qDebug() << "База данных отключена.";
    }
}

QStringList DatabaseManager::getSpectaclesList() {
    QStringList list;
    if (!m_db.isOpen()) return list;

    QSqlQuery query("SELECT Название FROM " DB_TABLE("Спектакль") "");
    logQueryError(query);
    while (query.next()) {
        list.append(query.value(0).toString());
    }
    return list;
}

bool DatabaseManager::addShow(int spectacleId, const QString &date, const QString &time, const QString &hall)
{
    if (!m_db.isOpen()) {
        qDebug() << "Ошибка: База данных не открыта!";
        return false;
    }

    QSqlQuery query;
    query.prepare("INSERT INTO " DB_TABLE("Показ_спектакля") " (Код_спектакля, Дата, Время, Зал) "
                  "VALUES (:spectacleId, :date, :time, :hall)");

    query.bindValue(":spectacleId", spectacleId);
    query.bindValue(":date", date);
    query.bindValue(":time", time);
    query.bindValue(":hall", hall);

    if (!query.exec()) {
        qDebug() << "Ошибка добавления показа:" << query.lastError().text();
        setError(query.lastError());
        return false;
    }

    qDebug() << "Новый показ успешно добавлен в базу данных";
    return true;
}

bool DatabaseManager::deleteShow(int spectacleId, const QString &date, const QString &time)
{
    if (!m_db.isOpen()) return fail("Нет подключения к базе данных.");

    const QDateTime when(QDate::fromString(date, dom::DateFmt), QTime::fromString(time, dom::TimeFmt));
    if (!when.isValid()) return fail("Некорректная дата или время.");
    if (when <= QDateTime::currentDateTime())
        return fail("Удалять можно только будущие показы.");

    QSqlQuery q;
    q.prepare("DELETE FROM " DB_TABLE("Показ_спектакля") " "
              "WHERE Код_спектакля = :id AND Дата = CAST(:date AS date) "
              "AND Время = CAST(:time AS time)");
    q.bindValue(":id", spectacleId);
    q.bindValue(":date", date);
    q.bindValue(":time", time);
    return execInsert(q);
}

int DatabaseManager::getSpectacleIdByName(const QString &name) {
    if (!m_db.isOpen()) return -1;

    QSqlQuery query;
    query.prepare("SELECT Код_спектакля FROM " DB_TABLE("Спектакль") " WHERE LTRIM(RTRIM(Название)) = LTRIM(RTRIM(:name))");
    query.bindValue(":name", name);

    if (query.exec() && query.next()) {
        return query.value(0).toInt();
    }

    qDebug() << "Ошибка поиска ID по названию:" << query.lastError().text();
    return -1;
}

QVariantList DatabaseManager::getShowsList() {
    QVariantList list;
    if (!m_db.isOpen()) {
        qDebug() << "Ошибка: База данных не открыта!";
        return list;
    }

    QSqlQuery query("SELECT p.Код_спектакля, ISNULL(s.Название, 'Спектакль #' + CAST(p.Код_спектакля AS VARCHAR)), p.Дата, p.Время, p.Зал, p.Статус "
                    "FROM " DB_TABLE("Показ_спектакля") " p "
                    "LEFT JOIN " DB_TABLE("Спектакль") " s ON p.Код_спектакля = s.Код_спектакля");

    logQueryError(query);
    while (query.next()) {
        QVariantMap map;
        map["spectacleId"] = query.value(0).toInt();
        map["title"] = query.value(1).toString();
        map["date"] = query.value(2).toString();

        QString timeStr = query.value(3).toString();
        if (timeStr.length() > 5) {
            timeStr = timeStr.left(5);
        }
        map["time"] = timeStr;
        map["hall"] = query.value(4).toString();
        map["status"] = query.value(5).toString();

        list.append(map);
    }

    qDebug() << "Успешно загружено показов из БД:" << list.length();
    return list;
}

// Запрос для вкладки "Спектакли"
QVariantList DatabaseManager::getRepertoireList() {
    QVariantList list;
    if (!m_db.isOpen()) return list;

    QSqlQuery query("SELECT Код_спектакля, Название, Длительность, Возрастной_ценз, "
                    "Жанр, Режиссер_постановщик FROM " DB_TABLE("Спектакль") " ORDER BY Название");
    logQueryError(query);
    while (query.next()) {
        QVariantMap map;
        map["id"] = query.value(0).toInt();
        map["title"] = query.value(1).toString();
        map["duration"] = query.value(2).toInt();
        map["ageRating"] = query.value(3).toString() + "+"; // Добавляем плюсик к возрастному цензу (например, 12+)
        map["genre"] = query.value(4).toString();
        map["director"] = query.value(5).toString();
        list.append(map);
    }
    return list;
}

// Запрос для вкладки "Актеры"
QVariantList DatabaseManager::getActorsList() {
    QVariantList list;
    if (!m_db.isOpen()) return list;

    QSqlQuery query("SELECT Id_актера, ФИО, Дата_рождения, Амплуа, Звание, Номер_Телефона "
                    "FROM " DB_TABLE("Актер") " ORDER BY ФИО");
    logQueryError(query);
    while (query.next()) {
        QVariantMap map;
        map["id"] = query.value(0).toInt();
        map["name"] = query.value(1).toString();
        map["birthDate"] = query.value(2);
        map["role"] = query.value(3).toString();
        map["rank"] = query.value(4).toString();
        map["phone"] = query.value(5).toString();
        list.append(map);
    }
    return list;
}

// Запрос для вкладки "Реквизит" (поля: Текущее_состояние, Материальная_ценность)
QVariantList DatabaseManager::getRequisiteList() {
    QVariantList list;
    if (!m_db.isOpen()) return list;

    // Один запрос со списком спектаклей: раньше для каждой карточки делался отдельный SELECT
    QSqlQuery query("SELECT r.Наименование, r.Текущее_состояние, r.Материальная_ценность, "
                    "r.Инвентарный_код, "
                    "STUFF((SELECT N', ' + s.Название FROM " DB_TABLE("Обеспечение_спектакля") " o "
                    "JOIN " DB_TABLE("Спектакль") " s ON s.Код_спектакля = o.Код_спектакля "
                    "WHERE o.Инвентарный_код = r.Инвентарный_код "
                    "FOR XML PATH(N''), TYPE).value(N'.', N'NVARCHAR(MAX)'), 1, 2, N'') AS usage "
                    "FROM " DB_TABLE("Реквизит") " r");
    logQueryError(query);
    while (query.next()) {
        QVariantMap map;
        map["name"] = query.value(0).toString();
        map["status"] = query.value(1).toString();
        map["count"] = 1; // Так как в таблице инвентарный учет поштучно
        map["value"] = query.value(2).toDouble();
        map["code"] = query.value(3).toInt();
        map["usage"] = query.value(4).toString();
        list.append(map);
    }
    return list;
}

// ---------------------------------------------------------------------------
// Авторизация
// ---------------------------------------------------------------------------

bool DatabaseManager::authenticate(const QString &login, const QString &password, UserInfo &out)
{
    if (!m_db.isOpen()) return false;

    QSqlQuery query;
    query.prepare("SELECT u.Пароль, u.Роль, u.Id_актера, u.id_персонала, a.ФИО, p.ФИО "
                  "FROM " DB_TABLE("Пользователь") " u "
                  "LEFT JOIN " DB_TABLE("Актер") " a ON a.Id_актера = u.Id_актера "
                  "LEFT JOIN " DB_TABLE("Персонал") " p ON p.id_персонала = u.id_персонала "
                  "WHERE u.Логин = :login");
    query.bindValue(":login", login.trimmed());

    if (!query.exec()) {
        qDebug() << "Ошибка авторизации:" << query.lastError().text();
        return false;
    }
    if (!query.next()) return false;

    // Сравниваем в коде, чтобы пароль учитывал регистр независимо от настроек БД
    if (query.value(0).toString() != password) return false;

    const QString roleStr = query.value(1).toString().trimmed();

    UserInfo info;
    info.login = login.trimmed();

    if (roleStr == "admin") {
        info.role = Role::Admin;
        info.displayName = QStringLiteral("Администратор");
    } else if (roleStr == "actor" && !query.value(2).isNull()) {
        info.role = Role::Actor;
        info.actorId = query.value(2).toInt();
        info.displayName = query.value(4).toString();
    } else if (roleStr == "staff" && !query.value(3).isNull()) {
        info.role = Role::Staff;
        info.staffId = query.value(3).toInt();
        info.displayName = query.value(5).toString();
    } else {
        qDebug() << "Некорректная роль/привязка пользователя:" << roleStr;
        return false;
    }

    out = info;
    return true;
}

// Роли, назначенные конкретному актеру
QVariantList DatabaseManager::getMyAssignments(int actorId)
{
    QVariantList list;
    if (!m_db.isOpen()) return list;

    QSqlQuery query;
    query.prepare("SELECT s.Название, r.Название_роли, n.Тип_состава, n.Дата_утверждения "
                  "FROM " DB_TABLE("Назначение") " n "
                  "JOIN " DB_TABLE("Роль") " r ON r.Код_роли = n.Код_роли "
                  "JOIN " DB_TABLE("Спектакль") " s ON s.Код_спектакля = r.Код_спектакля "
                  "WHERE n.id_актера = :id "
                  "ORDER BY s.Название");
    query.bindValue(":id", actorId);
    if (!query.exec()) {
        qDebug() << "Ошибка загрузки ролей актера:" << query.lastError().text();
        return list;
    }
    logQueryError(query);
    while (query.next()) {
        QVariantMap map;
        map["spectacle"] = query.value(0).toString();
        map["role"] = query.value(1).toString();
        map["cast"] = query.value(2).toString();
        map["approved"] = query.value(3);
        list.append(map);
    }
    return list;
}

// Заявки на реквизит (staffId = -1 -> все, иначе только заявки этого сотрудника)
QVariantList DatabaseManager::getRequestsList(int staffId)
{
    QVariantList list;
    if (!m_db.isOpen()) return list;

    QString sql = "SELECT z.Номер_документа, r.Наименование, z.Дата_подачи, "
                  "z.Срок_возврата, z.Причина_Запроса, p.ФИО "
                  "FROM " DB_TABLE("Заявка") " z "
                  "LEFT JOIN " DB_TABLE("Реквизит") " r ON r.Инвентарный_код = z.Инвентарный_код "
                  "LEFT JOIN " DB_TABLE("Персонал") " p ON p.id_персонала = z.id_персонала ";
    if (staffId >= 0) sql += "WHERE z.id_персонала = :id ";
    sql += "ORDER BY z.Дата_подачи DESC";

    QSqlQuery query;
    query.prepare(sql);
    if (staffId >= 0) query.bindValue(":id", staffId);
    if (!query.exec()) {
        qDebug() << "Ошибка загрузки заявок:" << query.lastError().text();
        return list;
    }
    logQueryError(query);
    while (query.next()) {
        QVariantMap map;
        map["number"] = query.value(0).toString();
        map["item"] = query.value(1).toString();
        map["submitted"] = query.value(2);
        map["due"] = query.value(3);
        map["reason"] = query.value(4).toString();
        map["employee"] = query.value(5).toString();
        list.append(map);
    }
    return list;
}

// ---------------------------------------------------------------------------
// Бизнес-правила (зеркало триггеров БД)
// ---------------------------------------------------------------------------

// Достаем из ошибки ODBC только текст сообщения (то, что написано в RAISERROR)
void DatabaseManager::setError(const QSqlError &e)
{
    QString t = e.databaseText();
    if (t.isEmpty()) t = e.text();

    const QString tag = "[SQL Server]";
    const int i = t.indexOf(tag);
    if (i >= 0) t = t.mid(i + tag.size());
    const int j = t.indexOf("[Microsoft]");
    if (j >= 0) t = t.left(j);

    m_lastError = t.trimmed();
    if (m_lastError.isEmpty()) m_lastError = QStringLiteral("Неизвестная ошибка базы данных.");
}

// TRG_Check_Event_Date_Not_Past + TRG_Check_Hall_Schedule_Conflict.
// Возвращает текст ошибки или пустую строку, если показ можно добавлять.
QString DatabaseManager::validateShow(int spectacleId, const QString &date, const QString &time, const QString &hall)
{
    const QDateTime when(QDate::fromString(date, dom::DateFmt), QTime::fromString(time, dom::TimeFmt));
    if (!when.isValid())
        return QStringLiteral("Некорректная дата или время.");
    if (when < QDateTime::currentDateTime())
        return QStringLiteral("Дата и время проведения события не могут быть в прошлом.");

    if (!m_db.isOpen()) return QStringLiteral("Нет подключения к базе данных.");

    QSqlQuery q;
    q.prepare("SELECT COUNT(*) FROM " DB_TABLE("Показ_спектакля") " "
              "WHERE LTRIM(RTRIM(Зал)) = :hall AND Дата = CAST(:date AS date) "
              "AND Время = CAST(:time AS time) AND Код_спектакля <> :id");
    q.bindValue(":hall", hall.trimmed());
    q.bindValue(":date", date);
    q.bindValue(":time", time);
    q.bindValue(":id", spectacleId);
    if (q.exec() && q.next() && q.value(0).toInt() > 0)
        return QStringLiteral("Выбранный зал уже занят в это время!");

    return {};
}

// TRG_Check_Poka_Status_Sequence: читка -> репетиции -> готов к сдаче -> в репертуаре (только вперед, по одному шагу)
QString DatabaseManager::nextShowStatus(const QString &current)
{
    static const QStringList order = {dom::StatusReading, dom::StatusRehearsal, dom::StatusReady, dom::StatusRepertoire};
    const int i = order.indexOf(current.trimmed().toLower());
    if (i < 0 || i + 1 >= order.size()) return {};
    return order.at(i + 1);
}

bool DatabaseManager::setShowStatus(int spectacleId, const QString &date, const QString &time, const QString &newStatus)
{
    if (!m_db.isOpen()) return false;

    QSqlQuery q;
    q.prepare("UPDATE " DB_TABLE("Показ_спектакля") " SET Статус = :st "
              "WHERE Код_спектакля = :id AND Дата = CAST(:date AS date) AND Время = CAST(:time AS time)");
    q.bindValue(":st", newStatus);
    q.bindValue(":id", spectacleId);
    q.bindValue(":date", date);
    q.bindValue(":time", time);
    if (!q.exec()) {
        qDebug() << "Ошибка смены статуса показа:" << q.lastError().text();
        setError(q.lastError());
        return false;
    }
    return true;
}

// TRG_Prevent_Actor_Deletion
bool DatabaseManager::hasActorAssignments(int actorId)
{
    if (!m_db.isOpen()) return false;
    QSqlQuery q;
    q.prepare("SELECT COUNT(*) FROM " DB_TABLE("Назначение") " WHERE id_актера = :id");
    q.bindValue(":id", actorId);
    return q.exec() && q.next() && q.value(0).toInt() > 0;
}

bool DatabaseManager::deleteActor(int actorId)
{
    if (!m_db.isOpen()) return false;

    if (hasActorAssignments(actorId)) {
        m_lastError = QStringLiteral("Невозможно удалить актера, так как он назначен на роли/спектакли.");
        return false;
    }

    m_db.transaction();

    // Учетная запись актера (если есть) ссылается на Актер, ее нужно убрать первой
    QSqlQuery u;
    u.prepare("DELETE FROM " DB_TABLE("Пользователь") " WHERE Id_актера = :id");
    u.bindValue(":id", actorId);
    u.exec();   // если таблицы нет или записи нет - не страшно

    QSqlQuery q;
    q.prepare("DELETE FROM " DB_TABLE("Актер") " WHERE Id_актера = :id");
    q.bindValue(":id", actorId);
    if (!q.exec()) {
        qDebug() << "Ошибка удаления актера:" << q.lastError().text();
        setError(q.lastError());
        m_db.rollback();
        return false;
    }
    return m_db.commit();
}

// ---------------------------------------------------------------------------
// Добавление записей + проверка правил БД
// ---------------------------------------------------------------------------

namespace {
QVariant nullIfEmpty(const QString &s)
{
    return s.trimmed().isEmpty() ? QVariant(QMetaType::fromType<QString>()) : QVariant(s.trimmed());
}
}

bool DatabaseManager::fail(const QString &message)
{
    m_lastError = message;
    return false;
}

bool DatabaseManager::execInsert(QSqlQuery &q)
{
    if (q.exec()) return true;
    qDebug() << "Ошибка записи в БД:" << q.lastError().text();
    setError(q.lastError());
    return false;
}

// В таблицах нет IDENTITY, поэтому следующий номер берем как MAX + 1
int DatabaseManager::nextId(const QString &table, const QString &column)
{
    QSqlQuery q(QString("SELECT ISNULL(MAX(%1), 0) + 1 FROM " DB_TABLE("%2") "").arg(column, table));
    return q.next() ? q.value(0).toInt() : 1;
}

bool DatabaseManager::exists(const QString &sql, const QVariantMap &params)
{
    QSqlQuery q;
    q.prepare(sql);
    for (auto it = params.begin(); it != params.end(); ++it)
        q.bindValue(":" + it.key(), it.value());
    return q.exec() && q.next() && q.value(0).toInt() > 0;
}

// CK_Spectacle_Duration (30..200), возрастной ценз из {0,6,12,16,18}, уникальное название
bool DatabaseManager::addSpectacle(const QString &title, const QString &genre, const QString &director,
                                   int ageRating, int duration)
{
    if (!m_db.isOpen()) return fail("Нет подключения к базе данных.");
    if (title.trimmed().isEmpty() || genre.trimmed().isEmpty() || director.trimmed().isEmpty())
        return fail("Заполните название, жанр и режиссера-постановщика.");
    if (duration < 30 || duration > 200)
        return fail("Длительность спектакля должна быть от 30 до 200 минут.");
    if (!QList<int>({0, 6, 12, 16, 18}).contains(ageRating))
        return fail("Возрастной ценз может быть 0, 6, 12, 16 или 18.");
    if (exists("SELECT COUNT(*) FROM " DB_TABLE("Спектакль") " WHERE LTRIM(RTRIM(Название)) = :t",
               {{"t", title.trimmed()}}))
        return fail("Спектакль с таким названием уже существует.");

    QSqlQuery q;
    q.prepare("INSERT INTO " DB_TABLE("Спектакль") " "
              "(Код_спектакля, Название, Жанр, Режиссер_постановщик, Возрастной_ценз, Длительность) "
              "VALUES (:id, :t, :g, :d, :a, :l)");
    q.bindValue(":id", nextId("Спектакль", "Код_спектакля"));
    q.bindValue(":t", title.trimmed());
    q.bindValue(":g", genre.trimmed());
    q.bindValue(":d", director.trimmed());
    q.bindValue(":a", ageRating);
    q.bindValue(":l", duration);
    return execInsert(q);
}

// CK_Actor_Age (>= 18 лет), уникальный номер телефона
bool DatabaseManager::addActor(const QString &name, const QDate &birthDate, const QString &role,
                               const QString &rank, qlonglong phone)
{
    if (!m_db.isOpen()) return fail("Нет подключения к базе данных.");
    if (name.trimmed().isEmpty()) return fail("Введите ФИО актера.");
    if (!birthDate.isValid() || birthDate > QDate::currentDate().addYears(-18))
        return fail("Актеру должно быть не менее 18 лет.");
    if (phone <= 0) return fail("Введите номер телефона (только цифры).");
    if (exists("SELECT COUNT(*) FROM " DB_TABLE("Актер") " WHERE Номер_Телефона = :p", {{"p", phone}}))
        return fail("Актер с таким номером телефона уже есть.");

    QSqlQuery q;
    q.prepare("INSERT INTO " DB_TABLE("Актер") " (Id_актера, ФИО, Дата_рождения, Амплуа, Звание, Номер_Телефона) "
              "VALUES (:id, :n, :b, :r, :k, :p)");
    q.bindValue(":id", nextId("Актер", "Id_актера"));
    q.bindValue(":n", name.trimmed());
    q.bindValue(":b", birthDate.toString(dom::DateFmt));
    q.bindValue(":r", nullIfEmpty(role));
    q.bindValue(":k", nullIfEmpty(rank));
    q.bindValue(":p", phone);
    return execInsert(q);
}

// CK_Requisit_Value (> 0) и допустимые состояния
bool DatabaseManager::addRequisite(const QString &name, const QString &description, const QString &state, int value)
{
    if (!m_db.isOpen()) return fail("Нет подключения к базе данных.");
    if (name.trimmed().isEmpty()) return fail("Введите наименование реквизита.");
    if (value <= 0) return fail("Материальная ценность должна быть больше нуля.");
    if (!QStringList({dom::StateFree, dom::StateUsed, dom::StateRepair, dom::StateWrittenOff}).contains(state))
        return fail("Недопустимое состояние реквизита.");

    QSqlQuery q;
    q.prepare("INSERT INTO " DB_TABLE("Реквизит") " "
              "(Инвентарный_код, Наименование, Описание, Текущее_состояние, Материальная_ценность) "
              "VALUES (:id, :n, :d, :s, :v)");
    q.bindValue(":id", nextId("Реквизит", "Инвентарный_код"));
    q.bindValue(":n", name.trimmed());
    q.bindValue(":d", nullIfEmpty(description));
    q.bindValue(":s", state);
    q.bindValue(":v", value);
    return execInsert(q);
}

// Срок возврата > даты подачи; TRG_Check_Requisite_Status_In_Request; права на заявку проверяет триггер
bool DatabaseManager::addRequest(int staffId, int requisiteCode, const QString &reason, const QDate &dueDate)
{
    if (!m_db.isOpen()) return fail("Нет подключения к базе данных.");
    if (staffId < 0) return fail("Заявку может оформить только сотрудник театра.");
    if (reason.trimmed().isEmpty()) return fail("Укажите причину запроса.");

    const QDate today = QDate::currentDate();
    if (!dueDate.isValid() || dueDate <= today)
        return fail("Срок возврата должен быть позже даты подачи заявки.");

    QSqlQuery st;
    st.prepare("SELECT Текущее_состояние FROM " DB_TABLE("Реквизит") " WHERE Инвентарный_код = :c");
    st.bindValue(":c", requisiteCode);
    if (!st.exec() || !st.next()) return fail("Реквизит не найден.");
    if (QStringList({dom::StateWrittenOff, dom::StateRepair, dom::StateUsed}).contains(st.value(0).toString().trimmed()))
        return fail("Нельзя включить в заявку реквизит со статусом «списан», «в ремонте» или «Используется».");

    QSqlQuery q;
    q.prepare("INSERT INTO " DB_TABLE("Заявка") " "
              "(Номер_документа, id_персонала, Инвентарный_код, Дата_подачи, Причина_Запроса, Срок_возврата) "
              "VALUES (:n, :s, :c, :d, :r, :due)");
    q.bindValue(":n", nextId("Заявка", "Номер_документа"));
    q.bindValue(":s", staffId);
    q.bindValue(":c", requisiteCode);
    q.bindValue(":d", today.toString(dom::DateFmt));
    q.bindValue(":r", reason.trimmed());
    q.bindValue(":due", dueDate.toString(dom::DateFmt));
    return execInsert(q);
}

QVariantList DatabaseManager::getRoleChoices()
{
    QVariantList list;
    if (!m_db.isOpen()) return list;

    QSqlQuery q("SELECT r.Код_роли, s.Название, r.Название_роли "
                "FROM " DB_TABLE("Роль") " r "
                "JOIN " DB_TABLE("Спектакль") " s ON s.Код_спектакля = r.Код_спектакля "
                "ORDER BY s.Название, r.Название_роли");
    logQueryError(q);
    while (q.next()) {
        QVariantMap m;
        m["id"] = q.value(0).toInt();
        m["spectacle"] = q.value(1).toString();
        m["role"] = q.value(2).toString();
        list.append(m);
    }
    return list;
}

// Тип состава, дата утверждения раньше сегодняшней, одна роль - один раз,
// TRG_Check_Actor_Schedule_Overlap (в исправленном виде)
bool DatabaseManager::assignRole(int actorId, int roleId, const QString &castType, const QDate &approved)
{
    if (!m_db.isOpen()) return fail("Нет подключения к базе данных.");
    if (castType != dom::CastMain && castType != dom::CastReserve)
        return fail("Тип состава должен быть «Основной» или «Запасной».");
    if (!approved.isValid() || approved >= QDate::currentDate())
        return fail("Дата утверждения должна быть раньше сегодняшней даты.");

    if (exists("SELECT COUNT(*) FROM " DB_TABLE("Назначение") " WHERE id_актера = :a AND Код_роли = :r",
               {{"a", actorId}, {"r", roleId}}))
        return fail("Этот актер уже назначен на выбранную роль.");

    if (exists("SELECT COUNT(*) FROM " DB_TABLE("Роль") " rn "
               "JOIN " DB_TABLE("Показ_спектакля") " pn ON pn.Код_спектакля = rn.Код_спектакля "
               "JOIN " DB_TABLE("Назначение") " o ON o.id_актера = :a AND o.Код_роли <> rn.Код_роли "
               "JOIN " DB_TABLE("Роль") " ro ON ro.Код_роли = o.Код_роли "
               "JOIN " DB_TABLE("Показ_спектакля") " po ON po.Код_спектакля = ro.Код_спектакля "
               "WHERE rn.Код_роли = :r AND rn.Код_спектакля <> ro.Код_спектакля "
               "AND pn.Дата = po.Дата AND pn.Время = po.Время",
               {{"a", actorId}, {"r", roleId}}))
        return fail("Один и тот же актер не может быть назначен на разные спектакли (показы), "
                    "если их время проведения пересекается!");

    QSqlQuery q;
    q.prepare("INSERT INTO " DB_TABLE("Назначение") " (id_актера, Код_роли, Тип_состава, Дата_утверждения) "
              "VALUES (:a, :r, :t, :d)");
    q.bindValue(":a", actorId);
    q.bindValue(":r", roleId);
    q.bindValue(":t", castType);
    q.bindValue(":d", approved.toString(dom::DateFmt));
    return execInsert(q);
}

// ---------------------------------------------------------------------------
// Команда, залы, пользователи
// ---------------------------------------------------------------------------

// Администрация = сотрудники отдела «Администрация», технический персонал = все остальные отделы
QVariantList DatabaseManager::getPersonnel(int mode)
{
    QVariantList list;
    if (!m_db.isOpen()) return list;

    QString sql = "SELECT id_персонала, ФИО, Должность, Отдел, Рабочий_телефон FROM " DB_TABLE("Персонал") " ";
    if (mode == 1) sql += "WHERE LTRIM(RTRIM(ISNULL(Отдел, N''))) = N'Администрация' ";
    if (mode == 2) sql += "WHERE LTRIM(RTRIM(ISNULL(Отдел, N''))) <> N'Администрация' ";
    sql += "ORDER BY Отдел, ФИО";

    QSqlQuery q(sql);
    logQueryError(q);
    while (q.next()) {
        QVariantMap m;
        m["id"] = q.value(0).toInt();
        m["name"] = q.value(1).toString();
        m["position"] = q.value(2).toString();
        m["department"] = q.value(3).toString();
        m["phone"] = q.value(4).toString();
        list.append(m);
    }
    if (q.lastError().isValid())
        qDebug() << "Ошибка загрузки персонала:" << q.lastError().text();
    return list;
}

// Сводка по залам: всего показов, предстоящие и ближайший показ
QVariantList DatabaseManager::getHallsOverview()
{
    QVariantList list;
    if (!m_db.isOpen()) return list;

    QStringList names = {dom::CastMain, "Камерный", "Колонный"};
    QMap<QString, QPair<int, int>> counts;   // зал -> (всего, предстоящих)

    QSqlQuery q("SELECT LTRIM(RTRIM(Зал)), COUNT(*), "
                "SUM(CASE WHEN Дата >= CAST(GETDATE() AS date) THEN 1 ELSE 0 END) "
                "FROM " DB_TABLE("Показ_спектакля") " GROUP BY LTRIM(RTRIM(Зал))");
    logQueryError(q);
    while (q.next()) {
        const QString name = q.value(0).toString();
        counts[name] = {q.value(1).toInt(), q.value(2).toInt()};
        if (!names.contains(name)) names.append(name);
    }

    for (const QString &name : names) {
        QVariantMap m;
        m["name"] = name;
        m["total"] = counts.value(name).first;
        m["upcoming"] = counts.value(name).second;

        QSqlQuery n;
        n.prepare("SELECT TOP 1 s.Название, p.Дата, p.Время "
                  "FROM " DB_TABLE("Показ_спектакля") " p "
                  "JOIN " DB_TABLE("Спектакль") " s ON s.Код_спектакля = p.Код_спектакля "
                  "WHERE LTRIM(RTRIM(p.Зал)) = :h "
                  "AND CAST(p.Дата AS datetime) + CAST(p.Время AS datetime) >= GETDATE() "
                  "ORDER BY p.Дата, p.Время");
        n.bindValue(":h", name);
        if (n.exec() && n.next()) {
            m["nextTitle"] = n.value(0).toString();
            m["nextDate"] = n.value(1);
            m["nextTime"] = n.value(2).toString().left(5);
        }
        list.append(m);
    }
    return list;
}

QVariantList DatabaseManager::getUsersList()
{
    QVariantList list;
    if (!m_db.isOpen()) return list;

    QSqlQuery q("SELECT u.id_пользователя, u.Логин, u.Роль, ISNULL(a.ФИО, ISNULL(p.ФИО, N'')) "
                "FROM " DB_TABLE("Пользователь") " u "
                "LEFT JOIN " DB_TABLE("Актер") " a ON a.Id_актера = u.Id_актера "
                "LEFT JOIN " DB_TABLE("Персонал") " p ON p.id_персонала = u.id_персонала "
                "ORDER BY u.Роль, u.Логин");
    logQueryError(q);
    while (q.next()) {
        QVariantMap m;
        m["id"] = q.value(0).toInt();
        m["login"] = q.value(1).toString();
        m["role"] = q.value(2).toString().trimmed();
        m["name"] = q.value(3).toString();
        list.append(m);
    }
    return list;
}

bool DatabaseManager::changeOwnPassword(const QString &login, const QString &oldPassword, const QString &newPassword)
{
    if (!m_db.isOpen()) return fail("Нет подключения к базе данных.");
    if (newPassword.size() < 4) return fail("Новый пароль должен содержать не менее 4 символов.");
    if (newPassword.size() > 50) return fail("Пароль не может быть длиннее 50 символов.");

    QSqlQuery q;
    q.prepare("SELECT Пароль FROM " DB_TABLE("Пользователь") " WHERE Логин = :l");
    q.bindValue(":l", login);
    if (!q.exec() || !q.next() || q.value(0).toString() != oldPassword)
        return fail("Текущий пароль указан неверно.");

    QSqlQuery u;
    u.prepare("UPDATE " DB_TABLE("Пользователь") " SET Пароль = :p WHERE Логин = :l");
    u.bindValue(":p", newPassword);
    u.bindValue(":l", login);
    return execInsert(u);
}

bool DatabaseManager::resetPassword(int userId, const QString &newPassword)
{
    if (!m_db.isOpen()) return fail("Нет подключения к базе данных.");
    if (newPassword.size() < 4) return fail("Пароль должен содержать не менее 4 символов.");
    if (newPassword.size() > 50) return fail("Пароль не может быть длиннее 50 символов.");

    QSqlQuery u;
    u.prepare("UPDATE " DB_TABLE("Пользователь") " SET Пароль = :p WHERE id_пользователя = :id");
    u.bindValue(":p", newPassword);
    u.bindValue(":id", userId);
    return execInsert(u);
}

// Роль admin ни к кому не привязана, actor -> Актер, staff -> Персонал
bool DatabaseManager::addUser(const QString &login, const QString &password, const QString &role, int linkId)
{
    if (!m_db.isOpen()) return fail("Нет подключения к базе данных.");
    const QString l = login.trimmed();
    if (l.isEmpty() || l.size() > 50) return fail("Введите логин (до 50 символов).");
    if (password.size() < 4) return fail("Пароль должен содержать не менее 4 символов.");
    if (password.size() > 50) return fail("Пароль не может быть длиннее 50 символов.");
    if (!QStringList({"admin", "actor", "staff"}).contains(role)) return fail("Недопустимая роль.");
    if (role != "admin" && linkId < 0) return fail("Выберите сотрудника, к которому привязана учетная запись.");
    if (exists("SELECT COUNT(*) FROM " DB_TABLE("Пользователь") " WHERE Логин = :l", {{"l", l}}))
        return fail("Пользователь с таким логином уже существует.");

    const QVariant nullInt = QVariant(QMetaType::fromType<int>());

    QSqlQuery q;
    q.prepare("INSERT INTO " DB_TABLE("Пользователь") " (Логин, Пароль, Роль, Id_актера, id_персонала) "
              "VALUES (:l, :p, :r, :a, :s)");
    q.bindValue(":l", l);
    q.bindValue(":p", password);
    q.bindValue(":r", role);
    q.bindValue(":a", role == "actor" ? QVariant(linkId) : nullInt);
    q.bindValue(":s", role == "staff" ? QVariant(linkId) : nullInt);
    return execInsert(q);
}

bool DatabaseManager::deleteUser(int userId, const QString &currentLogin)
{
    if (!m_db.isOpen()) return fail("Нет подключения к базе данных.");

    QSqlQuery q;
    q.prepare("SELECT Логин, Роль FROM " DB_TABLE("Пользователь") " WHERE id_пользователя = :id");
    q.bindValue(":id", userId);
    if (!q.exec() || !q.next()) return fail("Пользователь не найден.");

    if (q.value(0).toString() == currentLogin)
        return fail("Нельзя удалить собственную учетную запись.");
    if (q.value(1).toString().trimmed() == "admin"
        && !exists("SELECT COUNT(*) FROM " DB_TABLE("Пользователь") " WHERE Роль = N'admin' AND id_пользователя <> :id",
                   {{"id", userId}}))
        return fail("Нельзя удалить последнего администратора.");

    QSqlQuery d;
    d.prepare("DELETE FROM " DB_TABLE("Пользователь") " WHERE id_пользователя = :id");
    d.bindValue(":id", userId);
    return execInsert(d);
}

// ---------------------------------------------------------------------------
// Карточка спектакля: роли с назначенными актёрами и закреплённый реквизит
// ---------------------------------------------------------------------------

QVariantList DatabaseManager::getSpectacleRoles(int spectacleId)
{
    QVariantList list;
    if (!m_db.isOpen()) return list;

    QSqlQuery q;
    q.prepare("SELECT r.Код_роли, ISNULL(n.id_актера, 0), r.Название_роли, n.Тип_состава, "
              "ISNULL(a.ФИО, N'не назначен'), n.Дата_утверждения "
              "FROM " DB_TABLE("Роль") " r "
              "LEFT JOIN " DB_TABLE("Назначение") " n ON n.Код_роли = r.Код_роли "
              "LEFT JOIN " DB_TABLE("Актер") " a ON a.Id_актера = n.id_актера "
              "WHERE r.Код_спектакля = :id "
              "ORDER BY r.Название_роли, n.Тип_состава");
    q.bindValue(":id", spectacleId);
    if (!q.exec()) {
        qDebug() << "Ошибка загрузки ролей спектакля:" << q.lastError().text();
        return list;
    }
    logQueryError(q);
    while (q.next()) {
        QVariantMap m;
        m["roleId"] = q.value(0).toInt();
        m["actorId"] = q.value(1).toInt();
        m["role"] = q.value(2).toString();
        m["cast"] = q.value(3).toString();
        m["actor"] = q.value(4).toString();
        m["approved"] = q.value(5);
        list.append(m);
    }
    return list;
}

QVariantList DatabaseManager::getSpectacleRequisite(int spectacleId)
{
    QVariantList list;
    if (!m_db.isOpen()) return list;

    QSqlQuery q;
    q.prepare("SELECT r.Инвентарный_код, r.Наименование, r.Текущее_состояние, "
              "o.Количество_единиц, o.Место_расположения_на_сцене, r.Материальная_ценность "
              "FROM " DB_TABLE("Обеспечение_спектакля") " o "
              "JOIN " DB_TABLE("Реквизит") " r ON r.Инвентарный_код = o.Инвентарный_код "
              "WHERE o.Код_спектакля = :id ORDER BY r.Наименование");
    q.bindValue(":id", spectacleId);
    if (!q.exec()) {
        qDebug() << "Ошибка загрузки обеспечения спектакля:" << q.lastError().text();
        return list;
    }
    logQueryError(q);
    while (q.next()) {
        QVariantMap m;
        m["code"] = q.value(0).toInt();
        m["name"] = q.value(1).toString();
        m["status"] = q.value(2).toString();
        m["count"] = q.value(3).toInt();
        m["place"] = q.value(4).toString();
        m["value"] = q.value(5).toDouble();
        list.append(m);
    }
    return list;
}

QVariantList DatabaseManager::getSpectacleRoleChoices(int spectacleId)
{
    QVariantList list;
    if (!m_db.isOpen()) return list;

    QSqlQuery q;
    q.prepare("SELECT Код_роли, Название_роли FROM " DB_TABLE("Роль") " "
              "WHERE Код_спектакля = :id ORDER BY Название_роли");
    q.bindValue(":id", spectacleId);
    if (!q.exec()) {
        qDebug() << "Ошибка загрузки ролей спектакля:" << q.lastError().text();
        return list;
    }
    logQueryError(q);
    while (q.next()) {
        QVariantMap m;
        m["id"] = q.value(0).toInt();
        m["role"] = q.value(1).toString();
        list.append(m);
    }
    return list;
}

bool DatabaseManager::addSpectacleRole(int spectacleId, const QString &name, const QString &roleType)
{
    if (!m_db.isOpen()) return fail("Нет подключения к базе данных.");
    if (name.trimmed().isEmpty()) return fail("Введите название роли.");
    if (roleType != dom::RoleTypeMain && roleType != dom::RoleTypeDouble)
        return fail("Тип роли должен быть «Основная» или «Дублер».");
    if (exists("SELECT COUNT(*) FROM " DB_TABLE("Роль") " "
               "WHERE Код_спектакля = :s AND LTRIM(RTRIM(Название_роли)) = :n",
               {{"s", spectacleId}, {"n", name.trimmed()}}))
        return fail("Роль с таким названием уже есть у этого спектакля.");

    QSqlQuery q;
    q.prepare("INSERT INTO " DB_TABLE("Роль") " "
              "(Код_роли, Название_роли, Код_спектакля, Тип_роли) "
              "VALUES (:id, :n, :s, :t)");
    q.bindValue(":id", nextId("Роль", "Код_роли"));
    q.bindValue(":n", name.trimmed());
    q.bindValue(":s", spectacleId);
    q.bindValue(":t", roleType);
    return execInsert(q);
}

bool DatabaseManager::unassignRole(int actorId, int roleId)
{
    if (!m_db.isOpen()) return fail("Нет подключения к базе данных.");

    QSqlQuery q;
    q.prepare("DELETE FROM " DB_TABLE("Назначение") " WHERE id_актера = :a AND Код_роли = :r");
    q.bindValue(":a", actorId);
    q.bindValue(":r", roleId);
    return execInsert(q);
}

bool DatabaseManager::linkRequisite(int spectacleId, int requisiteCode, int count, const QString &place)
{
    if (!m_db.isOpen()) return fail("Нет подключения к базе данных.");
    if (count <= 0) return fail("Количество должно быть больше нуля.");

    QSqlQuery st;
    st.prepare("SELECT Текущее_состояние FROM " DB_TABLE("Реквизит") " WHERE Инвентарный_код = :c");
    st.bindValue(":c", requisiteCode);
    if (!st.exec() || !st.next()) return fail("Реквизит не найден.");
    if (st.value(0).toString().trimmed() != dom::StateFree)
        return fail("Привязывать можно только реквизит в статусе «свободен».");
    if (exists("SELECT COUNT(*) FROM " DB_TABLE("Обеспечение_спектакля") " "
               "WHERE Код_спектакля = :s AND Инвентарный_код = :c",
               {{"s", spectacleId}, {"c", requisiteCode}}))
        return fail("Этот реквизит уже привязан к спектаклю.");

    m_db.transaction();
    QSqlQuery in;
    in.prepare("INSERT INTO " DB_TABLE("Обеспечение_спектакля") " "
               "(Код_спектакля, Инвентарный_код, Количество_единиц, Место_расположения_на_сцене) "
               "VALUES (:s, :c, :n, :p)");
    in.bindValue(":s", spectacleId);
    in.bindValue(":c", requisiteCode);
    in.bindValue(":n", count);
    in.bindValue(":p", nullIfEmpty(place));
    bool ok = false;
    if (in.exec()) {
        QSqlQuery up;
        up.prepare("UPDATE " DB_TABLE("Реквизит") " SET Текущее_состояние = N'Используется' "
                   "WHERE Инвентарный_код = :c AND LTRIM(RTRIM(Текущее_состояние)) = N'свободен'");
        up.bindValue(":c", requisiteCode);
        ok = up.exec();
        if (!ok) setError(up.lastError());
    } else {
        setError(in.lastError());
    }
    if (!ok) {
        m_db.rollback();
        return false;
    }
    return m_db.commit();
}

bool DatabaseManager::unlinkRequisite(int spectacleId, int requisiteCode)
{
    if (!m_db.isOpen()) return fail("Нет подключения к базе данных.");

    m_db.transaction();
    QSqlQuery del;
    del.prepare("DELETE FROM " DB_TABLE("Обеспечение_спектакля") " "
                "WHERE Код_спектакля = :s AND Инвентарный_код = :c");
    del.bindValue(":s", spectacleId);
    del.bindValue(":c", requisiteCode);
    bool ok = false;
    if (del.exec()) {
        QSqlQuery rest;
        rest.prepare("SELECT COUNT(*) FROM " DB_TABLE("Обеспечение_спектакля") " "
                     "WHERE Инвентарный_код = :c");
        rest.bindValue(":c", requisiteCode);
        int used = 0;
        if (rest.exec() && rest.next()) {
            used = rest.value(0).toInt();
            ok = true;
        } else {
            setError(rest.lastError());
        }
        if (ok && used == 0) {
            QSqlQuery up;
            up.prepare("UPDATE " DB_TABLE("Реквизит") " SET Текущее_состояние = N'свободен' "
                       "WHERE Инвентарный_код = :c "
                       "AND LTRIM(RTRIM(Текущее_состояние)) = N'Используется'");
            up.bindValue(":c", requisiteCode);
            ok = up.exec();
            if (!ok) setError(up.lastError());
        }
    } else {
        setError(del.lastError());
    }
    if (!ok) {
        m_db.rollback();
        return false;
    }
    return m_db.commit();
}

// ---------------------------------------------------------------------------
// Изменение и удаление
// ---------------------------------------------------------------------------

bool DatabaseManager::updateSpectacle(int spectacleId, const QString &title, const QString &genre,
                                      const QString &director, int ageRating, int duration)
{
    if (!m_db.isOpen()) return fail("Нет подключения к базе данных.");
    if (title.trimmed().isEmpty() || genre.trimmed().isEmpty() || director.trimmed().isEmpty())
        return fail("Заполните название, жанр и режиссера-постановщика.");
    if (duration < 30 || duration > 200)
        return fail("Длительность спектакля должна быть от 30 до 200 минут.");
    if (!QList<int>({0, 6, 12, 16, 18}).contains(ageRating))
        return fail("Возрастной ценз может быть 0, 6, 12, 16 или 18.");
    if (exists("SELECT COUNT(*) FROM " DB_TABLE("Спектакль") " "
               "WHERE LTRIM(RTRIM(Название)) = :t AND Код_спектакля <> :id",
               {{"t", title.trimmed()}, {"id", spectacleId}}))
        return fail("Спектакль с таким названием уже существует.");

    QSqlQuery q;
    q.prepare("UPDATE " DB_TABLE("Спектакль") " SET Название = :t, Жанр = :g, "
              "Режиссер_постановщик = :d, Возрастной_ценз = :a, Длительность = :l "
              "WHERE Код_спектакля = :id");
    q.bindValue(":t", title.trimmed());
    q.bindValue(":g", genre.trimmed());
    q.bindValue(":d", director.trimmed());
    q.bindValue(":a", ageRating);
    q.bindValue(":l", duration);
    q.bindValue(":id", spectacleId);
    return execInsert(q);
}

bool DatabaseManager::updateActor(int actorId, const QString &name, const QDate &birthDate,
                                  const QString &role, const QString &rank, qlonglong phone)
{
    if (!m_db.isOpen()) return fail("Нет подключения к базе данных.");
    if (name.trimmed().isEmpty()) return fail("Введите ФИО актера.");
    if (!birthDate.isValid() || birthDate > QDate::currentDate().addYears(-18))
        return fail("Актеру должно быть не менее 18 лет.");
    if (phone <= 0) return fail("Введите номер телефона (только цифры).");
    if (exists("SELECT COUNT(*) FROM " DB_TABLE("Актер") " "
               "WHERE Номер_Телефона = :p AND Id_актера <> :id",
               {{"p", phone}, {"id", actorId}}))
        return fail("Актер с таким номером телефона уже есть.");

    QSqlQuery q;
    q.prepare("UPDATE " DB_TABLE("Актер") " SET ФИО = :n, Дата_рождения = :b, Амплуа = :r, "
              "Звание = :k, Номер_Телефона = :p WHERE Id_актера = :id");
    q.bindValue(":n", name.trimmed());
    q.bindValue(":b", birthDate.toString(dom::DateFmt));
    q.bindValue(":r", nullIfEmpty(role));
    q.bindValue(":k", nullIfEmpty(rank));
    q.bindValue(":p", phone);
    q.bindValue(":id", actorId);
    return execInsert(q);
}

bool DatabaseManager::deleteSpectacle(int spectacleId)
{
    if (!m_db.isOpen()) return fail("Нет подключения к базе данных.");

    // Удалять можно только спектакль, у которого нет показов в прошлом
    QSqlQuery past;
    past.prepare("SELECT COUNT(*) FROM " DB_TABLE("Показ_спектакля") " "
                 "WHERE Код_спектакля = :id "
                 "AND CAST(Дата AS datetime) + CAST(Время AS datetime) < GETDATE()");
    past.bindValue(":id", spectacleId);
    if (!past.exec() || !past.next()) {
        setError(past.lastError());
        return false;
    }
    if (past.value(0).toInt() > 0)
        return fail("Нельзя удалить спектакль: у него есть показы в прошлом.");

    m_db.transaction();
    auto execDelete = [this](const QString &sql, int id) -> bool {
        QSqlQuery q;
        q.prepare(sql);
        q.bindValue(":id", id);
        if (q.exec()) return true;
        qDebug() << "Ошибка удаления:" << q.lastError().text();
        setError(q.lastError());
        return false;
    };

    // Порядок важен: сначала зависимые записи, потом сам спектакль
    const bool ok =
        execDelete("DELETE FROM " DB_TABLE("Назначение") " WHERE Код_роли IN "
                   "(SELECT Код_роли FROM " DB_TABLE("Роль") " WHERE Код_спектакля = :id)", spectacleId) &&
        execDelete("DELETE FROM " DB_TABLE("Роль") " WHERE Код_спектакля = :id", spectacleId) &&
        execDelete("DELETE FROM " DB_TABLE("Обеспечение_спектакля") " WHERE Код_спектакля = :id", spectacleId) &&
        execDelete("DELETE FROM " DB_TABLE("Показ_спектакля") " WHERE Код_спектакля = :id", spectacleId) &&
        execDelete("DELETE FROM " DB_TABLE("Спектакль") " WHERE Код_спектакля = :id", spectacleId);

    if (!ok) {
        m_db.rollback();
        return false;
    }
    return m_db.commit();
}

// Сотрудники, от имени которых можно оформить заявку (правило TRG_Check_Director_Request):
// режиссер-постановщик или сотрудник технического персонала с учетной записью
QVariantList DatabaseManager::getRequestAuthors()
{
    QVariantList list;
    if (!m_db.isOpen()) return list;

    QSqlQuery q("SELECT p.id_персонала, p.ФИО, p.Должность FROM " DB_TABLE("Персонал") " p "
                "WHERE LTRIM(RTRIM(p.Должность)) = N'Режиссер-постановщик' "
                "OR EXISTS (SELECT 1 FROM " DB_TABLE("Пользователь") " u "
                "           WHERE u.id_персонала = p.id_персонала AND u.Роль = N'staff') "
                "ORDER BY p.ФИО");
    logQueryError(q);
    while (q.next()) {
        QVariantMap m;
        m["id"] = q.value(0).toInt();
        m["name"] = q.value(1).toString();
        m["position"] = q.value(2).toString();
        list.append(m);
    }
    return list;
}
