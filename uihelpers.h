#ifndef UIHELPERS_H
#define UIHELPERS_H

// Небольшие строительные блоки интерфейса, общие для mainwindow*.cpp.
// Раньше лежали в анонимном пространстве имён mainwindow.cpp.

#include <QDate>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QList>
#include <QPair>
#include <QPushButton>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QWidget>
#include <QtGlobal>
#include <initializer_list>

struct HallStyle {
    QString name, bg, border, title, time;
};

inline const QList<HallStyle> &halls()
{
    static const QList<HallStyle> list = {
        {"Основной",  "#dbeafe", "#bfdbfe", "#1e3a8a", "#3b82f6"},
        {"Камерный",  "#fef3c7", "#fde68a", "#78350f", "#d97706"},
        {"Колонный",  "#dcfce7", "#bbf7d0", "#14532d", "#16a34a"},
    };
    return list;
}

inline QLabel *makeLabel(const QString &text, const QString &css)
{
    auto *l = new QLabel(text);
    l->setStyleSheet(css);
    return l;
}

inline QLabel *makeTitle(const QString &text)
{
    return makeLabel(text, "font-size: 22px; font-weight: bold; color: #0f172a;");
}

// Белая карточка со скруглением (как delegate Rectangle в QML)
inline QFrame *makeCard(int height)
{
    auto *card = new QFrame;
    card->setObjectName("card");
    card->setFixedHeight(height);
    card->setStyleSheet("QFrame#card { background: #ffffff; border: 1px solid #e2e8f0; border-radius: 8px; }");
    return card;
}

inline QPushButton *makeNavButton(const QString &text, bool sub)
{
    auto *b = new QPushButton(text);
    b->setObjectName(sub ? "subnav" : "nav");
    b->setCheckable(true);
    b->setCursor(Qt::PointingHandCursor);
    b->setFixedHeight(sub ? 32 : 36);
    return b;
}

inline QWidget *makeSectionHeader(const QString &text)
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

inline const HallStyle *hallStyleFor(const QString &hall)
{
    for (const HallStyle &hs : halls())
        if (hs.name == hall.trimmed()) return &hs;
    return nullptr;
}

inline QString monthNom(int m)
{
    static const QStringList l = {"Январь", "Февраль", "Март", "Апрель", "Май", "Июнь", "Июль",
                                  "Август", "Сентябрь", "Октябрь", "Ноябрь", "Декабрь"};
    return l.value(m - 1);
}

inline QString monthGen(int m)
{
    static const QStringList l = {"января", "февраля", "марта", "апреля", "мая", "июня", "июля",
                                  "августа", "сентября", "октября", "ноября", "декабря"};
    return l.value(m - 1);
}

inline QString fmtDate(const QVariant &v)
{
    const QDate d = v.toDate();
    return d.isValid() ? d.toString("dd.MM.yyyy") : v.toString();
}

// Поля, по которым будет работать поиск в карточке
inline void setSearchFields(QWidget *card, std::initializer_list<QPair<int, QString>> fields)
{
    for (const auto &field : fields)
        card->setProperty(qPrintable(QString("search_%1").arg(field.first)), field.second);
}

#endif // UIHELPERS_H
