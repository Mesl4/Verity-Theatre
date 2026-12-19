#include "mainwindow.h"
#include "uihelpers.h"
#include "databasemanager.h"
#include "formdialog.h"

#include <QAction>
#include <algorithm>
#include <QDate>
#include <QDateTime>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QVariantMap>

// ---------------------------------------------------------------------------
// Общий помощник: очистить список, создать карточки, показать подсказку и
// применить текущий поисковый запрос.
// ---------------------------------------------------------------------------

void MainWindow::fillCardList(QVBoxLayout *layout, const QVariantList &items,
                              CardFactory factory, const QString &emptyText)
{
    clearLayout(layout);
    for (const QVariant &v : items)
        layout->addWidget((this->*factory)(v.toMap()));

    if (items.isEmpty())
        addEmptyHint(layout, emptyText);
    layout->addStretch();
    applyListSearch(layout);
}

// ---------------------------------------------------------------------------
// Расписание
// ---------------------------------------------------------------------------

void MainWindow::attachStatusMenu(QFrame *card, const QVariantMap &show)
{
    if (!m_user.canEditSchedule()) return;
    card->setContextMenuPolicy(Qt::CustomContextMenu);
    card->setToolTip(tr("Нажмите, чтобы открыть карточку спектакля. Правая кнопка — сменить стадию подготовки"));
    connect(card, &QWidget::customContextMenuRequested, this, [this, card, show](const QPoint &pos) {
        const QString cur = show["status"].toString().trimmed();
        const QString next = DatabaseManager::nextShowStatus(cur);

        QMenu menu;
        QAction *act = menu.addAction(next.isEmpty()
                                          ? tr("Стадия «%1» — дальше переходить некуда").arg(cur)
                                          : tr("Перевести в «%1»").arg(next));
        act->setEnabled(!next.isEmpty());
        if (menu.exec(card->mapToGlobal(pos)) != act) return;

        if (!m_db->setShowStatus(show["spectacleId"].toInt(), show["date"].toString(),
                                 show["time"].toString(), next))
            QMessageBox::warning(this, tr("Ошибка"), m_db->lastErrorMessage());
        else
            refreshSchedule();
    });
}

QFrame *MainWindow::makeScheduleDayCard(const QVariantMap &show)
{
    const QString hall = show["hall"].toString().trimmed();
    const QString st = show["status"].toString().trimmed();
    const QDateTime when(QDate::fromString(show["date"].toString(), "yyyy-MM-dd"),
                         QTime::fromString(show["time"].toString(), "HH:mm"));
    const bool future = when.isValid() && when > QDateTime::currentDateTime();

    auto *card = makeCard(58);
    card->setProperty("spectacleId", show["spectacleId"].toInt());
    card->setProperty("spectacleTitle", show["title"].toString());
    card->installEventFilter(this);
    card->setToolTip(tr("Левая кнопка — карточка спектакля. Правая кнопка — сменить стадию подготовки"));

    // Надписи прозрачны для мыши — клик доходит до карточки
    auto label = [](const QString &text, const QString &css) {
        auto *l = makeLabel(text, css);
        l->setAttribute(Qt::WA_TransparentForMouseEvents);
        return l;
    };

    auto *row = new QHBoxLayout(card);
    row->setContentsMargins(16, 8, 16, 8);
    row->setSpacing(16);

    auto *time = label(show["time"].toString(),
                       "font-size: 15px; font-weight: bold; color: #1d4ed8; border: none;");
    time->setFixedWidth(60);
    row->addWidget(time);

    row->addWidget(label(show["title"].toString(),
                         "font-size: 14px; font-weight: bold; color: #1e293b; border: none;"), 1);

    if (!st.isEmpty())
        row->addWidget(label(st, "font-size: 12px; color: #64748b; border: none;"));

    const HallStyle *hs = hallStyleFor(hall);
    row->addWidget(label(hall,
                         QString("background: %1; border: 1px solid %2; border-radius: 6px;"
                                 "padding: 3px 10px; font-size: 12px; font-weight: bold; color: %3;")
                             .arg(hs ? hs->bg : "#f1f5f9", hs ? hs->border : "#e2e8f0",
                                  hs ? hs->title : "#334155")));

    if (m_user.canEditSchedule() && future) {
        auto *del = new QPushButton(tr("Удалить"));
        del->setCursor(Qt::PointingHandCursor);
        del->setStyleSheet("QPushButton { border: 1px solid #fecaca; border-radius: 6px; padding: 4px 10px;"
                           "              color: #dc2626; background: #ffffff; }"
                           "QPushButton:hover { background: #fef2f2; }");
        connect(del, &QPushButton::clicked, this, [this, show] {
            if (QMessageBox::question(this, tr("Удаление показа"),
                                      tr("Удалить показ «%1» (%2, %3)?")
                                          .arg(show["title"].toString(), show["date"].toString(),
                                               show["time"].toString())) != QMessageBox::Yes)
                return;
            if (!m_db->deleteShow(show["spectacleId"].toInt(), show["date"].toString(),
                                  show["time"].toString()))
                QMessageBox::warning(this, tr("Ошибка"), m_db->lastErrorMessage());
            else
                refreshSchedule();
        });
        row->addWidget(del);
    }
    return card;
}

