#ifndef LOGINDIALOG_H
#define LOGINDIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>

class LoginDialog : public QDialog {
    Q_OBJECT

public:
    explicit LoginDialog(QWidget *parent = nullptr);
    QString getUserRole() const { return userRole; }
    QString getFullName() const { return fullName; } QString getDepartment() const { return department; }


private slots:
    void checkLogin();

private:
    QLineEdit *userEdit;
    QLineEdit *passEdit;
    QLabel *errorLabel;
    QString userRole;
    QString fullName;
    QString department;
};

#endif // LOGINDIALOG_H
