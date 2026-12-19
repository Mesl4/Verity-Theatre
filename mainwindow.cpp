#include "mainwindow.h"
#include "uihelpers.h"
#include "addeventdialog.h"
#include "databasemanager.h"

#include <QButtonGroup>
#include <algorithm>
#include <QComboBox>
#include <QDate>
#include <QDialog>
#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPushButton>
#include <QScrollArea>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QVariantMap>

// ---------------------------------------------------------------------------
// Конструктор: каркас окна и страницы
// ---------------------------------------------------------------------------

MainWindow::MainWindow(DatabaseManager *db, const UserInfo &user, QWidget *parent)
    : QMainWindow(parent), m_db(db), m_user(user)
{
    setWindowTitle(tr("Verity — Управление театром  |  %1 (%2)").arg(m_user.displayName, m_user.roleTitle()));
    resize(1200, 750);

    setStyleSheet(
        "QMainWindow, QStackedWidget { background: #f4f7fb; }"
        "QScrollArea { background: transparent; border: none; }"
        "QScrollArea > QWidget > QWidget { background: transparent; }"
        "QScrollBar:vertical { background: #f4f7fb; width: 10px; margin: 2px; border: none; border-radius: 5px; }"
        "QScrollBar::handle:vertical { background: #cbd5e1; min-height: 28px; border-radius: 5px; }"
        "QScrollBar::handle:vertical:hover { background: #94a3b8; }"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; border: none; }"
        "QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; }"
        "QScrollBar:horizontal { background: #f4f7fb; height: 10px; margin: 2px; border: none; border-radius: 5px; }"
        "QScrollBar::handle:horizontal { background: #cbd5e1; min-width: 28px; border-radius: 5px; }"
        "QScrollBar::handle:horizontal:hover { background: #94a3b8; }"
        "QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; border: none; }"
        "QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal { background: transparent; }"
        "QFrame#sidebar { background: #ffffff; border-right: 1px solid #e2e8f0; }"
        "QFrame#topBar { background: #ffffff; border-bottom: 1px solid #e2e8f0; }"
        "QPushButton#nav, QPushButton#subnav {"
        "   text-align: left; border: none; border-radius: 6px; background: transparent;"
        "   color: #475569; font-size: 13px; padding-left: 8px; }"
        "QPushButton#subnav { font-size: 12px; color: #64748b; padding-left: 12px; }"
        "QPushButton#nav:hover, QPushButton#subnav:hover { background: #f1f5f9; }"
        "QPushButton#nav:checked, QPushButton#subnav:checked {"
        "   background: #e0e7ff; color: #1d4ed8; font-weight: bold; }"
        "QPushButton#addBtn { background: #3b82f6; color: white; font-weight: bold;"
        "   border: none; border-radius: 6px; padding: 8px 14px; }"
        "QPushButton#addBtn:hover { background: #2563eb; }"
        "QPushButton#arrow { border: 1px solid #e2e8f0; border-radius: 6px; background: #ffffff;"
        "   color: #334155; font-size: 14px; font-weight: bold; padding: 0 10px; }"
        "QPushButton#arrow:hover { background: #f1f5f9; }"
        "QLineEdit { padding: 6px; border: 1px solid #e2e8f0; border-radius: 6px; background: #ffffff;"
        "            color: #000000; }"
        "QLineEdit#listSearch { min-height: 22px; padding: 7px 12px; border-radius: 7px; color: #0f172a; }"
        "QLineEdit#listSearch:hover { border-color: #cbd5e1; }"
        "QLineEdit#listSearch:focus { border-color: #3b82f6; }"
        "QLineEdit#listSearch { placeholder-text-color: #64748b; }"
        "QComboBox#listSearchFilter { min-height: 22px; min-width: 132px; padding: 7px 30px 7px 10px;"
        "   border: 1px solid #e2e8f0; border-radius: 7px; color: #334155; background: #ffffff; }"
        "QComboBox#listSearchFilter:hover { border-color: #cbd5e1; }"
        "QComboBox#listSearchFilter:focus { border-color: #3b82f6; }"
        "QComboBox#listSearchFilter::drop-down { width: 26px; border: none; }"
        "QComboBox#listSearchFilter::down-arrow { image: url(:/icons/chevron-down.svg); width: 12px; height: 12px; }"
        "QComboBox#listSearchFilter QAbstractItemView { color: #0f172a; background: #ffffff; border: 1px solid #dbe3ef;"
        "   selection-background-color: #eff6ff; selection-color: #1d4ed8; outline: 0; padding: 4px; }");

    auto *central = new QWidget;
    auto *root = new QHBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    root->addWidget(buildSidebar());

    m_stack = new QStackedWidget;
    auto makeAction = [this](const QString &text, bool allowed, void (MainWindow::*slot)()) -> QPushButton * {
        if (!allowed) return nullptr;
        auto *b = new QPushButton(text);
        b->setObjectName("addBtn");
        b->setCursor(Qt::PointingHandCursor);
        connect(b, &QPushButton::clicked, this, slot);
        return b;
    };

    m_stack->addWidget(buildSchedulePage());                                          // 0
    m_stack->addWidget(buildListPage(tr("Спектакли театра"), m_spectaclesLayout,
        makeAction(tr("+ Добавить спектакль"), m_user.isAdmin(), &MainWindow::openAddSpectacle),
        tr("Поиск по названию, жанру, режиссёру, длительности или цензу…"),
        {{tr("Название"), Qt::UserRole}, {tr("Жанр"), Qt::UserRole + 1},
         {tr("Режиссёр"), Qt::UserRole + 2}}));                                       // 1
    m_stack->addWidget(buildListPage(tr("Труппа актеров"), m_actorsLayout,
        makeAction(tr("+ Добавить актера"), m_user.isAdmin(), &MainWindow::openAddActor),
        tr("Поиск по ФИО, телефону или ID…"),
        {{tr("ФИО"), Qt::UserRole}, {tr("Телефон"), Qt::UserRole + 1},
         {tr("ID"), Qt::UserRole + 2}}));                                              // 2
    m_stack->addWidget(buildListPage(tr("Учет реквизита"), m_requisiteLayout,
        makeAction(tr("+ Добавить реквизит"), m_user.canAddRequisite(), &MainWindow::openAddRequisite),
        tr("Поиск по названию, состоянию, инвентарному коду…"),
        {{tr("Название"), Qt::UserRole}, {tr("Состояние"), Qt::UserRole + 1},
         {tr("Инвентарный код"), Qt::UserRole + 2}}));                                 // 3
    m_stack->addWidget(buildListPage(tr("Мои роли"), m_myRolesLayout, nullptr,
        tr("Поиск по роли, спектаклю или составу…"),
        {{tr("Роль"), Qt::UserRole}, {tr("Спектакль"), Qt::UserRole + 1},
         {tr("Состав"), Qt::UserRole + 2}}));                                          // 4
    m_stack->addWidget(buildListPage(m_user.seesAllRequests() ? tr("Заявки на реквизит")
                                                              : tr("Мои заявки"),
                                     m_requestsLayout,
        makeAction(tr("+ Новая заявка"), m_user.canCreateRequest(), &MainWindow::openCreateRequest),
        m_user.seesAllRequests() ? tr("Поиск по номеру, реквизиту, сотруднику или причине…")
                                : tr("Поиск по номеру, реквизиту или причине…"),
        m_user.seesAllRequests()
            ? QList<QPair<QString, int>>{{tr("Номер заявки"), Qt::UserRole},
                                         {tr("Реквизит"), Qt::UserRole + 1},
                                         {tr("Сотрудник"), Qt::UserRole + 3}}
            : QList<QPair<QString, int>>{{tr("Номер заявки"), Qt::UserRole},
                                         {tr("Реквизит"), Qt::UserRole + 1},
                                         {tr("Причина"), Qt::UserRole + 2}}));         // 5
    const QList<QPair<QString, int>> personnelFields = {
        {tr("ФИО"), Qt::UserRole}, {tr("Должность"), Qt::UserRole + 1},
        {tr("Отдел"), Qt::UserRole + 2}
    };
    m_stack->addWidget(buildListPage(tr("Администрация театра"), m_administrationLayout, nullptr,
        tr("Поиск по ФИО, должности, отделу или телефону…"), personnelFields));       // 6
    m_stack->addWidget(buildListPage(tr("Технический персонал"), m_techStaffLayout, nullptr,
        tr("Поиск по ФИО, должности, отделу или телефону…"), personnelFields));       // 7
    m_stack->addWidget(buildListPage(tr("Залы и локации"), m_hallsLayout));            // 8
    m_stack->addWidget(buildListPage(tr("Настройки"), m_settingsLayout));              // 9
    m_stack->addWidget(buildListPage(tr("Афиша"), m_afishaLayout));                    // 10
    root->addWidget(m_stack, 1);

    setCentralWidget(central);

    // Первая доступная роли страница + загрузка данных только доступных разделов
    int first = -1;
    for (int i = 0; i <= static_cast<int>(Page::Afisha); ++i) {
        if (!m_user.canOpen(static_cast<Page>(i))) continue;
        refreshPage(static_cast<Page>(i));
        if (first < 0) first = i;
    }
    if (first >= 0) {
        m_stack->setCurrentIndex(first);
        if (auto *b = m_tabs->button(first)) b->setChecked(true);
    }
}

