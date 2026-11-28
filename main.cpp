#include "mainwindow.h"
#include "logindialog.h"
#include "database.h"
#include <QApplication>
#include <QMessageBox>

int main(int argc, char *argv[]) {
    QApplication a(argc, argv);
    a.setQuitOnLastWindowClosed(false);

    // Միացնում ենք տվյալների բազան
    if (!Database::init()) {
        QMessageBox::critical(nullptr, "Սխալ", "Չհաջողվեց բացել տվյալների բազան։");
        return 1;
    }

    while (true) {
        LoginDialog login;
        if (login.exec() == QDialog::Accepted) {
            MainWindow w(login.getUserRole(), login.getFullName(), login.getDepartment());
            w.show();
            a.exec();
            if (!w.isLoggedOut()) {
                break;
            }
        } else {
            break;
        }
    }

    return 0;
}