QFrame *MainWindow::makeScheduleGridCard(const QVariantMap &show)
{
    const QString hall = show["hall"].toString().trimmed();
    const QString st = show["status"].toString().trimmed();
    const QDateTime when(QDate::fromString(show["date"].toString(), "yyyy-MM-dd"),
                         QTime::fromString(show["time"].toString(), "HH:mm"));
    const bool future = when.isValid() && when > QDateTime::currentDateTime();

    auto *card = makeCard(54);
    card->setProperty("spectacleId", show["spectacleId"].toInt());
    card->setProperty("spectacleTitle", show["title"].toString());
    card->installEventFilter(this);
    card->setToolTip(tr("Левая кнопка — карточка спектакля. Правая кнопка — сменить стадию подготовки"));

    auto label = [](const QString &text, const QString &css) {
        auto *l = makeLabel(text, css);
        l->setAttribute(Qt::WA_TransparentForMouseEvents);
        return l;
    };

    // Строка = дата, три колонки по залам
    auto *row = new QHBoxLayout(card);
    row->setContentsMargins(6, 6, 6, 6);
    row->setSpacing(12);

    auto *date = label(show["date"].toString(),
                       "font-size: 11px; font-weight: bold; color: #dc2626; border: none;");
    date->setFixedWidth(60);
    date->setAlignment(Qt::AlignCenter);
    row->addWidget(date);

    for (const HallStyle &hs : halls()) {
        auto *cell = new QFrame;
        cell->setObjectName("cell");
        cell->setAttribute(Qt::WA_TransparentForMouseEvents);

        if (hall == hs.name) {
            cell->setStyleSheet(QString("QFrame#cell { background: %1; border: 1px solid %2; border-radius: 6px; }")
                                    .arg(hs.bg, hs.border));
            auto *cl = new QVBoxLayout(cell);
            cl->setContentsMargins(10, 0, 0, 0);
            cl->setSpacing(1);
            cl->addWidget(label(show["title"].toString(),
                                QString("font-size: 12px; font-weight: bold; color: %1; border: none;")
                                    .arg(hs.title)));
            cl->addWidget(label(st.isEmpty() ? show["time"].toString()
                                             : show["time"].toString() + " · " + st,
                                QString("font-size: 10px; color: %1; border: none;").arg(hs.time)));
        } else {
            cell->setStyleSheet("QFrame#cell { background: #f8fafc; border: none; border-radius: 6px; }");
        }
        row->addWidget(cell, 1);
    }

    if (m_user.canEditSchedule() && future) {
        auto *del = new QPushButton(tr("Удалить"));
        del->setCursor(Qt::PointingHandCursor);
        del->setStyleSheet("QPushButton { border: 1px solid #fecaca; border-radius: 6px; padding: 4px 10px;"
                           "              color: #dc2626; background: #ffffff; }"
                           "QPushButton:hover { background: #fef2f2; }");
        connect(del, &QPushButton::clicked, this, [this, show] {
            if (QMessageBox::question(this, tr("Удаление показа"),
                                      tr("Удалить показ «%1» (%2, %3)?")
                                          .arg(show["title"].toString(), show["date"].toString(),
                                               show["time"].toString())) != QMessageBox::Yes)
                return;
            if (!m_db->deleteShow(show["spectacleId"].toInt(), show["date"].toString(),
                                  show["time"].toString()))
                QMessageBox::warning(this, tr("Ошибка"), m_db->lastErrorMessage());
            else
                refreshSchedule();
        });
        row->addWidget(del);
    }
    return card;
}

