#ifndef LOGINDIALOG_H
#define LOGINDIALOG_H

#include <QDialog>
#include "usersession.h"

class DatabaseManager;
class QLineEdit;
class QLabel;

class LoginDialog : public QDialog
{
    Q_OBJECT
public:
    explicit LoginDialog(DatabaseManager *db, QWidget *parent = nullptr);
    UserInfo user() const { return m_user; }

private slots:
    void tryLogin();

private:
    DatabaseManager *m_db;
    QLineEdit *m_login;
    QLineEdit *m_password;
    QLabel *m_error;
    UserInfo m_user;
};

#endif // LOGINDIALOG_H
