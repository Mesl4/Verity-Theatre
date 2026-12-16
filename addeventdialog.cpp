#include "addeventdialog.h"
#include "dialogstyle.h"

#include <QComboBox>
#include <QDateEdit>
#include <QTimeEdit>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>

namespace {
QLabel *fieldLabel(const QString &text)
{
    auto *l = new QLabel(text);
    l->setStyleSheet("font-size: 11px; color: #64748b;");
    return l;
}
}

AddEventDialog::AddEventDialog(const QStringList &spectacles, QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Добавить новое событие"));
    setModal(true);
    setFixedWidth(440);
    setStyleSheet(dialogStyleSheet());

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(20, 20, 20, 20);
    root->setSpacing(16);

    auto *title = new QLabel(tr("Добавить новое событие"));
    title->setStyleSheet("font-size: 18px; font-weight: bold; color: #0f172a;");
    root->addWidget(title);

    // Спектакль
    root->addWidget(fieldLabel(tr("Спектакль")));
    m_spectacleCombo = new QComboBox;
    m_spectacleCombo->addItems(spectacles);
    root->addWidget(m_spectacleCombo);

    // Дата + Время
    auto *dtRow = new QHBoxLayout;
    dtRow->setSpacing(12);

    auto *dateCol = new QVBoxLayout;
    dateCol->setSpacing(4);
    dateCol->addWidget(fieldLabel(tr("Дата")));
    m_dateEdit = new QDateEdit(QDate::currentDate());
    m_dateEdit->setDisplayFormat("yyyy-MM-dd");
    m_dateEdit->setCalendarPopup(true);
    m_dateEdit->setMinimumDate(QDate::currentDate());   // прошедшие даты выбрать нельзя
    dateCol->addWidget(m_dateEdit);
    dtRow->addLayout(dateCol, 1);

    auto *timeCol = new QVBoxLayout;
    timeCol->setSpacing(4);
    timeCol->addWidget(fieldLabel(tr("Время")));
    m_timeEdit = new QTimeEdit(QTime(19, 0));
    m_timeEdit->setDisplayFormat("HH:mm");
    m_timeEdit->setFixedWidth(100);
    timeCol->addWidget(m_timeEdit);
    dtRow->addLayout(timeCol);

    root->addLayout(dtRow);

    // Зал
    root->addWidget(fieldLabel(tr("Зал")));
    m_hallCombo = new QComboBox;
    m_hallCombo->addItems({"Основной", "Камерный", "Колонный"});
    root->addWidget(m_hallCombo);

    root->addStretch();

    // Кнопки
    auto *btnRow = new QHBoxLayout;
    btnRow->setSpacing(10);
    auto *cancel = new QPushButton(tr("Отмена"));
    cancel->setObjectName("cancel");
    auto *save = new QPushButton(tr("Сохранить"));
    save->setObjectName("save");
    save->setDefault(true);
    btnRow->addWidget(cancel, 1);
    btnRow->addWidget(save, 1);
    root->addLayout(btnRow);

    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(save, &QPushButton::clicked, this, &QDialog::accept);
}

QString AddEventDialog::spectacleName() const { return m_spectacleCombo->currentText(); }
QString AddEventDialog::date() const { return m_dateEdit->date().toString("yyyy-MM-dd"); }
QString AddEventDialog::time() const { return m_timeEdit->time().toString("HH:mm"); }
QString AddEventDialog::hall() const { return m_hallCombo->currentText(); }