// ---------------------------------------------------------------------------
// Боковая панель
// ---------------------------------------------------------------------------

QWidget *MainWindow::buildSidebar()
{
    auto *sidebar = new QFrame;
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(250);

    auto *lay = new QVBoxLayout(sidebar);
    lay->setContentsMargins(16, 16, 16, 16);
    lay->setSpacing(12);

    // Логотип
    auto *logoRow = new QHBoxLayout;
    logoRow->setSpacing(10);
    auto *icon = makeLabel("🎭", "background: #e0e7ff; border-radius: 8px; font-size: 16px;");
    icon->setFixedSize(32, 32);
    icon->setAlignment(Qt::AlignCenter);
    logoRow->addWidget(icon);
    auto *logoText = new QVBoxLayout;
    logoText->setSpacing(0);
    logoText->addWidget(makeLabel("The Theatre Portal", "font-size: 14px; font-weight: bold; color: #1e293b;"));
    logoText->addWidget(makeLabel("Наше Расписание", "font-size: 11px; color: #64748b;"));
    logoRow->addLayout(logoText);
    logoRow->addStretch();
    lay->addLayout(logoRow);
    lay->addSpacing(4);

    m_tabs = new QButtonGroup(this);
    m_tabs->setExclusive(true);

    auto *menu = new QVBoxLayout;
    menu->setSpacing(4);

    auto pid = [](Page p) { return static_cast<int>(p); };
    auto addSubRow = [&](QPushButton *b) {
        auto *row = new QHBoxLayout;
        row->setContentsMargins(20, 0, 0, 0);
        row->addWidget(b);
        menu->addLayout(row);
    };
    auto addTab = [&](const QString &text, int id, bool sub) {
        auto *b = makeNavButton(text, sub);
        m_tabs->addButton(b, id);
        return b;
    };

    // Пункты меню показываются только если роль имеет к ним доступ
    if (m_user.canOpen(Page::Schedule) || m_user.canOpen(Page::Afisha)) {
        menu->addWidget(makeSectionHeader("📅  Расписание театра"));
        if (m_user.canOpen(Page::Schedule)) {
            menu->addWidget(makeLabel(tr("Планирование"),
                                      "font-size: 11px; font-weight: bold; color: #64748b; padding-left: 20px;"));
            addSubRow(addTab("Месяц", pid(Page::Schedule), true));
            addSubRow(addTab("Неделя", kWeekMode, true));
            addSubRow(addTab("День", kDayMode, true));
        }
        if (m_user.canOpen(Page::Afisha))
            addSubRow(addTab("🎭  Афиша", pid(Page::Afisha), true));
    }
    if (m_user.canOpen(Page::Spectacles))
        menu->addWidget(addTab("🎬  Спектакли", pid(Page::Spectacles), false));
    if (m_user.canOpen(Page::MyRoles))
        menu->addWidget(addTab("🎭  Мои роли", pid(Page::MyRoles), false));
    if (m_user.canOpen(Page::Actors)) {
        menu->addWidget(makeSectionHeader("👥  Команда"));
        addSubRow(addTab("Администрация", pid(Page::Administration), true));
        addSubRow(addTab("Актеры", pid(Page::Actors), true));
        addSubRow(addTab("Технический персонал", pid(Page::TechStaff), true));
    }
    if (m_user.canOpen(Page::Requisite))
        menu->addWidget(addTab("📦  Реквизит", pid(Page::Requisite), false));
    if (m_user.canOpen(Page::Requests))
        menu->addWidget(addTab(m_user.seesAllRequests() ? "📋  Заявки" : "📋  Мои заявки",
                               pid(Page::Requests), false));
    if (m_user.canOpen(Page::Halls))
        menu->addWidget(addTab("📍  Залы и Локации", pid(Page::Halls), false));
    menu->addWidget(addTab("⚙️  Настройки", pid(Page::Settings), false));

    lay->addLayout(menu);
    lay->addStretch();

    // Текущий пользователь + выход
    auto *userRow = new QHBoxLayout;
    userRow->setSpacing(10);
    auto *avatar = makeLabel("👤", "background: #94a3b8; border-radius: 16px;");
    avatar->setFixedSize(32, 32);
    avatar->setAlignment(Qt::AlignCenter);
    userRow->addWidget(avatar);
    auto *userText = new QVBoxLayout;
    userText->setSpacing(0);
    auto *nameLabel = makeLabel(m_user.displayName, "font-size: 12px; font-weight: bold; color: #1e293b;");
    nameLabel->setWordWrap(true);
    userText->addWidget(nameLabel);
    userText->addWidget(makeLabel(m_user.roleTitle(), "font-size: 10px; color: #64748b;"));
    userRow->addLayout(userText, 1);
    lay->addLayout(userRow);

    auto *logout = makeNavButton("🚪  Выйти", false);
    logout->setCheckable(false);
    connect(logout, &QPushButton::clicked, this, &MainWindow::logoutRequested);
    lay->addWidget(logout);

    connect(m_tabs, &QButtonGroup::idClicked, this, &MainWindow::onTabChanged);
    return sidebar;
}