void MainWindow::refreshSchedule()
{
    clearLayout(m_scheduleLayout);

    // Границы выбранного периода и подпись над списком
    const QDate d = m_scheduleDate;
    QDate from, to;
    QString title;
    switch (m_scheduleMode) {
    case ScheduleMode::Month:
        from = QDate(d.year(), d.month(), 1);
        to = from.addMonths(1).addDays(-1);
        title = QString("%1 %2").arg(monthNom(d.month())).arg(d.year());
        break;
    case ScheduleMode::Week:
        from = d.addDays(1 - d.dayOfWeek());   // понедельник
        to = from.addDays(6);
        title = QString("%1 %2 – %3 %4 %5").arg(from.day()).arg(monthGen(from.month()))
                    .arg(to.day()).arg(monthGen(to.month())).arg(to.year());
        break;
    case ScheduleMode::Day:
        from = to = d;
        title = QString("%1 %2 %3").arg(d.day()).arg(monthGen(d.month())).arg(d.year());
        break;
    }
    m_periodLabel->setText(title);
    m_hallHeader->setVisible(m_scheduleMode != ScheduleMode::Day);

    // Показы выбранного периода, по порядку даты и времени
    QList<QVariantMap> shows;
    for (const QVariant &v : m_db->getShowsList()) {
        const QVariantMap show = v.toMap();
        const QDate day = QDate::fromString(show["date"].toString(), "yyyy-MM-dd");
        if (day.isValid() && day >= from && day <= to)
            shows.append(show);
    }
    std::sort(shows.begin(), shows.end(), [](const QVariantMap &a, const QVariantMap &b) {
        return a["date"].toString() + a["time"].toString() < b["date"].toString() + b["time"].toString();
    });

    for (const QVariantMap &show : shows) {
        QFrame *card = m_scheduleMode == ScheduleMode::Day
                     ? makeScheduleDayCard(show) : makeScheduleGridCard(show);
        attachStatusMenu(card, show);   // правая кнопка: смена стадии (только администратор)
        m_scheduleLayout->addWidget(card);
    }

    if (shows.isEmpty())
        addEmptyHint(m_scheduleLayout, tr("На выбранный период событий нет."));

    m_scheduleLayout->addStretch();
}

// ---------------------------------------------------------------------------
// Афиша: только будущие показы со статусом «в репертуаре»
// ---------------------------------------------------------------------------

QWidget *MainWindow::makeAfishaCard(const QVariantMap &show)
{
    auto *card = makeCard(60);
    auto *row = new QHBoxLayout(card);
    row->setContentsMargins(16, 10, 16, 10);
    row->setSpacing(16);

    row->addWidget(makeLabel(QString("%1 · %2").arg(show["date"].toString(), show["time"].toString()),
                             "font-size: 13px; font-weight: bold; color: #dc2626; border: none;"));
    row->addWidget(makeLabel(show["title"].toString(),
                             "font-size: 14px; font-weight: bold; color: #1e293b; border: none;"), 1);

    const QString hall = show["hall"].toString().trimmed();
    const HallStyle *hs = hallStyleFor(hall);
    row->addWidget(makeLabel(hall,
                             QString("background: %1; border: 1px solid %2; border-radius: 6px;"
                                     "padding: 3px 10px; font-size: 12px; font-weight: bold; color: %3;")
                                 .arg(hs ? hs->bg : "#f1f5f9", hs ? hs->border : "#e2e8f0",
                                      hs ? hs->title : "#334155")));

    if (m_user.isAdmin()) {
        auto *del = new QPushButton(tr("Удалить"));
        del->setCursor(Qt::PointingHandCursor);
        del->setStyleSheet("QPushButton { border: 1px solid #fecaca; border-radius: 6px; padding: 4px 10px;"
                           "              color: #dc2626; background: #ffffff; }"
                           "QPushButton:hover { background: #fef2f2; }");
        connect(del, &QPushButton::clicked, this, [this, show] {
            if (QMessageBox::question(this, tr("Удаление из афиши"),
                                      tr("Убрать из афиши показ «%1» (%2, %3)?")
                                          .arg(show["title"].toString(), show["date"].toString(),
                                               show["time"].toString())) != QMessageBox::Yes)
                return;
            if (!m_db->deleteShow(show["spectacleId"].toInt(), show["date"].toString(),
                                  show["time"].toString()))
                QMessageBox::warning(this, tr("Ошибка"), m_db->lastErrorMessage());
            else {
                refreshAfisha();
                refreshSchedule();
            }
        });
        row->addWidget(del);
    }
    return card;
}

void MainWindow::refreshAfisha()
{
    clearLayout(m_afishaLayout);

    QList<QVariantMap> shows;
    const QDateTime now = QDateTime::currentDateTime();
    for (const QVariant &v : m_db->getShowsList()) {
        const QVariantMap show = v.toMap();
        if (show["status"].toString().trimmed() != "в репертуаре") continue;
        const QDateTime when(QDate::fromString(show["date"].toString(), "yyyy-MM-dd"),
                             QTime::fromString(show["time"].toString(), "HH:mm"));
        if (!when.isValid() || when <= now) continue;
        shows.append(show);
    }
    std::sort(shows.begin(), shows.end(), [](const QVariantMap &a, const QVariantMap &b) {
        return a["date"].toString() + a["time"].toString() < b["date"].toString() + b["time"].toString();
    });

    for (const QVariantMap &show : shows)
        m_afishaLayout->addWidget(makeAfishaCard(show));
    if (shows.isEmpty())
        addEmptyHint(m_afishaLayout, tr("Афиша пока пуста: нет показов со статусом «в репертуаре»."));

    m_afishaLayout->addStretch();
}

