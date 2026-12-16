#ifndef ADDEVENTDIALOG_H
#define ADDEVENTDIALOG_H

#include <QDialog>
#include <QStringList>

class QComboBox;
class QDateEdit;
class QTimeEdit;

// Модальное окно "Добавить новое событие" (замена Popup из Main.qml)
class AddEventDialog : public QDialog
{
    Q_OBJECT
public:
    explicit AddEventDialog(const QStringList &spectacles, QWidget *parent = nullptr);

    QString spectacleName() const;
    QString date() const;   // yyyy-MM-dd
    QString time() const;   // HH:mm
    QString hall() const;

private:
    QComboBox *m_spectacleCombo;
    QDateEdit *m_dateEdit;
    QTimeEdit *m_timeEdit;
    QComboBox *m_hallCombo;
};

#endif // ADDEVENTDIALOG_H
