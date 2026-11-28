#include "database.h"
#include <QCoreApplication>

bool Database::init() {
    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE");
    QString dbPath = QCoreApplication::applicationDirPath() + "/shop.db";
    db.setDatabaseName(dbPath);

    if (!db.open()) {
        qDebug() << "Բազայի բացման սխալ՝" << db.lastError().text();
        return false;
    }

    QSqlQuery query;

    // 1. Ապրանքների աղյուսակ
    QString sqlProducts = R"(
        CREATE TABLE IF NOT EXISTS products (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            barcode TEXT UNIQUE,
            category TEXT DEFAULT 'Ընդհանուր',
            name TEXT NOT NULL,
            price REAL NOT NULL,
            stock INTEGER NOT NULL
        )
    )";
    if (!query.exec(sqlProducts)) return false;
    query.exec("ALTER TABLE products ADD COLUMN category TEXT DEFAULT 'Ընդհանուր'");

    // 2. Վաճառքների աղյուսակ
    QString sqlSales = R"(
        CREATE TABLE IF NOT EXISTS sales (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            sale_date TEXT NOT NULL,
            seller TEXT NOT NULL,
            items TEXT NOT NULL,
            discount INTEGER NOT NULL,
            payment_method TEXT DEFAULT 'Կանխիկ',
            total REAL NOT NULL
        )
    )";
    if (!query.exec(sqlSales)) return false;
    query.exec("ALTER TABLE sales ADD COLUMN payment_method TEXT DEFAULT 'Կանխիկ'");

    // 3. Օգտատերերի աղյուսակ
    QString sqlUsers = R"(
        CREATE TABLE IF NOT EXISTS users (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            username TEXT UNIQUE NOT NULL,
            password TEXT NOT NULL,
            full_name TEXT NOT NULL,
            role TEXT NOT NULL,
            department TEXT DEFAULT 'Բոլոր բաժինները'
        )
    )";
    if (!query.exec(sqlUsers)) return false;
    query.exec("ALTER TABLE users ADD COLUMN department TEXT DEFAULT 'Բոլոր բաժինները'");

    query.exec("INSERT OR IGNORE INTO users (username, password, full_name, role, department) "
               "VALUES ('admin', '1234', 'Գլխավոր Ադմին', 'admin', 'Բոլոր բաժինները')");

    // 4. Պահեստի մուտքագրումների պատմության աղյուսակ
    QString sqlStockLogs = R"(
        CREATE TABLE IF NOT EXISTS stock_logs (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            log_date TEXT NOT NULL,
            admin_name TEXT NOT NULL,
            category TEXT NOT NULL,
            barcode TEXT NOT NULL,
            product_name TEXT NOT NULL,
            added_qty INTEGER NOT NULL,
            note TEXT
        )
    )";
    if (!query.exec(sqlStockLogs)) return false;

    return true;
}
