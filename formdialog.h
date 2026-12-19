#ifndef FORMDIALOG_H
#define FORMDIALOG_H

#include <QDialog>
#include <QDate>
#include <functional>

class QComboBox;
class QDateEdit;
class QLabel;
class QLineEdit;
class QSpinBox;
class QVBoxLayout;

// Универсальная форма: поля добавляются вызовами addXxx().
// По кнопке «Сохранить» вызывается функция из setSubmit(): она проверяет данные / пишет в БД
// и возвращает текст ошибки. Пустая строка = успех (диалог закроется), иначе ошибка
// показывается в форме и диалог остается открытым.
class FormDialog : public QDialog
{
    Q_OBJECT
public:
    explicit FormDialog(const QString &title, QWidget *parent = nullptr);

    QLineEdit *addLine(const QString &label, const QString &placeholder = QString());
    QLineEdit *addLineValue(const QString &label, const QString &value,
                            const QString &placeholder = QString());
    QComboBox *addCombo(const QString &label, const QStringList &items = {});
    QComboBox *addComboValue(const QString &label, const QStringList &items, const QString &current);
    QSpinBox *addSpin(const QString &label, int min, int max, int value);
    QDateEdit *addDate(const QString &label, const QDate &value, const QDate &min, const QDate &max);

    void setSubmit(std::function<QString()> fn) { m_submit = std::move(fn); }

private slots:
    void onSave();

private:
    void addRow(const QString &label, QWidget *field);

    QVBoxLayout *m_fields;
    QLabel *m_error;
    std::function<QString()> m_submit;
};

#endif // FORMDIALOG_H
