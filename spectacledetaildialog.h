#ifndef SPECTACLEDETAILDIALOG_H
#define SPECTACLEDETAILDIALOG_H

#include <QDialog>
#include <QVariantList>

class DatabaseManager;
class QTableWidget;

// Окно со списком ролей/назначений и реквизитом, закреплённым за спектаклем
class SpectacleDetailDialog : public QDialog
{
    Q_OBJECT
public:
    SpectacleDetailDialog(int spectacleId, const QString &title, DatabaseManager *db,
                          QWidget *parent = nullptr);

private:
    void fillTable(QTableWidget *table, const QVariantList &items, const QStringList &keys);

    DatabaseManager *m_db;
};

#endif // SPECTACLEDETAILDIALOG_H