// ---------------------------------------------------------------------------
// Фабрики карточек: по одной на каждый список
// ---------------------------------------------------------------------------

QWidget *MainWindow::makeSpectacleCard(const QVariantMap &m)
{
    const int spectacleId = m["id"].toInt();
    const QString title = m["title"].toString();

    auto *card = makeCard(60);
    setSearchFields(card, {{Qt::UserRole, title},
                          {Qt::UserRole + 1, m["genre"].toString()},
                          {Qt::UserRole + 2, m["director"].toString()}});

    // Надписи прозрачны для мыши — тогда клик по ним доходит до карточки
    auto label = [](const QString &text, const QString &css) {
        auto *l = makeLabel(text, css);
        l->setAttribute(Qt::WA_TransparentForMouseEvents);
        return l;
    };

    auto *row = new QHBoxLayout(card);
    row->setContentsMargins(16, 16, 16, 16);
    row->setSpacing(16);

    row->addWidget(label(title,
                         "font-size: 14px; font-weight: bold; color: #1e293b; border: none;"), 1);

    const QString genre = m["genre"].toString().trimmed();
    if (!genre.isEmpty())
        row->addWidget(label(tr("Жанр: %1").arg(genre),
                             "font-size: 12px; color: #475569; border: none;"));

    row->addWidget(label(tr("Длительность: %1 мин.").arg(m["duration"].toInt()),
                         "font-size: 12px; color: #64748b; border: none;"));

    auto *age = label(m["ageRating"].toString(),
                      "background: #eff6ff; border: none; border-radius: 6px;"
                      "font-size: 12px; font-weight: bold; color: #3b82f6;");
    age->setFixedSize(40, 24);
    age->setAlignment(Qt::AlignCenter);
    row->addWidget(age);

    if (m_user.isAdmin()) {
        auto *edit = new QPushButton(tr("Изменить"));
        edit->setCursor(Qt::PointingHandCursor);
        edit->setStyleSheet("QPushButton { border: 1px solid #bfdbfe; border-radius: 6px; padding: 4px 10px;"
                            "              color: #1d4ed8; background: #ffffff; }"
                            "QPushButton:hover { background: #eff6ff; }");
        connect(edit, &QPushButton::clicked, this, [this, spectacleId, title] {
            openEditSpectacle(spectacleId, title);
        });
        row->addWidget(edit);

        auto *del = new QPushButton(tr("Удалить"));
        del->setCursor(Qt::PointingHandCursor);
        del->setStyleSheet("QPushButton { border: 1px solid #fecaca; border-radius: 6px; padding: 4px 10px;"
                           "              color: #dc2626; background: #ffffff; }"
                           "QPushButton:hover { background: #fef2f2; }");
        connect(del, &QPushButton::clicked, this, [this, spectacleId, title] {
            if (QMessageBox::question(this, tr("Удаление спектакля"),
                                      tr("Удалить спектакль «%1»? Будут удалены его показы, "
                                         "роли и назначения. Удаление возможно, только если "
                                         "все показы ещё в будущем.").arg(title)) != QMessageBox::Yes)
                return;
            if (!m_db->deleteSpectacle(spectacleId))
                QMessageBox::warning(this, tr("Ошибка"), m_db->lastErrorMessage());
            else {
                refreshSpectacles();
                refreshSchedule();
            }
        });
        row->addWidget(del);
    }
    return card;
}

