#include "mainwindow.h"
#include "databasemanager.h"
#include "formdialog.h"
#include "spectacledetaildialog.h"

#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QDialog>
#include <QLineEdit>
#include <QMessageBox>
#include <QRegularExpressionValidator>
#include <QSpinBox>
#include <QVariantList>
#include <QVariantMap>

// ---------------------------------------------------------------------------
// Формы добавления (все проверки правил БД выполняет DatabaseManager)
// ---------------------------------------------------------------------------

void MainWindow::openAddUser()
{
    if (!m_user.isAdmin()) return;

    FormDialog dlg(tr("Новый пользователь"), this);
    auto *login = dlg.addLine(tr("Логин"));
    auto *pass = dlg.addLine(tr("Пароль (не менее 4 символов)"));
    pass->setEchoMode(QLineEdit::Password);
    auto *role = dlg.addCombo(tr("Роль"));
    role->addItem(tr("Администрация"), "admin");
    role->addItem(tr("Актер"), "actor");
    role->addItem(tr("Технический персонал"), "staff");
    auto *link = dlg.addCombo(tr("Привязка к сотруднику"));

    // Список для привязки зависит от роли
    auto fillLink = [this, role, link] {
        link->clear();
        const QString r = role->currentData().toString();
        if (r == "actor") {
            for (const QVariant &v : m_db->getActorsList()) {
                const QVariantMap a = v.toMap();
                link->addItem(a["name"].toString(), a["id"].toInt());
            }
        } else if (r == "staff") {
            for (const QVariant &v : m_db->getPersonnel(0)) {
                const QVariantMap p = v.toMap();
                link->addItem(tr("%1 — %2").arg(p["name"].toString(), p["position"].toString()), p["id"].toInt());
            }
        } else {
            link->addItem(tr("— не требуется —"), -1);
        }
        link->setEnabled(r != "admin");
    };
    connect(role, &QComboBox::currentIndexChanged, &dlg, fillLink);
    fillLink();

    dlg.setSubmit([&]() -> QString {
        const int linkId = link->currentData().isValid() ? link->currentData().toInt() : -1;
        return m_db->addUser(login->text(), pass->text(), role->currentData().toString(), linkId)
                   ? QString() : m_db->lastErrorMessage();
    });

    if (dlg.exec() == QDialog::Accepted)
        refreshSettings();
}

void MainWindow::openAddSpectacle()
{
    if (!m_user.isAdmin()) return;

    FormDialog dlg(tr("Новый спектакль"), this);
    auto *title = dlg.addLine(tr("Название"));
    auto *genre = dlg.addLine(tr("Жанр"));
    auto *director = dlg.addLine(tr("Режиссер-постановщик"));
    auto *age = dlg.addCombo(tr("Возрастной ценз"), {"0+", "6+", "12+", "16+", "18+"});
    auto *duration = dlg.addSpin(tr("Длительность, минут (30–200)"), 30, 200, 90);

    dlg.setSubmit([&]() -> QString {
        const int ageValue = age->currentText().chopped(1).toInt();
        return m_db->addSpectacle(title->text(), genre->text(), director->text(), ageValue, duration->value())
                   ? QString() : m_db->lastErrorMessage();
    });

    if (dlg.exec() == QDialog::Accepted)
        refreshSpectacles();
}

void MainWindow::openAddActor()
{
    if (!m_user.isAdmin()) return;

    const QDate latest = QDate::currentDate().addYears(-18);

    FormDialog dlg(tr("Новый актер"), this);
    auto *name = dlg.addLine(tr("ФИО"));
    auto *birth = dlg.addDate(tr("Дата рождения (не моложе 18 лет)"), latest, QDate(1930, 1, 1), latest);
    auto *role = dlg.addLine(tr("Амплуа (необязательно)"));
    auto *rank = dlg.addLine(tr("Звание (необязательно)"));
    auto *phone = dlg.addLine(tr("Номер телефона"), "79001234567");
    phone->setValidator(new QRegularExpressionValidator(QRegularExpression("\\d{0,15}"), phone));

    dlg.setSubmit([&]() -> QString {
        return m_db->addActor(name->text(), birth->date(), role->text(), rank->text(), phone->text().toLongLong())
                   ? QString() : m_db->lastErrorMessage();
    });

    if (dlg.exec() == QDialog::Accepted)
        refreshActors();
}

