#include "mainwindow.h"
#include "addeventdialog.h"
#include "formdialog.h"
#include "databasemanager.h"

#include <QButtonGroup>
#include <algorithm>
#include <QSignalBlocker>
#include <QComboBox>
#include <QDateEdit>
#include <QLineEdit>
#include <QRegularExpressionValidator>
#include <QSpinBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QDate>
#include <QVariantMap>

namespace {

struct HallStyle {
    QString name, bg, border, title, time;
};

const QList<HallStyle> &halls()
{
    static const QList<HallStyle> list = {
        {"Основной",  "#dbeafe", "#bfdbfe", "#1e3a8a", "#3b82f6"},
        {"Камерный",  "#fef3c7", "#fde68a", "#78350f", "#d97706"},
        {"Колонный",  "#dcfce7", "#bbf7d0", "#14532d", "#16a34a"},
    };
    return list;
}

QLabel *makeLabel(const QString &text, const QString &css)
{
    auto *l = new QLabel(text);
    l->setStyleSheet(css);
    return l;
}

QLabel *makeTitle(const QString &text)
{
    return makeLabel(text, "font-size: 22px; font-weight: bold; color: #0f172a;");
}

// Белая карточка со скруглением (как delegate Rectangle в QML)
QFrame *makeCard(int height)
{
    auto *card = new QFrame;
    card->setObjectName("card");
    card->setFixedHeight(height);
    card->setStyleSheet("QFrame#card { background: #ffffff; border: 1px solid #e2e8f0; border-radius: 8px; }");
    return card;
}

QPushButton *makeNavButton(const QString &text, bool sub)
{
    auto *b = new QPushButton(text);
    b->setObjectName(sub ? "subnav" : "nav");
    b->setCheckable(true);
    b->setCursor(Qt::PointingHandCursor);
    b->setFixedHeight(sub ? 32 : 36);
    return b;
}

QWidget *makeSectionHeader(const QString &text)
{
    auto *w = new QWidget;
    w->setFixedHeight(36);
    auto *l = new QHBoxLayout(w);
    l->setContentsMargins(8, 0, 8, 0);
    l->addWidget(makeLabel(text, "font-size: 13px; font-weight: bold; color: #1e293b;"));
    l->addStretch();
    l->addWidget(makeLabel("︿", "font-size: 10px; color: #64748b;"));
    return w;
}

const HallStyle *hallStyleFor(const QString &hall)
{
    for (const HallStyle &hs : halls())
        if (hs.name == hall.trimmed()) return &hs;
    return nullptr;
}

QString monthNom(int m)
{
    static const QStringList l = {"Январь", "Февраль", "Март", "Апрель", "Май", "Июнь", "Июль",
                                  "Август", "Сентябрь", "Октябрь", "Ноябрь", "Декабрь"};
    return l.value(m - 1);
}

QString monthGen(int m)
{
    static const QStringList l = {"января", "февраля", "марта", "апреля", "мая", "июня", "июля",
                                  "августа", "сентября", "октября", "ноября", "декабря"};
    return l.value(m - 1);
}

QString fmtDate(const QVariant &v)
{
    const QDate d = v.toDate();
    return d.isValid() ? d.toString("dd.MM.yyyy") : v.toString();
}

void setSearchFields(QWidget *card, std::initializer_list<QPair<int, QString>> fields)
{
    for (const auto &field : fields)
        card->setProperty(qPrintable(QString("search_%1").arg(field.first)), field.second);
}

} // namespace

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
         {tr("Режиссёр"), Qt::UserRole + 2}}));                  // 1
    m_stack->addWidget(buildListPage(tr("Труппа актеров"), m_actorsLayout,
        makeAction(tr("+ Добавить актера"), m_user.isAdmin(), &MainWindow::openAddActor),
        tr("Поиск по ФИО, телефону или ID…"),
        {{tr("ФИО"), Qt::UserRole}, {tr("Телефон"), Qt::UserRole + 1},
         {tr("ID"), Qt::UserRole + 2}}));                                // 2
    m_stack->addWidget(buildListPage(tr("Учет реквизита"), m_requisiteLayout,
        makeAction(tr("+ Добавить реквизит"), m_user.canAddRequisite(), &MainWindow::openAddRequisite),
        tr("Поиск по названию, состоянию, инвентарному коду…"),
        {{tr("Название"), Qt::UserRole}, {tr("Состояние"), Qt::UserRole + 1},
         {tr("Инвентарный код"), Qt::UserRole + 2}}));                         // 3
    m_stack->addWidget(buildListPage(tr("Мои роли"), m_myRolesLayout, nullptr,
        tr("Поиск по роли, спектаклю или составу…"),
        {{tr("Роль"), Qt::UserRole}, {tr("Спектакль"), Qt::UserRole + 1},
         {tr("Состав"), Qt::UserRole + 2}})); // 4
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
                                          {tr("Причина"), Qt::UserRole + 2}})); // 5
    const QList<QPair<QString, int>> personnelSearchFields = {
        {tr("ФИО"), Qt::UserRole}, {tr("Должность"), Qt::UserRole + 1},
        {tr("Отдел"), Qt::UserRole + 2}
    };
    m_stack->addWidget(buildListPage(tr("Администрация театра"), m_administrationLayout, nullptr,
        tr("Поиск по ФИО, должности, отделу или телефону…"), personnelSearchFields)); // 6
    m_stack->addWidget(buildListPage(tr("Технический персонал"), m_techStaffLayout, nullptr,
        tr("Поиск по ФИО, должности, отделу или телефону…"), personnelSearchFields)); // 7
    m_stack->addWidget(buildListPage(tr("Залы и локации"), m_hallsLayout));                  // 8
    m_stack->addWidget(buildListPage(tr("Настройки"), m_settingsLayout));                    // 9
    root->addWidget(m_stack, 1);

    setCentralWidget(central);

    // Первая доступная роли страница + загрузка данных только доступных разделов
    int first = -1;
    for (int i = 0; i <= static_cast<int>(Page::Settings); ++i) {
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
    if (m_user.canOpen(Page::Schedule)) {
        menu->addWidget(makeSectionHeader("📅  Расписание театра"));
        addSubRow(addTab("Месяц", pid(Page::Schedule), true));
        addSubRow(addTab("Неделя", kWeekMode, true));
        addSubRow(addTab("День", kDayMode, true));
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
// Страницы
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

// ---------------------------------------------------------------------------
// Загрузка данных
// ---------------------------------------------------------------------------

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

    // Правая кнопка мыши: смена стадии подготовки (только администратор)
    auto attachStatusMenu = [this](QFrame *card, const QVariantMap &show) {
        if (!m_user.canEditSchedule()) return;
        card->setContextMenuPolicy(Qt::CustomContextMenu);
        card->setToolTip(tr("Правая кнопка мыши — сменить стадию подготовки"));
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
    };

    for (const QVariantMap &show : shows) {
        const QString hall = show["hall"].toString().trimmed();
        const QString st = show["status"].toString().trimmed();

        if (m_scheduleMode == ScheduleMode::Day) {
            // Режим «День»: список по времени
            auto *card = makeCard(58);
            auto *row = new QHBoxLayout(card);
            row->setContentsMargins(16, 8, 16, 8);
            row->setSpacing(16);

            auto *time = makeLabel(show["time"].toString(),
                                   "font-size: 15px; font-weight: bold; color: #1d4ed8; border: none;");
            time->setFixedWidth(60);
            row->addWidget(time);

            row->addWidget(makeLabel(show["title"].toString(),
                                     "font-size: 14px; font-weight: bold; color: #1e293b; border: none;"), 1);

            if (!st.isEmpty())
                row->addWidget(makeLabel(st, "font-size: 12px; color: #64748b; border: none;"));

            const HallStyle *hs = hallStyleFor(hall);
            row->addWidget(makeLabel(hall,
                                     QString("background: %1; border: 1px solid %2; border-radius: 6px;"
                                             "padding: 3px 10px; font-size: 12px; font-weight: bold; color: %3;")
                                         .arg(hs ? hs->bg : "#f1f5f9", hs ? hs->border : "#e2e8f0",
                                              hs ? hs->title : "#334155")));
            attachStatusMenu(card, show);
            m_scheduleLayout->addWidget(card);
            continue;
        }

        // Режимы «Месяц» и «Неделя»: строка = дата, три колонки по залам
        auto *card = makeCard(54);
        auto *row = new QHBoxLayout(card);
        row->setContentsMargins(6, 6, 6, 6);
        row->setSpacing(12);

        auto *date = makeLabel(show["date"].toString(),
                               "font-size: 11px; font-weight: bold; color: #dc2626; border: none;");
        date->setFixedWidth(60);
        date->setAlignment(Qt::AlignCenter);
        row->addWidget(date);

        for (const HallStyle &hs : halls()) {
            auto *cell = new QFrame;
            cell->setObjectName("cell");

            if (hall == hs.name) {
                cell->setStyleSheet(QString("QFrame#cell { background: %1; border: 1px solid %2; border-radius: 6px; }")
                                        .arg(hs.bg, hs.border));
                auto *cl = new QVBoxLayout(cell);
                cl->setContentsMargins(10, 0, 0, 0);
                cl->setSpacing(1);
                cl->addWidget(makeLabel(show["title"].toString(),
                                        QString("font-size: 12px; font-weight: bold; color: %1; border: none;")
                                            .arg(hs.title)));
                cl->addWidget(makeLabel(st.isEmpty() ? show["time"].toString()
                                                     : show["time"].toString() + " · " + st,
                                        QString("font-size: 10px; color: %1; border: none;").arg(hs.time)));
            } else {
                cell->setStyleSheet("QFrame#cell { background: #f8fafc; border: none; border-radius: 6px; }");
            }
            row->addWidget(cell, 1);
        }

        attachStatusMenu(card, show);
        m_scheduleLayout->addWidget(card);
    }

    if (shows.isEmpty())
        addEmptyHint(m_scheduleLayout, tr("На выбранный период событий нет."));

    m_scheduleLayout->addStretch();
}

void MainWindow::refreshSpectacles()
{
    clearLayout(m_spectaclesLayout);
    const QVariantList items = m_db->getRepertoireList();

    for (const QVariant &v : items) {
        const QVariantMap m = v.toMap();
        auto *card = makeCard(60);
        setSearchFields(card, {{Qt::UserRole, m["title"].toString()},
                              {Qt::UserRole + 1, m["genre"].toString()},
                              {Qt::UserRole + 2, m["director"].toString()}});
        auto *row = new QHBoxLayout(card);
        row->setContentsMargins(16, 16, 16, 16);
        row->setSpacing(16);

        row->addWidget(makeLabel(m["title"].toString(), 
                                 "font-size: 14px; font-weight: bold; color: #1e293b; border: none;"), 1);
        row->addWidget(makeLabel(tr("Длительность: %1 мин.").arg(m["duration"].toInt()),
                                 "font-size: 12px; color: #64748b; border: none;"));

        auto *age = makeLabel(m["ageRating"].toString(),
                              "background: #eff6ff; border: none; border-radius: 6px;"
                              "font-size: 12px; font-weight: bold; color: #3b82f6;");
        age->setFixedSize(40, 24);
        age->setAlignment(Qt::AlignCenter);
        row->addWidget(age);

        m_spectaclesLayout->addWidget(card);
    }

    if (items.isEmpty())
        addEmptyHint(m_spectaclesLayout, tr("Список спектаклей из базы пуст."));

    m_spectaclesLayout->addStretch();
    applyListSearch(m_spectaclesLayout);
}

void MainWindow::refreshActors()
{
    clearLayout(m_actorsLayout);
    const QVariantList items = m_db->getActorsList();

    for (const QVariant &v : items) {
        const QVariantMap m = v.toMap();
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

        m_actorsLayout->addWidget(card);
    }

    if (items.isEmpty())
        addEmptyHint(m_actorsLayout, tr("Список актеров из базы пуст."));

    m_actorsLayout->addStretch();
    applyListSearch(m_actorsLayout);
}

void MainWindow::refreshRequisite()
{
    clearLayout(m_requisiteLayout);
    const QVariantList items = m_db->getRequisiteList();

    for (const QVariant &v : items) {
        const QVariantMap m = v.toMap();
        auto *card = makeCard(60);
        setSearchFields(card, {{Qt::UserRole, m["name"].toString()},
                              {Qt::UserRole + 1, m["status"].toString()},
                              {Qt::UserRole + 2, QString::number(m["code"].toInt())}});
        auto *row = new QHBoxLayout(card);
        row->setContentsMargins(16, 16, 16, 16);
        row->setSpacing(16);

        row->addWidget(makeLabel(m["name"].toString(),
                                 "font-size: 14px; font-weight: bold; color: #1e293b; border: none;"), 1);
        row->addWidget(makeLabel(tr("Статус: %1").arg(m["status"].toString()),
                                 "font-size: 12px; font-weight: bold; color: #d97706; border: none;"));
        row->addWidget(makeLabel(tr("Кол-во: %1 шт.").arg(m["count"].toInt()),
                                 "font-size: 12px; color: #64748b; border: none;"));

        m_requisiteLayout->addWidget(card);
    }

    if (items.isEmpty())
        addEmptyHint(m_requisiteLayout, tr("Список реквизита из базы пуст."));

    m_requisiteLayout->addStretch();
    applyListSearch(m_requisiteLayout);
}

void MainWindow::refreshMyRoles()
{
    clearLayout(m_myRolesLayout);
    const QVariantList items = m_db->getMyAssignments(m_user.actorId);

    for (const QVariant &v : items) {
        const QVariantMap m = v.toMap();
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

        m_myRolesLayout->addWidget(card);
    }

    if (items.isEmpty())
        addEmptyHint(m_myRolesLayout, tr("Вам пока не назначено ролей."));

    m_myRolesLayout->addStretch();
    applyListSearch(m_myRolesLayout);
}

void MainWindow::refreshRequests()
{
    clearLayout(m_requestsLayout);
    const QVariantList items = m_db->getRequestsList(m_user.seesAllRequests() ? -1 : m_user.staffId);

    for (const QVariant &v : items) {
        const QVariantMap m = v.toMap();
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


        m_requestsLayout->addWidget(card);
    }

    if (items.isEmpty())
        addEmptyHint(m_requestsLayout, tr("Заявок пока нет."));

    m_requestsLayout->addStretch();
    applyListSearch(m_requestsLayout);
}

// Список сотрудников: mode 1 - администрация, 2 - технический персонал
void MainWindow::fillPersonnel(QVBoxLayout *layout, int mode, const QString &emptyText)
{
    clearLayout(layout);
    const QVariantList items = m_db->getPersonnel(mode);

    for (const QVariant &v : items) {
        const QVariantMap m = v.toMap();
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
        layout->addWidget(card);
    }

    if (items.isEmpty())
        addEmptyHint(layout, emptyText);
    layout->addStretch();
    applyListSearch(layout);
}

void MainWindow::refreshAdministration()
{
    fillPersonnel(m_administrationLayout, 1, tr("Сотрудников администрации в базе нет."));
}

void MainWindow::refreshTechStaff()
{
    fillPersonnel(m_techStaffLayout, 2, tr("Сотрудников технического персонала в базе нет."));
}

void MainWindow::refreshHalls()
{
    clearLayout(m_hallsLayout);
    const QVariantList items = m_db->getHallsOverview();

    for (const QVariant &v : items) {
        const QVariantMap m = v.toMap();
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

        m_hallsLayout->addWidget(card);
    }

    if (items.isEmpty())
        addEmptyHint(m_hallsLayout, tr("Данные о залах недоступны."));
    m_hallsLayout->addStretch();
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

// ---------------------------------------------------------------------------
// Слоты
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

// ---------------------------------------------------------------------------
// Формы добавления (все проверки правил БД выполняет DatabaseManager)
// ---------------------------------------------------------------------------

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