// ---------------------------------------------------------------------------
// Страницы и поиск
// ---------------------------------------------------------------------------

QScrollArea *MainWindow::makeScrollArea(QVBoxLayout *&listLayout)
{
    auto *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);

    auto *content = new QWidget;
    listLayout = new QVBoxLayout(content);
    listLayout->setContentsMargins(0, 0, 0, 0);
    listLayout->setSpacing(10);
    scroll->setWidget(content);
    return scroll;
}

QWidget *MainWindow::buildListPage(const QString &title, QVBoxLayout *&listLayout, QPushButton *action,
                                   const QString &searchPlaceholder,
                                   const QList<QPair<QString, int>> &searchFields)
{
    auto *page = new QWidget;
    auto *lay = new QVBoxLayout(page);
    lay->setContentsMargins(24, 24, 24, 24);
    lay->setSpacing(16);
    auto *head = new QHBoxLayout;
    head->addWidget(makeTitle(title));
    head->addStretch();
    if (action) head->addWidget(action);
    lay->addLayout(head);
    auto *scroll = makeScrollArea(listLayout);
    if (!searchPlaceholder.isEmpty()) {
        auto *search = new QLineEdit(page);
        search->setObjectName("listSearch");
        search->setPlaceholderText(searchPlaceholder);
        search->setAccessibleName(searchPlaceholder);
        search->setClearButtonEnabled(true);
        auto *filter = new QComboBox(page);
        filter->setObjectName("listSearchFilter");
        QList<QPair<int, int>> roles;
        const int fieldCount = qMin(searchFields.size(), 3);
        for (int i = 0; i < fieldCount; ++i) {
            const auto &searchField = searchFields.at(i);
            const int role = Qt::UserRole + i;
            filter->addItem(searchField.first, role);
            roles.append(qMakePair(role, searchField.second));
        }
        if (searchFields.isEmpty()) filter->hide();
        auto *searchRow = new QHBoxLayout;
        searchRow->setSpacing(8);
        searchRow->addWidget(search, 1);
        searchRow->addWidget(filter);
        auto *summary = makeLabel("", "font-size: 12px; color: #64748b;");
        summary->setWordWrap(true);
        summary->hide();
        lay->addLayout(searchRow);
        lay->addWidget(summary);
        m_listSearches.insert(listLayout, {search, filter, summary, roles});
        connect(search, &QLineEdit::textChanged, page, [this, layout = listLayout] {
            applyListSearch(layout);
        });
        connect(filter, qOverload<int>(&QComboBox::currentIndexChanged), page, [this, layout = listLayout] {
            applyListSearch(layout);
        });
    }
    lay->addWidget(scroll, 1);
    return page;
}

