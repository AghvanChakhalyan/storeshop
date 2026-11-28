#include "logindialog.h"
#include <QVBoxLayout>
#include <QFormLayout>
#include <QSqlQuery>
#include <QSqlError>

LoginDialog::LoginDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle("Մուտք համակարգ");
    setFixedSize(320, 200);

    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QLabel *title = new QLabel("Խանութի Վաճառքի Համակարգ");
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet("font-weight: bold; font-size: 15px;");

    QFormLayout *form = new QFormLayout();
    userEdit = new QLineEdit();
    passEdit = new QLineEdit();
    passEdit->setEchoMode(QLineEdit::Password);

    form->addRow("Օգտանուն՝", userEdit);
    form->addRow("Գաղտնաբառ՝", passEdit);

    errorLabel = new QLabel("");
    errorLabel->setStyleSheet("color: red;");
    errorLabel->setAlignment(Qt::AlignCenter);

    QPushButton *loginBtn = new QPushButton("Մուտք");

    mainLayout->addWidget(title);
    mainLayout->addLayout(form);
    mainLayout->addWidget(errorLabel);
    mainLayout->addWidget(loginBtn);

    connect(loginBtn, &QPushButton::clicked, this, &LoginDialog::checkLogin);
}

void LoginDialog::checkLogin() {
    QString u = userEdit->text().trimmed();
    QString p = passEdit->text();

    if (u.isEmpty() || p.isEmpty()) {
        errorLabel->setText("Լրացրեք օգտանունն ու գաղտնաբառը");
        return;
    }

    QSqlQuery query;
    query.prepare("SELECT role, full_name, department FROM users WHERE username = :u AND password = :p LIMIT 1");
    query.bindValue(":u", u);
    query.bindValue(":p", p);

    if (query.exec() && query.next()) {
        userRole = query.value(0).toString();
        fullName = query.value(1).toString();
        department = query.value(2).toString();
        if (department.isEmpty()) department = "Բոլոր բաժինները";
        accept();
    } else {
        errorLabel->setText("Սխալ օգտանուն կամ գաղտնաբառ");
        passEdit->clear();
        passEdit->setFocus();
    }
}