QWidget *MainWindow::makeActorCard(const QVariantMap &m)
{
    auto *card = makeCard(60);
    setSearchFields(card, {{Qt::UserRole, m["name"].toString()},
                          {Qt::UserRole + 1, m["phone"].toString()},
                          {Qt::UserRole + 2, QString::number(m["id"].toInt())}});
    auto *row = new QHBoxLayout(card);
    row->setContentsMargins(16, 13, 16, 13);
    row->setSpacing(16);

    auto *avatar = makeLabel("🎭", "background: #f1f5f9; border: none; border-radius: 17px; font-size: 15px;");
    avatar->setFixedSize(34, 34);
    avatar->setAlignment(Qt::AlignCenter);
    row->addWidget(avatar);

    row->addWidget(makeLabel(m["name"].toString(),
                             "font-size: 14px; font-weight: bold; color: #1e293b; border: none;"), 1);
    row->addWidget(makeLabel(tr("Тел: %1").arg(m["phone"].toString()),
                             "font-size: 12px; color: #64748b; border: none;"));

    if (m_user.role == Role::Admin) {
        const int actorId = m["id"].toInt();
        const QString actorName = m["name"].toString();
        auto *edit = new QPushButton(tr("Изменить"));
        edit->setCursor(Qt::PointingHandCursor);
        edit->setStyleSheet("QPushButton { border: 1px solid #bfdbfe; border-radius: 6px; padding: 4px 10px;"
                            "              color: #1d4ed8; background: #ffffff; }"
                            "QPushButton:hover { background: #eff6ff; }");
        connect(edit, &QPushButton::clicked, this, [this, actorId, actorName] {
            openEditActor(actorId, actorName);
        });
        row->addWidget(edit);

        auto *assign = new QPushButton(tr("Назначить роль"));
        assign->setCursor(Qt::PointingHandCursor);
        assign->setStyleSheet("QPushButton { border: 1px solid #bfdbfe; border-radius: 6px; padding: 4px 10px;"
                              "              color: #1d4ed8; background: #ffffff; }"
                              "QPushButton:hover { background: #eff6ff; }");
        connect(assign, &QPushButton::clicked, this, [this, actorId, actorName] {
            openAssignRole(actorId, actorName);
        });
        row->addWidget(assign);

        auto *del = new QPushButton(tr("Удалить"));
        del->setCursor(Qt::PointingHandCursor);
        del->setStyleSheet("QPushButton { border: 1px solid #fecaca; border-radius: 6px; padding: 4px 10px;"
                           "              color: #dc2626; background: #ffffff; }"
                           "QPushButton:hover { background: #fef2f2; }");
        connect(del, &QPushButton::clicked, this, [this, actorId, actorName] {
            if (QMessageBox::question(this, tr("Удаление актера"),
                                      tr("Удалить актера «%1»?").arg(actorName)) != QMessageBox::Yes)
                return;
            if (!m_db->deleteActor(actorId))
                QMessageBox::warning(this, tr("Ошибка"), m_db->lastErrorMessage());
            else
                refreshActors();
        });
        row->addWidget(del);
    }
    return card;
}

QWidget *MainWindow::makeRequisiteCard(const QVariantMap &m)
{
    auto *card = makeCard(60);
    setSearchFields(card, {{Qt::UserRole, m["name"].toString()},
                          {Qt::UserRole + 1, m["status"].toString()},
                          {Qt::UserRole + 2, QString::number(m["code"].toInt())}});
    auto *row = new QHBoxLayout(card);
    row->setContentsMargins(16, 16, 16, 16);
    row->setSpacing(16);

    row->addWidget(makeLabel(m["name"].toString(),
                             "font-size: 14px; font-weight: bold; color: #1e293b; border: none;"), 1);

    // Для «списан» и «в ремонте» связь из архива не означает текущее использование
    const QString status = m["status"].toString().trimmed();
    if (status != "списан" && status != "в ремонте") {
        QStringList usage;
        for (const QVariant &v : m_db->getRequisiteUsage(m["code"].toInt()))
            usage.append(v.toString());
        QString usageText = usage.isEmpty()
                          ? tr("Не используется")
                          : tr("Используется в: %1").arg(usage.join(", "));
        if (usageText.size() > 70)
            usageText = usageText.left(67) + QStringLiteral("…");
        row->addWidget(makeLabel(usageText,
                                 "font-size: 11px; color: #64748b; border: none;"));
    }

    row->addWidget(makeLabel(tr("Статус: %1").arg(m["status"].toString()),
                             "font-size: 12px; font-weight: bold; color: #d97706; border: none;"));
    row->addWidget(makeLabel(tr("Кол-во: %1 шт.").arg(m["count"].toInt()),
                             "font-size: 12px; color: #64748b; border: none;"));
    return card;
}

QWidget *MainWindow::makeRoleCard(const QVariantMap &m)
{
    auto *card = makeCard(64);
    setSearchFields(card, {{Qt::UserRole, m["role"].toString()},
                          {Qt::UserRole + 1, m["spectacle"].toString()},
                          {Qt::UserRole + 2, m["cast"].toString()}});
    auto *row = new QHBoxLayout(card);
    row->setContentsMargins(16, 8, 16, 8);
    row->setSpacing(16);

    auto *left = new QVBoxLayout;
    left->setSpacing(2);
    left->addWidget(makeLabel(m["role"].toString(),
                              "font-size: 14px; font-weight: bold; color: #1e293b; border: none;"));
    left->addWidget(makeLabel(m["spectacle"].toString(),
                              "font-size: 12px; color: #64748b; border: none;"));
    row->addLayout(left, 1);

    row->addWidget(makeLabel(m["cast"].toString(),
                             "background: #eff6ff; border: none; border-radius: 6px; padding: 3px 8px;"
                             "font-size: 12px; font-weight: bold; color: #3b82f6;"));
    row->addWidget(makeLabel(tr("Утверждено: %1").arg(fmtDate(m["approved"])),
                             "font-size: 12px; color: #64748b; border: none;"));
    return card;
}

