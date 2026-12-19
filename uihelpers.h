#ifndef UIHELPERS_H
#define UIHELPERS_H

// Небольшие строительные блоки интерфейса, общие для mainwindow*.cpp.
// Раньше лежали в анонимном пространстве имён mainwindow.cpp.

#include "domain.h"

#include <QDate>
#include <QDateTime>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QList>
#include <QPair>
#include <QMessageBox>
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

enum class ButtonKind { Primary, Edit, Delete };

// Кнопки карточек: один стиль вместо десятков одинаковых inline-строк
inline QPushButton *makeButton(const QString &text, ButtonKind kind = ButtonKind::Primary)
{
    auto *b = new QPushButton(text);
    b->setCursor(Qt::PointingHandCursor);
    const QString common = "border-radius: 6px; padding: 4px 10px;";
    switch (kind) {
    case ButtonKind::Edit:
        b->setStyleSheet("QPushButton { border: 1px solid #bfdbfe;" + common +
                         "color: #1d4ed8; background: #ffffff; }"
                         "QPushButton:hover { background: #eff6ff; }");
        break;
    case ButtonKind::Delete:
        b->setStyleSheet("QPushButton { border: 1px solid #fecaca;" + common +
                         "color: #dc2626; background: #ffffff; }"
                         "QPushButton:hover { background: #fef2f2; }");
        break;
    case ButtonKind::Primary:
        b->setStyleSheet("QPushButton { border: 1px solid #bfdbfe;" + common +
                         "color: #1d4ed8; background: #e0e7ff; }"
                         "QPushButton:hover { background: #dbeafe; }");
        break;
    }
    return b;
}

inline bool confirmAction(QWidget *parent, const QString &title, const QString &text)
{
    return QMessageBox::question(parent, title, text) == QMessageBox::Yes;
}

// Надпись, прозрачная для мыши: клик доходит до родительской карточки
inline QLabel *makeTransparentLabel(const QString &text, const QString &css)
{
    auto *l = makeLabel(text, css);
    l->setAttribute(Qt::WA_TransparentForMouseEvents);
    return l;
}

inline QDateTime parseShowDateTime(const QString &date, const QString &time)
{
    return QDateTime(QDate::fromString(date, dom::DateFmt), QTime::fromString(time, dom::TimeFmt));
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
