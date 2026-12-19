#ifndef SPECTACLEDETAILDIALOG_H
#define SPECTACLEDETAILDIALOG_H

#include <QDialog>
#include <QVariantList>

class DatabaseManager;
class QTableWidget;

// Окно спектакля: роли с назначениями и реквизит, закреплённый за спектаклем.
// Доступно по клику на карточку в расписании; обе вкладки редактируемы.
class SpectacleDetailDialog : public QDialog
{
    Q_OBJECT
public:
    SpectacleDetailDialog(int spectacleId, const QString &title, DatabaseManager *db,
                          bool editable = true, QWidget *parent = nullptr);

private:
    void fillTable(QTableWidget *table, const QVariantList &items, const QStringList &keys);
    void reload();

    DatabaseManager *m_db;
    int m_spectacleId;
    bool m_editable;
    QVariantList m_roles;
    QVariantList m_requisites;
    QTableWidget *m_rolesTable = nullptr;
    QTableWidget *m_reqTable = nullptr;
};

#endif // SPECTACLEDETAILDIALOG_H