QWidget *MainWindow::makeRequestCard(const QVariantMap &m)
{
    auto *card = makeCard(70);
    setSearchFields(card, {{Qt::UserRole, m["number"].toString()},
                          {Qt::UserRole + 1, m["item"].toString()},
                          {Qt::UserRole + 2, m["reason"].toString()},
                          {Qt::UserRole + 3, m["employee"].toString()},
                          {Qt::UserRole + 4, fmtDate(m["submitted"])},
                          {Qt::UserRole + 5, fmtDate(m["due"])}});
    auto *row = new QHBoxLayout(card);
    row->setContentsMargins(16, 8, 16, 8);
    row->setSpacing(16);

    auto *left = new QVBoxLayout;
    left->setSpacing(2);
    left->addWidget(makeLabel(tr("№ %1 — %2").arg(m["number"].toString(), m["item"].toString()),
                              "font-size: 14px; font-weight: bold; color: #1e293b; border: none;"));
    QString sub = m["reason"].toString();
    if (m_user.seesAllRequests() && !m["employee"].toString().isEmpty())
        sub = m["employee"].toString() + " · " + sub;
    auto *subLabel = makeLabel(sub, "font-size: 12px; color: #64748b; border: none;");
    subLabel->setWordWrap(true);
    left->addWidget(subLabel);
    row->addLayout(left, 1);

    auto *dates = new QVBoxLayout;
    dates->setSpacing(2);
    dates->addWidget(makeLabel(tr("Подана: %1").arg(fmtDate(m["submitted"])),
                               "font-size: 11px; color: #64748b; border: none;"));
    dates->addWidget(makeLabel(tr("Вернуть до: %1").arg(fmtDate(m["due"])),
                               "font-size: 11px; color: #64748b; border: none;"));
    row->addLayout(dates);
    return card;
}

QWidget *MainWindow::makePersonnelCard(const QVariantMap &m)
{
    auto *card = makeCard(64);
    setSearchFields(card, {{Qt::UserRole, m["name"].toString()},
                          {Qt::UserRole + 1, m["position"].toString()},
                          {Qt::UserRole + 2, m["department"].toString()}});
    auto *row = new QHBoxLayout(card);
    row->setContentsMargins(16, 8, 16, 8);
    row->setSpacing(16);

    auto *avatar = makeLabel("👤", "background: #f1f5f9; border: none; border-radius: 17px; font-size: 15px;");
    avatar->setFixedSize(34, 34);
    avatar->setAlignment(Qt::AlignCenter);
    row->addWidget(avatar);

    auto *left = new QVBoxLayout;
    left->setSpacing(2);
    left->addWidget(makeLabel(m["name"].toString(),
                              "font-size: 14px; font-weight: bold; color: #1e293b; border: none;"));
    left->addWidget(makeLabel(m["position"].toString(), "font-size: 12px; color: #64748b; border: none;"));
    row->addLayout(left, 1);

    const QString dept = m["department"].toString().trimmed();
    if (!dept.isEmpty())
        row->addWidget(makeLabel(dept, "background: #eff6ff; border: none; border-radius: 6px;"
                                       "padding: 3px 8px; font-size: 12px; font-weight: bold; color: #3b82f6;"));
    if (!m["phone"].toString().isEmpty())
        row->addWidget(makeLabel(tr("Тел: %1").arg(m["phone"].toString()),
                                 "font-size: 12px; color: #64748b; border: none;"));
    return card;
}

QWidget *MainWindow::makeHallCard(const QVariantMap &m)
{
    const HallStyle *hs = hallStyleFor(m["name"].toString());

    auto *card = makeCard(76);
    auto *row = new QHBoxLayout(card);
    row->setContentsMargins(16, 8, 16, 8);
    row->setSpacing(16);

    row->addWidget(makeLabel(m["name"].toString(),
                             QString("background: %1; border: 1px solid %2; border-radius: 6px;"
                                     "padding: 6px 12px; font-size: 14px; font-weight: bold; color: %3;")
                                 .arg(hs ? hs->bg : "#f1f5f9", hs ? hs->border : "#e2e8f0",
                                      hs ? hs->title : "#334155")));

    auto *stats = new QVBoxLayout;
    stats->setSpacing(2);
    stats->addWidget(makeLabel(tr("Всего показов: %1").arg(m["total"].toInt()),
                               "font-size: 13px; font-weight: bold; color: #1e293b; border: none;"));
    stats->addWidget(makeLabel(tr("Предстоящих: %1").arg(m["upcoming"].toInt()),
                               "font-size: 12px; color: #64748b; border: none;"));
    row->addLayout(stats);
    row->addStretch();

    const QString nextText = m.contains("nextTitle")
        ? tr("Ближайший показ: %1 — %2, %3").arg(m["nextTitle"].toString(), fmtDate(m["nextDate"]),
                                               m["nextTime"].toString())
        : tr("Ближайших показов нет");
    auto *next = makeLabel(nextText, "font-size: 12px; color: #64748b; border: none;");
    next->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    row->addWidget(next);
    return card;
}

