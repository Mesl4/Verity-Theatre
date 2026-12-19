#include "formdialog.h"
#include "dialogstyle.h"

#include <QComboBox>
#include <QDateEdit>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

FormDialog::FormDialog(const QString &title, QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(title);
    setModal(true);
    setMinimumWidth(440);
    setStyleSheet(dialogStyleSheet());

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(20, 20, 20, 20);
    root->setSpacing(10);

    auto *titleLabel = new QLabel(title);
    titleLabel->setStyleSheet("font-size: 18px; font-weight: bold; color: #0f172a;");
    root->addWidget(titleLabel);

    m_fields = new QVBoxLayout;
    m_fields->setSpacing(4);
    root->addLayout(m_fields);

    m_error = new QLabel;
    m_error->setWordWrap(true);
    m_error->setStyleSheet("font-size: 12px; font-weight: 600; color: #b91c1c;"
                           "background: #fef2f2; border: 1px solid #fecaca;"
                           "border-radius: 6px; padding: 6px 8px;");
    m_error->hide();
    root->addWidget(m_error);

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
    connect(save, &QPushButton::clicked, this, &FormDialog::onSave);
}

void FormDialog::addRow(const QString &label, QWidget *field)
{
    auto *l = new QLabel(label);
    l->setStyleSheet("font-size: 11px; color: #64748b;");
    m_fields->addWidget(l);
    m_fields->addWidget(field);
    m_fields->addSpacing(6);
}

QLineEdit *FormDialog::addLine(const QString &label, const QString &placeholder)
{
    auto *e = new QLineEdit;
    e->setPlaceholderText(placeholder);
    addRow(label, e);
    return e;
}

QLineEdit *FormDialog::addLineValue(const QString &label, const QString &value,
                                    const QString &placeholder)
{
    auto *e = addLine(label, placeholder);
    e->setText(value);
    return e;
}

QComboBox *FormDialog::addCombo(const QString &label, const QStringList &items)
{
    auto *c = new QComboBox;
    c->addItems(items);
    addRow(label, c);
    return c;
}

QComboBox *FormDialog::addComboValue(const QString &label, const QStringList &items,
                                     const QString &current)
{
    auto *c = addCombo(label, items);
    const int index = c->findText(current);
    if (index >= 0) c->setCurrentIndex(index);
    return c;
}

QSpinBox *FormDialog::addSpin(const QString &label, int min, int max, int value)
{
    auto *s = new QSpinBox;
    s->setRange(min, max);
    s->setValue(value);
    addRow(label, s);
    return s;
}

QDateEdit *FormDialog::addDate(const QString &label, const QDate &value, const QDate &min, const QDate &max)
{
    auto *d = new QDateEdit;
    d->setDisplayFormat("yyyy-MM-dd");
    d->setCalendarPopup(true);
    d->setDateRange(min, max);
    d->setDate(value);
    addRow(label, d);
    return d;
}

void FormDialog::onSave()
{
    const QString err = m_submit ? m_submit() : QString();
    if (err.isEmpty()) {
        accept();
        return;
    }
    m_error->setText(err);
    m_error->show();
}
