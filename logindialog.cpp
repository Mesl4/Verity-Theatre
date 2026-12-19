#include "logindialog.h"
#include "databasemanager.h"
#include "dialogstyle.h"

#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

LoginDialog::LoginDialog(DatabaseManager *db, QWidget *parent)
    : QDialog(parent), m_db(db)
{
    setWindowTitle(tr("Verity — Вход"));
    setFixedWidth(380);
    setStyleSheet(dialogStyleSheet() +
                  "QDialog { background: #f4f7fb; }"
                  "QPushButton#enter { background: #3b82f6; color: #ffffff; font-weight: 600;"
                  "   border: 1px solid #3b82f6; border-radius: 7px; padding: 10px; }"
                  "QPushButton#enter:hover { background: #2563eb; }");

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 24, 24, 24);
    root->setSpacing(12);

    auto *logo = new QLabel("🎭");
    logo->setAlignment(Qt::AlignCenter);
    logo->setStyleSheet("font-size: 36px;");
    root->addWidget(logo);

    auto *title = new QLabel(tr("The Theatre Portal"));
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet("font-size: 20px; font-weight: bold; color: #000000;");
    root->addWidget(title);

    auto *sub = new QLabel(tr("Войдите в свою учетную запись"));
    sub->setAlignment(Qt::AlignCenter);
    sub->setStyleSheet("font-size: 12px; color: #000000;");
    root->addWidget(sub);
    root->addSpacing(8);

    auto hint = [](const QString &t) {
        auto *l = new QLabel(t);
        l->setStyleSheet("font-size: 11px; color: #000000;");
        return l;
    };

    root->addWidget(hint(tr("Логин")));
    m_login = new QLineEdit;
    root->addWidget(m_login);

    root->addWidget(hint(tr("Пароль")));
    m_password = new QLineEdit;
    m_password->setEchoMode(QLineEdit::Password);
    root->addWidget(m_password);

    m_error = new QLabel;
    m_error->setWordWrap(true);
    m_error->setStyleSheet("font-size: 12px; color: #dc2626;");
    m_error->hide();
    root->addWidget(m_error);

    auto *enter = new QPushButton(tr("Войти"));
    enter->setObjectName("enter");
    enter->setDefault(true);
    root->addWidget(enter);

    connect(enter, &QPushButton::clicked, this, &LoginDialog::tryLogin);
    connect(m_login, &QLineEdit::returnPressed, m_password, qOverload<>(&QLineEdit::setFocus));
    connect(m_password, &QLineEdit::returnPressed, this, &LoginDialog::tryLogin);

    m_login->setFocus();
}

void LoginDialog::tryLogin()
{
    if (m_login->text().trimmed().isEmpty() || m_password->text().isEmpty()) {
        m_error->setText(tr("Введите логин и пароль."));
        m_error->show();
        return;
    }

    UserInfo info;
    if (m_db->authenticate(m_login->text(), m_password->text(), info)) {
        m_user = info;
        accept();
        return;
    }

    m_password->clear();
    m_error->setText(tr("Неверный логин или пароль."));
    m_error->show();
    m_password->setFocus();
}
