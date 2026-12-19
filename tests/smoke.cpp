#include "mainwindow.h"
#include "databasemanager.h"
#include "spectacledetaildialog.h"
#include <QPixmap>
#include <QApplication>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QComboBox>
#include <QScrollArea>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QDebug>
#include <cstdlib>
#include <cstdio>

void check(bool result, const char *message)
{
    if (!result) {
        std::fprintf(stderr, "FAIL: %s\\n", message);
        std::fflush(stderr);
        std::exit(1);
    }
}

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    if (argc > 1) {
        DatabaseManager shotDb;
        SpectacleDetailDialog shot(1, QString::fromUtf8("Тест"), &shotDb);
        shot.show();
        app.processEvents();
        shot.grab().save(QString::fromLocal8Bit(argv[1]));
        return 0;
    }
    DatabaseManager db;
    UserInfo admin;
    admin.role = Role::Admin;
    MainWindow window(&db, admin);
    window.show();
    app.processEvents();
    check(QMetaObject::invokeMethod(&window, "onTabChanged", Q_ARG(int, 1)), "Open searchable page");
    app.processEvents();
    const auto fields = window.findChildren<QLineEdit *>("listSearch");
    const auto filters = window.findChildren<QComboBox *>("listSearchFilter");
    check(fields.size() == 7, "Seven searchable pages");
    check(filters.size() == 7, "Seven search-field selectors");
    for (auto *f : filters) check(f->count() <= 3, "At most three search categories");
    QLineEdit *field = nullptr;
    for (auto *f : fields) {
        if (f->placeholderText().startsWith(QString::fromUtf8("Поиск по названию, жанру")))
            field = f;
    }
    check(field != nullptr, "Spectacles search field found");
    auto *page = field->parentWidget();
    auto *filter = page->findChild<QComboBox *>("listSearchFilter");
    check(filter && filter->count() == 3, "Search has no all-fields option");
    auto *scroll = page->findChild<QScrollArea *>();
    auto *layout = qobject_cast<QVBoxLayout *>(scroll->widget()->layout());
    while (auto *item = layout->takeAt(0)) {
        delete item->widget();
        delete item;
    }
    auto addCard = [layout](const QString &title, const QString &genre, const QString &director) {
        auto *card = new QFrame;
        card->setObjectName("card");
        card->setProperty("search_256", title);      // Qt::UserRole
        card->setProperty("search_257", genre);      // Qt::UserRole + 1
        card->setProperty("search_258", director);   // Qt::UserRole + 2
        auto *row = new QVBoxLayout(card);
        row->addWidget(new QLabel(title));
        row->addWidget(new QLabel(genre));
        row->addWidget(new QLabel(director));
        layout->addWidget(card);
        return card;
    };
    auto *first = addCard(QString::fromUtf8("Актёр Иванов"), QString::fromUtf8("Драма"),
                          QString::fromUtf8("Основной состав 12+"));
    auto *second = addCard(QString::fromUtf8("Алиса в Стране чудес"), QString::fromUtf8("Сказка"),
                           QString::fromUtf8("Запасной состав 6+"));
    layout->addStretch();
    field->setText(QString::fromUtf8("  АКТЕР  "));   // категория 0 — «Название»
    check(!first->isHidden() && second->isHidden(), "Case, yo/e and spaces in the selected field");
    filter->setCurrentIndex(1);                     // «Жанр»
    check(first->isHidden() && second->isHidden(), "Selected category limits searchable fields");
    filter->setCurrentIndex(2);                     // «Режиссёр»
    field->setText(QString::fromUtf8("основной"));
    check(!first->isHidden() && second->isHidden(), "Changing category re-applies search");
    filter->setCurrentIndex(0);
    field->setText("[.*]");
    check(first->isHidden() && second->isHidden(), "Special characters are literal");
    bool noResults = false;
    for (auto *label : page->findChildren<QLabel *>())
        if (!label->isHidden() && label->text().startsWith(QString::fromUtf8("Ничего не найдено")))
            noResults = true;
    check(noResults, "No-results message");
    field->clear();
    check(!first->isHidden() && !second->isHidden(), "Clear restores cards");
    field->setText("   ");
    check(!first->isHidden() && !second->isHidden(), "Whitespace is empty search");
    field->setText(QString::fromUtf8("алиса"));
    fields.at(1)->setText(QString::fromUtf8("Иванов"));
    check(field->text() == QString::fromUtf8("алиса"), "Independent page queries");
    check(QMetaObject::invokeMethod(&window, "onTabChanged", Q_ARG(int, 1)), "Refresh page");
    check(field->text() == QString::fromUtf8("алиса"), "Refresh preserves query");
    bool refreshedEmptyHint = false;
    for (auto *label : scroll->widget()->findChildren<QLabel *>())
        if (label->text().contains(QString::fromUtf8("спектаклей из базы пуст")))
            refreshedEmptyHint = true;
    check(refreshedEmptyHint, "Empty-list hint is recreated on refresh");
    qInfo() << "PASS: all search smoke checks";
    return 0;
}