void MainWindow::applyListSearch(QVBoxLayout *layout)
{
    const auto it = m_listSearches.constFind(layout);
    if (it == m_listSearches.cend()) return;

    const auto normalize = [](QString text) {
        return text.toCaseFolded().replace(QChar(0x0451), QChar(0x0435)).simplified();
    };
    const QStringList words = normalize(it->field->text()).split(' ', Qt::SkipEmptyParts);
    const int selectedRole = it->filter->currentData().toInt();
    int selectedField = -1;
    for (const auto &role : it->roles) {
        if (role.first == selectedRole) {
            selectedField = role.second;
            break;
        }
    }
    int total = 0;
    int matched = 0;
    for (int i = 0; i < layout->count(); ++i) {
        QWidget *card = layout->itemAt(i)->widget();
        if (!card || card->objectName() != "card") continue;
        ++total;
        QStringList texts;
        for (int fieldIndex = 0; fieldIndex < it->roles.size(); ++fieldIndex) {
            const int fieldRole = it->roles.at(fieldIndex).first;
            if (selectedField >= 0 && it->roles.at(fieldIndex).second != selectedField) continue;
            const QString fieldText = card->property(qPrintable(QString("search_%1").arg(fieldRole))).toString();
            if (!fieldText.isEmpty()) texts.append(fieldText);
        }
        if (it->roles.isEmpty()) {
            for (const QLabel *label : card->findChildren<QLabel *>()) texts.append(label->text());
        }
        const QString text = normalize(texts.join(' '));
        const bool matches = std::all_of(words.cbegin(), words.cend(), [&text](const QString &word) {
            return text.contains(word);
        });
        card->setVisible(matches);
        if (matches) ++matched;
    }
    it->summary->setVisible(!words.isEmpty() && total > 0);
    it->summary->setText(matched > 0
        ? tr("Найдено: %1 из %2").arg(matched).arg(total)
        : tr("Ничего не найдено. Измените запрос или очистите строку поиска."));
}