void MainWindow::openAddRequisite()
{
    if (!m_user.canAddRequisite()) return;

    FormDialog dlg(tr("Новый реквизит"), this);
    auto *name = dlg.addLine(tr("Наименование"));
    auto *desc = dlg.addLine(tr("Описание (необязательно)"));
    auto *state = dlg.addCombo(tr("Текущее состояние"), {"свободен", "Используется", "в ремонте", "списан"});
    auto *value = dlg.addSpin(tr("Материальная ценность (больше 0)"), 1, 100000000, 1000);

    dlg.setSubmit([&]() -> QString {
        return m_db->addRequisite(name->text(), desc->text(), state->currentText(), value->value())
                   ? QString() : m_db->lastErrorMessage();
    });

    if (dlg.exec() == QDialog::Accepted)
        refreshRequisite();
}

void MainWindow::openCreateRequest()
{
    if (!m_user.canCreateRequest()) return;

    // В заявку можно включить только реквизит со статусом «свободен»
    const QVariantList items = m_db->getRequisiteList();

    FormDialog dlg(tr("Новая заявка на реквизит"), this);

    // Администратор оформляет заявку от имени подходящего сотрудника
    QComboBox *author = nullptr;
    if (m_user.isAdmin()) {
        const QVariantList authors = m_db->getRequestAuthors();
        if (authors.isEmpty()) {
            QMessageBox::information(this, tr("Новая заявка"),
                                     tr("Нет сотрудников, которые могут оформлять заявки "
                                        "(режиссер-постановщик или технический персонал с учетной записью)."));
            return;
        }
        author = dlg.addCombo(tr("Заявку оформляет"));
        for (const QVariant &v : authors) {
            const QVariantMap a = v.toMap();
            author->addItem(tr("%1 — %2").arg(a["name"].toString(), a["position"].toString()), a["id"].toInt());
        }
    }
    auto *item = dlg.addCombo(tr("Реквизит (доступен только «свободен»)"));
    for (const QVariant &v : items) {
        const QVariantMap r = v.toMap();
        if (r["status"].toString().trimmed() == "свободен")
            item->addItem(tr("%1  (№ %2)").arg(r["name"].toString()).arg(r["code"].toInt()), r["code"].toInt());
    }
    if (item->count() == 0) {
        QMessageBox::information(this, tr("Новая заявка"), tr("Сейчас нет свободного реквизита для заявки."));
        return;
    }

    auto *reason = dlg.addLine(tr("Причина запроса"));
    const QDate tomorrow = QDate::currentDate().addDays(1);
    auto *due = dlg.addDate(tr("Срок возврата (позже сегодняшней даты)"),
                            QDate::currentDate().addDays(7), tomorrow, QDate::currentDate().addYears(2));

    dlg.setSubmit([&]() -> QString {
        return m_db->addRequest(author ? author->currentData().toInt() : m_user.staffId,
                              item->currentData().toInt(), reason->text(), due->date())
                   ? QString() : m_db->lastErrorMessage();
    });

    if (dlg.exec() == QDialog::Accepted) {
        refreshRequests();
        refreshRequisite();
    }
}

void MainWindow::openAssignRole(int actorId, const QString &actorName)
{
    if (!m_user.isAdmin()) return;

    const QVariantList roles = m_db->getRoleChoices();
    if (roles.isEmpty()) {
        QMessageBox::information(this, tr("Назначение роли"), tr("В базе нет ролей для назначения."));
        return;
    }

    FormDialog dlg(tr("Назначить роль: %1").arg(actorName), this);
    auto *role = dlg.addCombo(tr("Роль"));
    for (const QVariant &v : roles) {
        const QVariantMap r = v.toMap();
        role->addItem(tr("%1 — %2").arg(r["spectacle"].toString(), r["role"].toString()), r["id"].toInt());
    }
    auto *cast = dlg.addCombo(tr("Тип состава"), {"Основной", "Запасной"});
    const QDate yesterday = QDate::currentDate().addDays(-1);
    auto *approved = dlg.addDate(tr("Дата утверждения (раньше сегодняшней)"), yesterday,
                                 QDate::currentDate().addYears(-5), yesterday);

    dlg.setSubmit([&]() -> QString {
        return m_db->assignRole(actorId, role->currentData().toInt(), cast->currentText(), approved->date())
                   ? QString() : m_db->lastErrorMessage();
    });

    dlg.exec();
}

