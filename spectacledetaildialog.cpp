#include "spectacledetaildialog.h"
#include "databasemanager.h"
#include "dialogstyle.h"
#include "uihelpers.h"

#include <QAbstractItemView>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QVariantMap>

SpectacleDetailDialog::SpectacleDetailDialog(int spectacleId, const QString &title,
                                             DatabaseManager *db, QWidget *parent)
    : QDialog(parent), m_db(db)
{
    setWindowTitle(tr("%1 — состав и обеспечение").arg(title));
    setModal(true);
    resize(760, 460);
    setStyleSheet(dialogStyleSheet());

    auto *root = new QVBoxLayout(this);
    auto *tabs = new QTabWidget(this);

    auto *rolesTable = new QTableWidget(this);
    rolesTable->setColumnCount(4);
    rolesTable->setHorizontalHeaderLabels(
        {tr("Роль"), tr("Тип состава"), tr("Актёр"), tr("Утверждено")});
    fillTable(rolesTable, m_db->getSpectacleRoles(spectacleId),
              {"role", "cast", "actor", "approved"});
    tabs->addTab(rolesTable, tr("Роли и назначения"));

    auto *reqTable = new QTableWidget(this);
    reqTable->setColumnCount(6);
    reqTable->setHorizontalHeaderLabels(
        {tr("Код"), tr("Реквизит"), tr("Состояние"), tr("Кол-во"),
         tr("Место на сцене"), tr("Ценность")});
    fillTable(reqTable, m_db->getSpectacleRequisite(spectacleId),
              {"code", "name", "status", "count", "place", "value"});
    tabs->addTab(reqTable, tr("Обеспечение реквизитом"));

    root->addWidget(tabs);

    auto *close = new QPushButton(tr("Закрыть"));
    close->setObjectName("cancel");
    connect(close, &QPushButton::clicked, this, &QDialog::reject);
    auto *btnRow = new QHBoxLayout;
    btnRow->addStretch();
    btnRow->addWidget(close);
    root->addLayout(btnRow);
}

void SpectacleDetailDialog::fillTable(QTableWidget *table, const QVariantList &items,
                                      const QStringList &keys)
{
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->verticalHeader()->setVisible(false);
    table->horizontalHeader()->setStretchLastSection(true);

    if (items.isEmpty()) {
        table->setRowCount(1);
        table->setSpan(0, 0, 1, table->columnCount());
        auto *empty = new QTableWidgetItem(tr("Нет записей"));
        empty->setTextAlignment(Qt::AlignCenter);
        table->setItem(0, 0, empty);
        return;
    }

    table->setRowCount(items.size());
    for (int row = 0; row < items.size(); ++row) {
        const QVariantMap item = items.at(row).toMap();
        for (int col = 0; col < keys.size(); ++col) {
            const QString key = keys.at(col);
            QString text;
            if (key == "approved")
                text = fmtDate(item.value(key));
            else if (key == "value")
                text = QString::number(item.value(key).toDouble(), 'f', 2);
            else
                text = item.value(key).toString();

            auto *cell = new QTableWidgetItem(text);
            cell->setFlags(cell->flags() & ~Qt::ItemIsEditable);
            table->setItem(row, col, cell);
        }
    }
    table->resizeColumnsToContents();
}
