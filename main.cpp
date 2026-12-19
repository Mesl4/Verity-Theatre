#include <QApplication>
#include <QMessageBox>
#include "databasemanager.h"
#include "logindialog.h"
#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    DatabaseManager dbManager;
    if (!dbManager.connectToDatabase()) {
        QMessageBox::critical(nullptr, QObject::tr("Verity"),
                              QObject::tr("Не удалось подключиться к базе данных.\n"
                                          "Вход невозможен."));
        return 1;
    }

    // Явное приведение статусов реквизита в соответствие со связями (после обновления схемы)
    dbManager.syncRequisiteStatuses();

    // Цикл: вход -> работа -> (выход из учетной записи -> снова вход)
    while (true) {
        LoginDialog login(&dbManager);
        if (login.exec() != QDialog::Accepted)
            return 0;

        MainWindow window(&dbManager, login.user());
        bool logout = false;
        QObject::connect(&window, &MainWindow::logoutRequested, [&] {
            logout = true;
            window.close();
        });
        window.show();
        app.exec();

        if (!logout)
            break;
    }
    return 0;
}
