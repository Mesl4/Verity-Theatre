#include "spectacledetaildialog.h"
#include "databasemanager.h"
#include "dialogstyle.h"
#include "formdialog.h"
#include "uihelpers.h"

#include <QAbstractItemView>
#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QVariantMap>

SpectacleDetailDialog::SpectacleDetailDialog(int spectacleId, const QString &title,
                                             DatabaseManager *db, bool editable, QWidget *parent)
    : QDialog(parent), m_db(db), m_spectacleId(spectacleId), m_editable(editable)
{
    setWindowTitle(tr("%1 — состав и обеспечение").arg(title));
    setModal(true);
    resize(820, 500);
    setStyleSheet(dialogStyleSheet());

    auto *root = new QVBoxLayout(this);
    auto *tabs = new QTabWidget(this);

    // --- Вкладка «Роли и назначения» ---
    m_rolesTable = new QTableWidget(this);
    m_rolesTable->setColumnCount(4);
    m_rolesTable->setHorizontalHeaderLabels(
        {tr("Роль"), tr("Тип состава"), tr("Актёр"), tr("Утверждено")});
    auto *rolesPage = new QWidget(this);
    auto *rolesLayout = new QVBoxLayout(rolesPage);
    rolesLayout->addWidget(m_rolesTable);

    auto *addRoleBtn = new QPushButton(tr("Добавить роль"));
    addRoleBtn->setObjectName("save");
    auto *assignBtn = new QPushButton(tr("Назначить роль"));
    assignBtn->setObjectName("save");
    auto *unassignBtn = new QPushButton(tr("Снять назначение"));
    unassignBtn->setObjectName("cancel");
    auto *rolesButtons = new QHBoxLayout;
    rolesButtons->addWidget(addRoleBtn);
    rolesButtons->addWidget(assignBtn);
    rolesButtons->addWidget(unassignBtn);
    rolesButtons->addStretch();
    rolesLayout->addLayout(rolesButtons);
    tabs->addTab(rolesPage, tr("Роли и назначения"));

    // --- Вкладка «Обеспечение реквизитом» ---
    m_reqTable = new QTableWidget(this);
    m_reqTable->setColumnCount(6);
    m_reqTable->setHorizontalHeaderLabels(
        {tr("Код"), tr("Реквизит"), tr("Состояние"), tr("Кол-во"),
         tr("Место на сцене"), tr("Ценность")});
    auto *reqPage = new QWidget(this);
    auto *reqLayout = new QVBoxLayout(reqPage);
    reqLayout->addWidget(m_reqTable);

    auto *linkBtn = new QPushButton(tr("Добавить реквизит"));
    linkBtn->setObjectName("save");
    auto *unlinkBtn = new QPushButton(tr("Отвязать реквизит"));
    unlinkBtn->setObjectName("cancel");
    auto *reqButtons = new QHBoxLayout;
    reqButtons->addWidget(linkBtn);
    reqButtons->addWidget(unlinkBtn);
    reqButtons->addStretch();
    reqLayout->addLayout(reqButtons);
    tabs->addTab(reqPage, tr("Обеспечение реквизитом"));

    if (!m_editable) {
        addRoleBtn->hide();
        assignBtn->hide();
        unassignBtn->hide();
        linkBtn->hide();
        unlinkBtn->hide();
    }

    root->addWidget(tabs);

    auto *close = new QPushButton(tr("Закрыть"));
    close->setObjectName("cancel");
    connect(close, &QPushButton::clicked, this, &QDialog::reject);
    auto *btnRow = new QHBoxLayout;
    btnRow->addStretch();
    btnRow->addWidget(close);
    root->addLayout(btnRow);

    reload();

    // Добавить роль спектакля
    connect(addRoleBtn, &QPushButton::clicked, this, [this] {
        FormDialog dlg(tr("Новая роль спектакля"), this);
        auto *name = dlg.addLine(tr("Название роли"));
        auto *type = dlg.addCombo(tr("Тип роли"), {"Основная", "Дублер"});
        dlg.setSubmit([&]() -> QString {
            return m_db->addSpectacleRole(m_spectacleId, name->text(), type->currentText())
                       ? QString() : m_db->lastErrorMessage();
        });
        if (dlg.exec() == QDialog::Accepted) reload();
    });

    // Назначить роль
    connect(assignBtn, &QPushButton::clicked, this, [this] {
        const QVariantList actors = m_db->getActorsList();
        const QVariantList roles = m_db->getSpectacleRoleChoices(m_spectacleId);
        if (actors.isEmpty()) {
            QMessageBox::information(this, tr("Назначение роли"),
                                     tr("В базе нет актёров."));
            return;
        }
        if (roles.isEmpty()) {
            QMessageBox::information(this, tr("Назначение роли"),
                                     tr("У этого спектакля пока нет ролей. "
                                        "Нажмите «Добавить роль», затем назначьте актёра."));
            return;
        }

        FormDialog dlg(tr("Назначить роль"), this);
        auto *actor = dlg.addCombo(tr("Актёр"));
        for (const QVariant &v : actors) {
            const QVariantMap a = v.toMap();
            actor->addItem(a["name"].toString(), a["id"].toInt());
        }
        auto *role = dlg.addCombo(tr("Роль спектакля"));
        for (const QVariant &v : roles) {
            const QVariantMap r = v.toMap();
            role->addItem(r["role"].toString(), r["id"].toInt());
        }
        auto *cast = dlg.addCombo(tr("Тип состава"), {"Основной", "Запасной"});
        const QDate yesterday = QDate::currentDate().addDays(-1);
        auto *approved = dlg.addDate(tr("Дата утверждения (раньше сегодняшней)"), yesterday,
                                     QDate::currentDate().addYears(-5), yesterday);

        dlg.setSubmit([&]() -> QString {
            return m_db->assignRole(actor->currentData().toInt(), role->currentData().toInt(),
                                    cast->currentText(), approved->date())
                       ? QString() : m_db->lastErrorMessage();
        });
        if (dlg.exec() == QDialog::Accepted) reload();
    });

    // Снять назначение
    connect(unassignBtn, &QPushButton::clicked, this, [this] {
        const int row = m_rolesTable->currentRow();
        if (row < 0 || row >= m_roles.size()) {
            QMessageBox::information(this, tr("Снятие назначения"),
                                     tr("Выберите строку с назначенной ролью."));
            return;
        }
        const QVariantMap r = m_roles.at(row).toMap();
        const int actorId = r["actorId"].toInt();
        if (actorId <= 0) {
            QMessageBox::information(this, tr("Снятие назначения"),
                                     tr("На выбранную роль актёр ещё не назначен."));
            return;
        }
        if (QMessageBox::question(this, tr("Снятие назначения"),
                                  tr("Снять актёра «%1» с роли «%2»?")
                                      .arg(r["actor"].toString(), r["role"].toString())) != QMessageBox::Yes)
            return;
        if (!m_db->unassignRole(actorId, r["roleId"].toInt()))
            QMessageBox::warning(this, tr("Ошибка"), m_db->lastErrorMessage());
        else
            reload();
    });

    // Привязать реквизит
    connect(linkBtn, &QPushButton::clicked, this, [this] {
        FormDialog dlg(tr("Добавить реквизит в спектакль"), this);
        auto *req = dlg.addCombo(tr("Реквизит (только «свободен»)"));
        for (const QVariant &v : m_db->getRequisiteList()) {
            const QVariantMap r = v.toMap();
            if (r["status"].toString().trimmed() == dom::StateFree)
                req->addItem(tr("%1 (№ %2)").arg(r["name"].toString()).arg(r["code"].toInt()),
                             r["code"].toInt());
        }
        if (req->count() == 0) {
            QMessageBox::information(this, tr("Обеспечение реквизитом"),
                                     tr("Нет свободного реквизита для привязки."));
            return;
        }
        auto *count = dlg.addSpin(tr("Количество единиц"), 1, 10000, 1);
        auto *place = dlg.addLine(tr("Место на сцене (необязательно)"));

        dlg.setSubmit([&]() -> QString {
            return m_db->linkRequisite(m_spectacleId, req->currentData().toInt(),
                                       count->value(), place->text())
                       ? QString() : m_db->lastErrorMessage();
        });
        if (dlg.exec() == QDialog::Accepted) reload();
    });

    // Отвязать реквизит
    connect(unlinkBtn, &QPushButton::clicked, this, [this] {
        const int row = m_reqTable->currentRow();
        if (row < 0 || row >= m_requisites.size()) {
            QMessageBox::information(this, tr("Отвязка реквизита"),
                                     tr("Выберите строку с реквизитом."));
            return;
        }
        const QVariantMap r = m_requisites.at(row).toMap();
        if (QMessageBox::question(this, tr("Отвязка реквизита"),
                                  tr("Отвязать реквизит «%1» от спектакля? "
                                     "Если он больше нигде не используется, статус станет "
                                     "«свободен».").arg(r["name"].toString())) != QMessageBox::Yes)
            return;
        if (!m_db->unlinkRequisite(m_spectacleId, r["code"].toInt()))
            QMessageBox::warning(this, tr("Ошибка"), m_db->lastErrorMessage());
        else
            reload();
    });
}

void SpectacleDetailDialog::reload()
{
    m_roles = m_db->getSpectacleRoles(m_spectacleId);
    fillTable(m_rolesTable, m_roles, {"role", "cast", "actor", "approved"});
    m_requisites = m_db->getSpectacleRequisite(m_spectacleId);
    fillTable(m_reqTable, m_requisites, {"code", "name", "status", "count", "place", "value"});
}

void SpectacleDetailDialog::fillTable(QTableWidget *table, const QVariantList &items,
                                      const QStringList &keys)
{
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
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