QWidget *MainWindow::buildSchedulePage()
{
    auto *page = new QWidget;
    auto *lay = new QVBoxLayout(page);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(0);

    // Верхняя панель
    auto *topBar = new QFrame;
    topBar->setObjectName("topBar");
    topBar->setFixedHeight(70);
    auto *top = new QHBoxLayout(topBar);
    top->setContentsMargins(24, 0, 24, 0);
    top->setSpacing(8);

    top->addWidget(makeTitle(tr("Календарь Расписания")));
    top->addStretch();

    auto *prev = new QPushButton("<");
    prev->setObjectName("arrow");
    prev->setFixedSize(36, 30);
    prev->setCursor(Qt::PointingHandCursor);
    connect(prev, &QPushButton::clicked, this, [this] { shiftPeriod(-1); });
    top->addWidget(prev);

    m_periodLabel = makeLabel("", "font-size: 13px; font-weight: bold; color: #334155;");
    m_periodLabel->setAlignment(Qt::AlignCenter);
    m_periodLabel->setMinimumWidth(200);
    top->addWidget(m_periodLabel);

    auto *next = new QPushButton(">");
    next->setObjectName("arrow");
    next->setFixedSize(36, 30);
    next->setCursor(Qt::PointingHandCursor);
    connect(next, &QPushButton::clicked, this, [this] { shiftPeriod(+1); });
    top->addWidget(next);

    auto *todayBtn = new QPushButton(tr("Сегодня"));
    todayBtn->setObjectName("arrow");
    todayBtn->setFixedHeight(30);
    todayBtn->setCursor(Qt::PointingHandCursor);
    connect(todayBtn, &QPushButton::clicked, this, [this] {
        m_scheduleDate = QDate::currentDate();
        refreshSchedule();
    });
    top->addWidget(todayBtn);

    top->addSpacing(16);

    auto *addBtn = new QPushButton(tr("+ Добавить событие"));
    addBtn->setObjectName("addBtn");
    addBtn->setCursor(Qt::PointingHandCursor);
    connect(addBtn, &QPushButton::clicked, this, &MainWindow::openAddEventDialog);
    if (!m_user.canEditSchedule()) addBtn->hide();
    top->addWidget(addBtn);

    lay->addWidget(topBar);

    // Тело
    auto *body = new QVBoxLayout;
    body->setContentsMargins(20, 20, 20, 20);
    body->setSpacing(10);

    // Заголовки залов (в режиме «День» скрываются)
    m_hallHeader = new QWidget;
    auto *header = new QHBoxLayout(m_hallHeader);
    header->setContentsMargins(7, 0, 7, 0);   // выравнивание с содержимым карточек
    header->setSpacing(12);
    auto *spacer = new QWidget;
    spacer->setFixedWidth(60);
    header->addWidget(spacer);
    for (const QString &name : {tr("Основной зал"), tr("Камерный зал"), tr("Колонный зал")}) {
        auto *l = makeLabel(name, "font-size: 13px; font-weight: bold; color: #334155;");
        l->setAlignment(Qt::AlignCenter);
        l->setFixedHeight(32);
        header->addWidget(l, 1);
    }
    body->addWidget(m_hallHeader);

    body->addWidget(makeScrollArea(m_scheduleLayout), 1);
    lay->addLayout(body, 1);

    return page;
}