// ---------------------------------------------------------------------------
// Загрузка списков
// ---------------------------------------------------------------------------

void MainWindow::refreshSpectacles()
{
    fillCardList(m_spectaclesLayout, m_db->getRepertoireList(), &MainWindow::makeSpectacleCard,
                 tr("Список спектаклей из базы пуст."));
}

void MainWindow::refreshActors()
{
    fillCardList(m_actorsLayout, m_db->getActorsList(), &MainWindow::makeActorCard,
                 tr("Список актеров из базы пуст."));
}

void MainWindow::refreshRequisite()
{
    fillCardList(m_requisiteLayout, m_db->getRequisiteList(), &MainWindow::makeRequisiteCard,
                 tr("Список реквизита из базы пуст."));
}

void MainWindow::refreshMyRoles()
{
    fillCardList(m_myRolesLayout, m_db->getMyAssignments(m_user.actorId), &MainWindow::makeRoleCard,
                 tr("Вам пока не назначено ролей."));
}

void MainWindow::refreshRequests()
{
    fillCardList(m_requestsLayout, m_db->getRequestsList(m_user.seesAllRequests() ? -1 : m_user.staffId),
                 &MainWindow::makeRequestCard, tr("Заявок пока нет."));
}

void MainWindow::refreshAdministration()
{
    fillCardList(m_administrationLayout, m_db->getPersonnel(1), &MainWindow::makePersonnelCard,
                 tr("Сотрудников администрации в базе нет."));
}

void MainWindow::refreshTechStaff()
{
    fillCardList(m_techStaffLayout, m_db->getPersonnel(2), &MainWindow::makePersonnelCard,
                 tr("Сотрудников технического персонала в базе нет."));
}

void MainWindow::refreshHalls()
{
    fillCardList(m_hallsLayout, m_db->getHallsOverview(), &MainWindow::makeHallCard,
                 tr("Данные о залах недоступны."));
}