// ---------------------------------------------------------------------------
// Изменение данных и карточка спектакля
// ---------------------------------------------------------------------------

void MainWindow::openEditSpectacle(int spectacleId, const QString &title)
{
    if (!m_user.isAdmin()) return;

    QVariantMap current;
    for (const QVariant &v : m_db->getRepertoireList()) {
        const QVariantMap m = v.toMap();
        if (m["id"].toInt() == spectacleId) { current = m; break; }
    }
    if (current.isEmpty()) {
        QMessageBox::warning(this, tr("Ошибка"), tr("Спектакль не найден в базе данных."));
        return;
    }

    FormDialog dlg(tr("Изменить спектакль: %1").arg(title), this);
    auto *fTitle = dlg.addLine(tr("Название"));
    fTitle->setText(current["title"].toString());
    auto *genre = dlg.addLine(tr("Жанр"));
    genre->setText(current["genre"].toString());
    auto *director = dlg.addLine(tr("Режиссер-постановщик"));
    director->setText(current["director"].toString());
    auto *age = dlg.addCombo(tr("Возрастной ценз"), {"0+", "6+", "12+", "16+", "18+"});
    const int ageIndex = age->findText(current["ageRating"].toString());
    if (ageIndex >= 0) age->setCurrentIndex(ageIndex);
    auto *duration = dlg.addSpin(tr("Длительность, минут (30–200)"), 30, 200, 90);
    duration->setValue(current["duration"].toInt());

    dlg.setSubmit([&]() -> QString {
        return m_db->updateSpectacle(spectacleId, fTitle->text(), genre->text(), director->text(),
                                     age->currentText().chopped(1).toInt(), duration->value())
                   ? QString() : m_db->lastErrorMessage();
    });

    if (dlg.exec() == QDialog::Accepted) {
        refreshSpectacles();
        refreshSchedule();
    }
}

void MainWindow::openEditActor(int actorId, const QString &name)
{
    if (!m_user.isAdmin()) return;

    QVariantMap current;
    for (const QVariant &v : m_db->getActorsList()) {
        const QVariantMap a = v.toMap();
        if (a["id"].toInt() == actorId) { current = a; break; }
    }
    if (current.isEmpty()) {
        QMessageBox::warning(this, tr("Ошибка"), tr("Актер не найден в базе данных."));
        return;
    }

    const QDate latest = QDate::currentDate().addYears(-18);
    QDate birth = current.value("birthDate").toDate();
    if (!birth.isValid())
        birth = QDate::fromString(current.value("birthDate").toString(), "yyyy-MM-dd");
    if (!birth.isValid() || birth > latest) birth = latest;

    FormDialog dlg(tr("Изменить данные актера: %1").arg(name), this);
    auto *fName = dlg.addLine(tr("ФИО"));
    fName->setText(name);
    auto *birthEdit = dlg.addDate(tr("Дата рождения (не моложе 18 лет)"),
                                   birth, QDate(1930, 1, 1), latest);
    auto *role = dlg.addLine(tr("Амплуа (необязательно)"));
    role->setText(current["role"].toString());
    auto *rank = dlg.addLine(tr("Звание (необязательно)"));
    rank->setText(current["rank"].toString());
    auto *phone = dlg.addLine(tr("Номер телефона"), "79001234567");
    phone->setText(current["phone"].toString());
    phone->setValidator(new QRegularExpressionValidator(QRegularExpression("\\d{0,15}"), phone));

    dlg.setSubmit([&]() -> QString {
        return m_db->updateActor(actorId, fName->text(), birthEdit->date(), role->text(),
                                 rank->text(), phone->text().toLongLong())
                   ? QString() : m_db->lastErrorMessage();
    });

    if (dlg.exec() == QDialog::Accepted)
        refreshActors();
}

void MainWindow::openSpectacleDetail(int spectacleId, const QString &title)
{
    SpectacleDetailDialog dlg(spectacleId, title, m_db, m_user.canEditSchedule(), this);
    dlg.exec();
}