void MainWindow::shiftPeriod(int direction)
{
    switch (m_scheduleMode) {
    case ScheduleMode::Month: m_scheduleDate = m_scheduleDate.addMonths(direction); break;
    case ScheduleMode::Week:  m_scheduleDate = m_scheduleDate.addDays(7 * direction); break;
    case ScheduleMode::Day:   m_scheduleDate = m_scheduleDate.addDays(direction); break;
    }
    refreshSchedule();
}

void MainWindow::clearLayout(QLayout *layout)
{
    while (QLayoutItem *item = layout->takeAt(0)) {
        if (QWidget *w = item->widget()) {
            w->hide();
            w->deleteLater();
        }
        delete item;
    }
}

void MainWindow::addEmptyHint(QVBoxLayout *layout, const QString &text)
{
    auto *l = makeLabel(text, "color: #94a3b8;");
    l->setAlignment(Qt::AlignCenter);
    layout->addWidget(l);
}

// ---------------------------------------------------------------------------
// Слоты навигации
// ---------------------------------------------------------------------------

void MainWindow::refreshPage(Page page)
{
    switch (page) {
    case Page::Schedule:   refreshSchedule();   break;
    case Page::Spectacles: refreshSpectacles(); break;
    case Page::Actors:     refreshActors();     break;
    case Page::Requisite:  refreshRequisite();  break;
    case Page::MyRoles:    refreshMyRoles();    break;
    case Page::Requests:   refreshRequests();   break;
    case Page::Administration: refreshAdministration(); break;
    case Page::TechStaff:  refreshTechStaff();  break;
    case Page::Halls:      refreshHalls();      break;
    case Page::Settings:   refreshSettings();   break;
    case Page::Afisha:     refreshAfisha();     break;
    }
}

void MainWindow::onTabChanged(int index)
{
    // «Месяц», «Неделя» и «День» - это режимы одной страницы расписания
    if (index == static_cast<int>(Page::Schedule) || index == kWeekMode || index == kDayMode) {
        if (!m_user.canOpen(Page::Schedule)) return;
        m_scheduleMode = index == kWeekMode ? ScheduleMode::Week
                       : index == kDayMode  ? ScheduleMode::Day
                                            : ScheduleMode::Month;
        m_stack->setCurrentIndex(static_cast<int>(Page::Schedule));
        refreshSchedule();
        return;
    }

    const Page page = static_cast<Page>(index);
    if (!m_user.canOpen(page)) return;      // защита на случай ошибки в меню
    m_stack->setCurrentIndex(index);
    refreshPage(page);                      // данные обновляются при каждом переходе
}

void MainWindow::openAddEventDialog()
{
    if (!m_user.canEditSchedule()) return;
    AddEventDialog dlg(m_db->getSpectaclesList(), this);
    if (dlg.exec() != QDialog::Accepted)
        return;

    const int specId = m_db->getSpectacleIdByName(dlg.spectacleName());
    if (specId == -1) {
        QMessageBox::warning(this, tr("Ошибка"), tr("Спектакль не найден в базе данных."));
        return;
    }

    const QString problem = m_db->validateShow(specId, dlg.date(), dlg.time(), dlg.hall());
    if (!problem.isEmpty()) {
        QMessageBox::warning(this, tr("Нельзя добавить событие"), problem);
        return;
    }

    if (!m_db->addShow(specId, dlg.date(), dlg.time(), dlg.hall())) {
        QMessageBox::warning(this, tr("Ошибка"), m_db->lastErrorMessage());   // сообщение из триггера БД
        return;
    }

    refreshSchedule();
}

// Клик по карточке спектакля открывает окно с ролями и обеспечением
bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::MouseButtonPress) {
        auto *mouse = static_cast<QMouseEvent *>(event);
        if (mouse->button() != Qt::LeftButton)
            return QMainWindow::eventFilter(watched, event);   // правый клик — меню стадий

        auto *card = qobject_cast<QFrame *>(watched);
        if (card && card->objectName() == "card" && card->property("spectacleId").isValid()) {
            openSpectacleDetail(card->property("spectacleId").toInt(),
                                card->property("spectacleTitle").toString());
            return true;
        }
    }
    return QMainWindow::eventFilter(watched, event);
}