// Настройки: профиль, смена пароля, подключение к БД, (для администратора) пользователи
void MainWindow::refreshSettings()
{
    clearLayout(m_settingsLayout);

    auto makeSection = [this](const QString &title) -> QVBoxLayout * {
        auto *card = new QFrame;
        card->setObjectName("card");
        card->setStyleSheet("QFrame#card { background: #ffffff; border: 1px solid #e2e8f0; border-radius: 8px; }");
        auto *lay = new QVBoxLayout(card);
        lay->setContentsMargins(16, 14, 16, 14);
        lay->setSpacing(8);
        lay->addWidget(makeLabel(title, "font-size: 15px; font-weight: bold; color: #0f172a; border: none;"));
        m_settingsLayout->addWidget(card);
        return lay;
    };
    const QString info = "font-size: 13px; color: #334155; border: none;";

    // --- Профиль ---
    auto *profile = makeSection(tr("Профиль"));
    profile->addWidget(makeLabel(tr("Имя: %1").arg(m_user.displayName), info));
    profile->addWidget(makeLabel(tr("Логин: %1").arg(m_user.login), info));
    profile->addWidget(makeLabel(tr("Роль: %1").arg(m_user.roleTitle()), info));

    // --- Смена пароля ---
    auto *pw = makeSection(tr("Смена пароля"));
    auto *oldPw = new QLineEdit;
    oldPw->setPlaceholderText(tr("Текущий пароль"));
    oldPw->setEchoMode(QLineEdit::Password);
    auto *newPw = new QLineEdit;
    newPw->setPlaceholderText(tr("Новый пароль (не менее 4 символов)"));
    newPw->setEchoMode(QLineEdit::Password);
    auto *repeatPw = new QLineEdit;
    repeatPw->setPlaceholderText(tr("Повторите новый пароль"));
    repeatPw->setEchoMode(QLineEdit::Password);
    auto *pwStatus = makeLabel("", "font-size: 12px; border: none;");
    auto *pwBtn = new QPushButton(tr("Изменить пароль"));
    pwBtn->setObjectName("addBtn");
    pwBtn->setCursor(Qt::PointingHandCursor);
    pw->addWidget(oldPw);
    pw->addWidget(newPw);
    pw->addWidget(repeatPw);
    pw->addWidget(pwStatus);
    auto *pwRow = new QHBoxLayout;
    pwRow->addWidget(pwBtn);
    pwRow->addStretch();
    pw->addLayout(pwRow);

    connect(pwBtn, &QPushButton::clicked, this, [=] {
        auto showError = [pwStatus](const QString &t) {
            pwStatus->setStyleSheet("font-size: 12px; color: #dc2626; border: none;");
            pwStatus->setText(t);
        };
        if (newPw->text() != repeatPw->text()) {
            showError(tr("Новый пароль и повтор не совпадают."));
            return;
        }
        if (!m_db->changeOwnPassword(m_user.login, oldPw->text(), newPw->text())) {
            showError(m_db->lastErrorMessage());
            return;
        }
        oldPw->clear();
        newPw->clear();
        repeatPw->clear();
        pwStatus->setStyleSheet("font-size: 12px; color: #16a34a; border: none;");
        pwStatus->setText(tr("Пароль изменен."));
    });

    // --- Подключение ---
    auto *conn = makeSection(tr("Подключение к базе данных"));
    conn->addWidget(makeLabel(tr("Сервер: %1").arg(m_db->serverName()), info));
    conn->addWidget(makeLabel(tr("База данных: %1").arg(m_db->databaseName()), info));
    conn->addWidget(makeLabel(m_db->isConnected() ? tr("Состояние: подключено") : tr("Состояние: нет соединения"),
                              m_db->isConnected() ? "font-size: 13px; color: #16a34a; border: none;"
                                                  : "font-size: 13px; color: #dc2626; border: none;"));

    // --- Пользователи (только администратор) ---
    if (m_user.isAdmin()) {
        auto *users = makeSection(tr("Пользователи"));
        auto *addRow = new QHBoxLayout;
        addRow->addStretch();
        auto *addBtn = new QPushButton(tr("+ Добавить пользователя"));
        addBtn->setObjectName("addBtn");
        addBtn->setCursor(Qt::PointingHandCursor);
        connect(addBtn, &QPushButton::clicked, this, &MainWindow::openAddUser);
        addRow->addWidget(addBtn);
        users->addLayout(addRow);

        for (const QVariant &v : m_db->getUsersList()) {
            const QVariantMap u = v.toMap();
            const int userId = u["id"].toInt();
            const QString login = u["login"].toString();

            const QString role = u["role"].toString();
            const QString roleText = role == "admin" ? tr("Администрация")
                                   : role == "actor" ? tr("Актер") : tr("Технический персонал");

            auto *row = new QHBoxLayout;
            row->setSpacing(12);

            auto *left = new QVBoxLayout;
            left->setSpacing(1);
            left->addWidget(makeLabel(login, "font-size: 13px; font-weight: bold; color: #1e293b; border: none;"));
            const QString sub = u["name"].toString().isEmpty() ? roleText : roleText + " · " + u["name"].toString();
            left->addWidget(makeLabel(sub, "font-size: 11px; color: #64748b; border: none;"));
            row->addLayout(left, 1);

            auto *reset = new QPushButton(tr("Сменить пароль"));
            reset->setCursor(Qt::PointingHandCursor);
            reset->setStyleSheet("QPushButton { border: 1px solid #bfdbfe; border-radius: 6px; padding: 4px 10px;"
                                 "              color: #1d4ed8; background: #ffffff; }"
                                 "QPushButton:hover { background: #eff6ff; }");
            connect(reset, &QPushButton::clicked, this, [this, userId, login] {
                FormDialog dlg(tr("Новый пароль: %1").arg(login), this);
                auto *pass = dlg.addLine(tr("Новый пароль (не менее 4 символов)"));
                pass->setEchoMode(QLineEdit::Password);
                dlg.setSubmit([&]() -> QString {
                    return m_db->resetPassword(userId, pass->text()) ? QString() : m_db->lastErrorMessage();
                });
                dlg.exec();
            });
            row->addWidget(reset);

            auto *del = new QPushButton(tr("Удалить"));
            del->setCursor(Qt::PointingHandCursor);
            del->setStyleSheet("QPushButton { border: 1px solid #fecaca; border-radius: 6px; padding: 4px 10px;"
                               "              color: #dc2626; background: #ffffff; }"
                               "QPushButton:hover { background: #fef2f2; }");
            connect(del, &QPushButton::clicked, this, [this, userId, login] {
                if (QMessageBox::question(this, tr("Удаление пользователя"),
                                          tr("Удалить пользователя «%1»?").arg(login)) != QMessageBox::Yes)
                    return;
                if (!m_db->deleteUser(userId, m_user.login))
                    QMessageBox::warning(this, tr("Ошибка"), m_db->lastErrorMessage());
                else
                    refreshSettings();
            });
            row->addWidget(del);

            users->addLayout(row);
        }
    }

    m_settingsLayout->addStretch();
}
