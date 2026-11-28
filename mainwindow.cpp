#include "mainwindow.h"
#include "returndialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QHeaderView>
#include <QMessageBox>
#include <QCloseEvent>
#include <QApplication>
#include <QSqlQuery>
#include <QSqlError>
#include <QDateTime>
#include <QDate>
#include <QDialog>
#include <QTextEdit>
#include <QTextDocument>
#include <QPrinter>
#include <QPrintDialog>
#include <QComboBox>

MainWindow::MainWindow(const QString &role, const QString &fullName, const QString &department, QWidget *parent)
    : QMainWindow(parent), currentRole(role), currentUserName(fullName), currentDepartment(department) {

    resize(1000, 620);

    QWidget *central = new QWidget(this);
    setCentralWidget(central);
    QVBoxLayout *rootLayout = new QVBoxLayout(central);

    QHBoxLayout *headerLayout = new QHBoxLayout();

    QString roleText = (currentRole == "admin")
                           ? QString("Ադմին՝ %1").arg(currentUserName)
                           : QString("Գանձապահ՝ %1 | Բաժին՝ %2").arg(currentUserName, currentDepartment);
    QLabel *userLabel = new QLabel(roleText);
    userLabel->setStyleSheet("font-weight: bold; font-size: 14px; color: #34495e;");

    QPushButton *logoutBtn = new QPushButton("Ելք (Logout)");
    logoutBtn->setStyleSheet("background-color: #e74c3c; color: white; font-weight: bold; padding: 6px 15px; border-radius: 4px;");

    headerLayout->addWidget(userLabel);
    headerLayout->addStretch();
    headerLayout->addWidget(logoutBtn);

    tabWidget = new QTabWidget();

    if (currentRole == "admin") {
        setWindowTitle("Խանութի Կառավարման Համակարգ — [ԱԴՄԻՆ]");
        tabWidget->addTab(createAdminWarehouseTab(), "Պահեստ և Ապրանքներ");
        tabWidget->addTab(createReportsTab(), "Վաճառքների Պատմություն");
        tabWidget->addTab(createStatisticsTab(), "Վիճակագրություն"); // ՆՈՐ ՆԵՐԴԻՐ
        tabWidget->addTab(createUsersTab(), "Աշխատակիցներ և Բաժիններ");
    } else {
        setWindowTitle("Խանութի Կառավարման Համակարգ — [ԳԱՆՁԱՊԱՀ]");
        tabWidget->addTab(createSalesTab(), "Վաճառք (Դրամարկղ)");
    }

    rootLayout->addLayout(headerLayout);
    rootLayout->addWidget(tabWidget);

    connect(logoutBtn, &QPushButton::clicked, this, &MainWindow::handleLogout);
}

MainWindow::~MainWindow() {}

void MainWindow::closeEvent(QCloseEvent *event) {
    QApplication::quit();
    event->accept();
}

void MainWindow::handleLogout() {
    loggedOut = true;
    close();
}

// 1. ՎԱՃԱՌՔԻ ԷՋ (ԳԱՆՁԱՊԱՀ)
QWidget* MainWindow::createSalesTab() {
    QWidget *salesPage = new QWidget();
    QVBoxLayout *mainLayout = new QVBoxLayout(salesPage);

    QHBoxLayout *topLayout = new QHBoxLayout();

    productSelectCombo = new QComboBox();
    productSelectCombo->setEditable(true); // Թույլ է տալիս նաև գրելով որոնել կամ սկանավորել
    productSelectCombo->setInsertPolicy(QComboBox::NoInsert);
    productSelectCombo->setMaxVisibleItems(12); // Միանգամից 12 ապրանք ցույց կտա՝ սքրոլի հնարավորությամբ
    productSelectCombo->setStyleSheet("padding: 6px; font-size: 14px;");
    productSelectCombo->lineEdit()->setPlaceholderText("Ընտրեք ապրանքը ցուցակից կամ գրեք կոդը/անունը...");

    qtySpin = new QSpinBox();
    qtySpin->setRange(1, 1000);
    qtySpin->setPrefix("Քանակ՝ ");
    qtySpin->setStyleSheet("padding: 6px; font-size: 14px;");

    QPushButton *addBtn = new QPushButton("Ավելացնել զամբյուղ");
    addBtn->setStyleSheet("background-color: #3498db; color: white; font-weight: bold; padding: 7px 15px; border-radius: 4px;");

    topLayout->addWidget(productSelectCombo, 3);
    topLayout->addWidget(qtySpin, 1);
    topLayout->addWidget(addBtn);


    table = new QTableWidget(0, 5);
    table->setHorizontalHeaderLabels({"Կոդ", "Անվանում", "Գին (֏)", "Քանակ", "Գումար (֏)"});
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);

    QHBoxLayout *bottomLayout = new QHBoxLayout();

    QPushButton *removeBtn = new QPushButton("Հեռացնել ընտրվածը");
    removeBtn->setStyleSheet("background-color: #e67e22; color: white; font-weight: bold; padding: 8px 12px; border-radius: 4px;");

    discountSpin = new QSpinBox();
    discountSpin->setRange(0, 100);
    discountSpin->setPrefix("Զեղչ՝ ");
    discountSpin->setSuffix(" %");
    discountSpin->setStyleSheet("font-size: 14px; padding: 5px;");

    totalLabel = new QLabel("Ընդհանուր՝ 0 ֏");
    totalLabel->setStyleSheet("font-size: 20px; font-weight: bold; color: #2c3e50;");

    paymentMethodCombo = new QComboBox();
    paymentMethodCombo->addItems({"Կանխիկ", "Քարտով"});
    paymentMethodCombo->setStyleSheet("font-size: 14px; font-weight: bold; padding: 8px 12px; background-color: #ecf0f1; border-radius: 4px;");

    QPushButton *payBtn = new QPushButton("Վճարել և Ավարտել");
    payBtn->setStyleSheet("background-color: #2ecc71; color: white; font-size: 15px; font-weight: bold; padding: 10px 20px; border-radius: 4px;");

    bottomLayout->addWidget(removeBtn);
    bottomLayout->addWidget(discountSpin);
    bottomLayout->addStretch();
    bottomLayout->addWidget(totalLabel);
    bottomLayout->addSpacing(10);
    bottomLayout->addWidget(paymentMethodCombo); // ՆՈՐ ԴԱՇՏԸ
    bottomLayout->addWidget(payBtn);

    mainLayout->addLayout(topLayout);
    mainLayout->addWidget(table);
    mainLayout->addLayout(bottomLayout);

    connect(addBtn, &QPushButton::clicked, this, &MainWindow::addToCart);
    connect(productSelectCombo->lineEdit(), &QLineEdit::returnPressed, this, &MainWindow::addToCart);
    connect(removeBtn, &QPushButton::clicked, this, &MainWindow::removeFromCart);
    connect(discountSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &MainWindow::recalculateTotal);
    connect(payBtn, &QPushButton::clicked, this, &MainWindow::finishSale);

    loadProductsForCashier(); // Լցնում ենք ցուցակը տվյալ բաժնի ապրանքներով

    return salesPage;

}
void MainWindow::loadProductsForCashier() {
    if (!productSelectCombo) return;
    productSelectCombo->clear();

    QSqlQuery query;
    if (currentDepartment == "Բոլոր բաժինները") {
        query.prepare("SELECT barcode, name, price, stock FROM products WHERE stock > 0 ORDER BY name ASC");
    } else {
        query.prepare("SELECT barcode, name, price, stock FROM products WHERE category = :dept AND stock > 0 ORDER BY name ASC");
        query.bindValue(":dept", currentDepartment);
    }

    query.exec();
    while (query.next()) {
        QString barcode = query.value(0).toString();
        QString name = query.value(1).toString();
        double price = query.value(2).toDouble();
        int stock = query.value(3).toInt();

        QString displayText = QString("%1 — %2 (%3 ֏ | մնաց՝ %4 հատ)")
                                  .arg(barcode, name).arg(price).arg(stock);
        productSelectCombo->addItem(displayText, barcode);
    }

    productSelectCombo->setCurrentIndex(-1);
    productSelectCombo->clearEditText();
}


void MainWindow::addToCart() {
    QString barcodeToFind;
    int idx = productSelectCombo->currentIndex();

    // Եթե ընտրված է ցուցակից, վերցնում ենք պահպանված շտրիխ կոդը
    if (idx >= 0 && productSelectCombo->currentText() == productSelectCombo->itemText(idx)) {
        barcodeToFind = productSelectCombo->itemData(idx).toString();
    } else {
        barcodeToFind = productSelectCombo->currentText().trimmed();
    }

    int qty = qtySpin->value();

    if (barcodeToFind.isEmpty()) {
        QMessageBox::warning(this, "Ուշադրություն", "Ընտրեք ապրանքը ցուցակից կամ մուտքագրեք կոդը։");
        return;
    }

    QSqlQuery query;
    if (currentDepartment == "Բոլոր բաժինները") {
        query.prepare("SELECT barcode, name, price, stock FROM products WHERE barcode = :kw OR name LIKE :kwLike LIMIT 1");
    } else {
        query.prepare("SELECT barcode, name, price, stock FROM products WHERE (barcode = :kw OR name LIKE :kwLike) AND category = :dept LIMIT 1");
        query.bindValue(":dept", currentDepartment);
    }
    query.bindValue(":kw", barcodeToFind);
    query.bindValue(":kwLike", "%" + barcodeToFind + "%");

    if (!query.exec() || !query.next()) {
        QMessageBox::warning(this, "Չի գտնվել",
                             QString("Այդպիսի ապրանք ձեր բաժնում (%1) չկա։").arg(currentDepartment));
        return;
    }

    QString barcode = query.value(0).toString();
    QString name = query.value(1).toString();
    double price = query.value(2).toDouble();
    int stock = query.value(3).toInt();

    if (qty > stock) {
        QMessageBox::warning(this, "Անբավարար մնացորդ",
                             QString("Պահեստում առկա է ընդամենը %1 հատ «%2»։").arg(stock).arg(name));
        return;
    }

    double sum = price * qty;

    int row = table->rowCount();
    table->insertRow(row);
    table->setItem(row, 0, new QTableWidgetItem(barcode));
    table->setItem(row, 1, new QTableWidgetItem(name));
    table->setItem(row, 2, new QTableWidgetItem(QString::number(price)));
    table->setItem(row, 3, new QTableWidgetItem(QString::number(qty)));
    table->setItem(row, 4, new QTableWidgetItem(QString::number(sum)));

    recalculateTotal();

    productSelectCombo->setCurrentIndex(-1);
    productSelectCombo->clearEditText();
    qtySpin->setValue(1);
    productSelectCombo->setFocus();
}


void MainWindow::removeFromCart() {
    int currentRow = table->currentRow();
    if (currentRow < 0) {
        QMessageBox::information(this, "Ընտրություն", "Նախ ընտրեք ապրանքը զամբյուղից՝ հեռացնելու համար։");
        return;
    }

    table->removeRow(currentRow);
    recalculateTotal();
}

void MainWindow::recalculateTotal() {
    totalSum = 0.0;
    for (int i = 0; i < table->rowCount(); ++i) {
        totalSum += table->item(i, 4)->text().toDouble();
    }

    int discountPercent = discountSpin->value();
    finalSum = totalSum - (totalSum * discountPercent / 100.0);

    if (discountPercent > 0) {
        totalLabel->setText(QString("Ընդհանուր՝ %1 ֏ (Զեղչված՝ %2%)").arg(finalSum).arg(discountPercent));
    } else {
        totalLabel->setText(QString("Ընդհանուր՝ %1 ֏").arg(finalSum));
    }
}

void MainWindow::finishSale() {
    if (table->rowCount() == 0) {
        QMessageBox::information(this, "Դատարկ է", "Զամբյուղում ապրանք չկա։");
        return;
    }

    QStringList itemsSummary;
    QString itemsHtmlRows;

    for (int i = 0; i < table->rowCount(); ++i) {
        QString barcode = table->item(i, 0)->text();
        QString name = table->item(i, 1)->text();
        QString priceStr = table->item(i, 2)->text();
        int soldQty = table->item(i, 3)->text().toInt();
        QString sumStr = table->item(i, 4)->text();

        itemsSummary << QString("%1 (%2 հատ)").arg(name).arg(soldQty);
        itemsHtmlRows += QString("<tr><td>%1</td><td align='center'>%2 x %3</td><td align='right'>%4 ֏</td></tr>")
                             .arg(name).arg(soldQty).arg(priceStr).arg(sumStr);

        QSqlQuery updateQuery;
        updateQuery.prepare("UPDATE products SET stock = stock - :qty WHERE barcode = :barcode");
        updateQuery.bindValue(":qty", soldQty);
        updateQuery.bindValue(":barcode", barcode);
        updateQuery.exec();
    }

    QString currentDateTime = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");
    QString sellerName = QString("%1 (%2)").arg(currentUserName, currentDepartment);
    QString payMethod = paymentMethodCombo->currentText();
    int discountPercent = discountSpin->value();

    QSqlQuery saleQuery;
    saleQuery.prepare("INSERT INTO sales (sale_date, seller, items, discount, payment_method, total) "
                      "VALUES (:date, :seller, :items, :discount, :payMethod, :total)");
    saleQuery.bindValue(":date", currentDateTime);
    saleQuery.bindValue(":seller", sellerName);
    saleQuery.bindValue(":items", itemsSummary.join(", "));
    saleQuery.bindValue(":discount", discountPercent);
    saleQuery.bindValue(":payMethod", payMethod);
    saleQuery.bindValue(":total", finalSum);
    saleQuery.exec();

    QString receiptId = saleQuery.lastInsertId().toString();

    showReceiptDialog(receiptId, currentDateTime, sellerName, payMethod, itemsHtmlRows, totalSum, discountPercent, finalSum);

    table->setRowCount(0);
    discountSpin->setValue(0);
    paymentMethodCombo->setCurrentIndex(0);
    totalSum = 0.0;
    finalSum = 0.0;
    totalLabel->setText("Ընդհանուր՝ 0 ֏");
    loadProductsForCashier();
}


//
void MainWindow::showReceiptDialog(const QString &receiptId, const QString &dateTime, const QString &seller,
                                   const QString &payMethod, const QString &itemsHtml,
                                   double subtotal, int discount, double finalTotal,
                                   double cashGiven, double changeAmount) {
    QDialog receiptDlg(this);
    receiptDlg.setWindowTitle("Վաճառքի Կտրոն № " + receiptId);
    receiptDlg.resize(380, 540);

    QVBoxLayout *layout = new QVBoxLayout(&receiptDlg);

    QString cashDetailsHtml;
    if (payMethod == "Կանխիկ" && cashGiven > 0) {
        cashDetailsHtml = QString("<br>Տրված գումար՝ %1 ֏<br>Վերադարձված մանր՝ %2 ֏")
                              .arg(cashGiven).arg(changeAmount);
    }

    QString html = QString(R"(
        <div style='font-family: monospace; font-size: 13px;'>
            <h2 align='center' style='margin-bottom: 2px;'>ԽԱՆՈՒԹԻ ԿՏՐՈՆ</h2>
            <p align='center' style='color: #555; margin-top: 0;'>Կտրոն № %1</p>
            <p><b>Ամսաթիվ՝</b> %2<br>
            <b>Վաճառող՝</b> %3<br>
            <b>Վճարման եղանակ՝</b> %4</p>
            <table width='100%' cellspacing='4'>
                <tr><th align='left'>Ապրանք</th><th align='center'>Քանակ</th><th align='right'>Գումար</th></tr>
                %5
            </table>
            <p align='right'>
                Ենթագումար՝ %6 ֏<br>
                Զեղչ՝ %7%<br>
                <span style='font-size: 16px;'><b>ԸՆԴՀԱՆՈՒՐ՝ %8 ֏</b></span>
                %9
            </p>
            <p align='center'>Շնորհակալություն գնումների համար։</p>
        </div>
    )").arg(receiptId, dateTime, seller, payMethod, itemsHtml)
                       .arg(subtotal).arg(discount).arg(finalTotal).arg(cashDetailsHtml);

    QTextEdit *preview = new QTextEdit();
    preview->setReadOnly(true);
    preview->setHtml(html);

    QHBoxLayout *btnLayout = new QHBoxLayout();
    QPushButton *printBtn = new QPushButton("Տպել / Պահպանել PDF");
    printBtn->setStyleSheet("background-color: #2980b9; color: white; font-weight: bold; padding: 8px 15px; border-radius: 4px;");

    QPushButton *closeBtn = new QPushButton("Փակել");
    closeBtn->setStyleSheet("padding: 8px 15px;");

    btnLayout->addWidget(printBtn);
    btnLayout->addStretch();
    btnLayout->addWidget(closeBtn);

    layout->addWidget(preview);
    layout->addLayout(btnLayout);

    connect(printBtn, &QPushButton::clicked, [&]() {
        QPrinter printer(QPrinter::HighResolution);
        QPrintDialog printDialog(&printer, &receiptDlg);
        if (printDialog.exec() == QDialog::Accepted) {
            preview->document()->print(&printer);
        }
    });

    connect(closeBtn, &QPushButton::clicked, &receiptDlg, &QDialog::accept);

    receiptDlg.exec();
}

//  2. ՊԱՀԵՍՏԻ ԷՋ (ADMIN — ԲԱԺԻՆՆԵՐՈՎ)
QWidget* MainWindow::createAdminWarehouseTab() {
    QWidget *adminPage = new QWidget();
    QVBoxLayout *layout = new QVBoxLayout(adminPage);

    QHBoxLayout *filterLayout = new QHBoxLayout();
    QLabel *filterLabel = new QLabel("Ցուցադրել բաժինը՝");
    filterLabel->setStyleSheet("font-weight: bold; font-size: 14px;");

    filterCategoryCombo = new QComboBox();
    filterCategoryCombo->addItems({"Բոլոր բաժինները", "Մթերային", "Ըմպելիքներ", "Քաղցրավենիք", "Տնտեսական", "Հագուստ", "Այլ"});
    filterCategoryCombo->setStyleSheet("padding: 5px; font-size: 13px; min-width: 180px;");

    filterLayout->addWidget(filterLabel);
    filterLayout->addWidget(filterCategoryCombo);
    filterLayout->addStretch();

    QHBoxLayout *formLayout = new QHBoxLayout();

    adminCategoryCombo = new QComboBox();
    adminCategoryCombo->setEditable(true);
    adminCategoryCombo->addItems({"Մթերային", "Ըմպելիքներ", "Քաղցրավենիք", "Տնտեսական", "Հագուստ", "Այլ"});

    adminBarcodeEdit = new QLineEdit();
    adminBarcodeEdit->setPlaceholderText("Շտրիխ կոդ");

    adminNameEdit = new QLineEdit();
    adminNameEdit->setPlaceholderText("Ապրանքի անվանումը");

    adminPriceSpin = new QDoubleSpinBox();
    adminPriceSpin->setRange(0, 10000000);
    adminPriceSpin->setDecimals(0);
    adminPriceSpin->setPrefix("Գին՝ ");
    adminPriceSpin->setSuffix(" ֏");

    adminStockSpin = new QSpinBox();
    adminStockSpin->setRange(0, 100000);
    adminStockSpin->setPrefix("Քանակ՝ ");

    QPushButton *saveBtn = new QPushButton("Ավելացնել Նոր");
    saveBtn->setStyleSheet("background-color: #27ae60; color: white; font-weight: bold; padding: 6px 12px; border-radius: 4px;");

    QPushButton *updateBtn = new QPushButton("Թարմացնել");
    updateBtn->setStyleSheet("background-color: #f39c12; color: white; font-weight: bold; padding: 6px 12px; border-radius: 4px;");

    formLayout->addWidget(adminCategoryCombo, 1);
    formLayout->addWidget(adminBarcodeEdit, 1);
    formLayout->addWidget(adminNameEdit, 2);
    formLayout->addWidget(adminPriceSpin, 1);
    formLayout->addWidget(adminStockSpin, 1);
    formLayout->addWidget(saveBtn);
    formLayout->addWidget(updateBtn);

    warehouseTable = new QTableWidget(0, 6);
    warehouseTable->setHorizontalHeaderLabels({"ID", "Բաժին", "Շտրիխ կոդ", "Անվանում", "Գին (֏)", "Մնացորդ"});
    warehouseTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    warehouseTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    warehouseTable->setSelectionMode(QAbstractItemView::SingleSelection);
    warehouseTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

    QHBoxLayout *bottomLayout = new QHBoxLayout();
    QLabel *hintLabel = new QLabel("Հուշում. Սեղմեք ապրանքի վրա՝ քանակը համալրելու կամ խմբագրելու համար։");
    hintLabel->setStyleSheet("color: #7f8c8d; font-style: italic;");

    QPushButton *stockLogsBtn = new QPushButton("Մուտքագրման Պատմություն");
    stockLogsBtn->setStyleSheet("background-color: #2980b9; color: white; font-weight: bold; padding: 6px 12px; border-radius: 4px;");

    QPushButton *deleteBtn = new QPushButton("Ջնջել ընտրված ապրանքը");
    deleteBtn->setStyleSheet("background-color: #c0392b; color: white; padding: 6px 12px; border-radius: 4px;");

    bottomLayout->addWidget(hintLabel);
    bottomLayout->addStretch();
    bottomLayout->addWidget(stockLogsBtn); // ՆՈՐ ԿՈՃԱԿԸ
    bottomLayout->addWidget(deleteBtn);


    layout->addLayout(filterLayout);
    layout->addLayout(formLayout);
    layout->addWidget(warehouseTable);
    layout->addLayout(bottomLayout);

    connect(filterCategoryCombo, &QComboBox::currentTextChanged, this, &MainWindow::loadProductsFromDB);
    connect(saveBtn, &QPushButton::clicked, this, &MainWindow::addProductToDB);
    connect(updateBtn, &QPushButton::clicked, this, &MainWindow::updateProductInDB);
    connect(deleteBtn, &QPushButton::clicked, this, &MainWindow::deleteProductFromDB);
    connect(warehouseTable, &QTableWidget::itemSelectionChanged, this, &MainWindow::onWarehouseRowSelected);
    connect(stockLogsBtn, &QPushButton::clicked, this, &MainWindow::showStockLogsDialog);

    loadProductsFromDB();

    return adminPage;
}

void MainWindow::addProductToDB() {
    QString category = adminCategoryCombo->currentText().trimmed();
    QString barcode = adminBarcodeEdit->text().trimmed();
    QString name = adminNameEdit->text().trimmed();
    double price = adminPriceSpin->value();
    int stock = adminStockSpin->value();

    if (category.isEmpty() || barcode.isEmpty() || name.isEmpty() || price <= 0) {
        QMessageBox::warning(this, "Սխալ", "Լրացրեք բաժինը, շտրիխ կոդը, անվանումը և ճիշտ գինը։");
        return;
    }

    QSqlQuery query;
    query.prepare("INSERT INTO products (category, barcode, name, price, stock) "
                  "VALUES (:category, :barcode, :name, :price, :stock)");
    query.bindValue(":category", category);
    query.bindValue(":barcode", barcode);
    query.bindValue(":name", name);
    query.bindValue(":price", price);
    query.bindValue(":stock", stock);

    if (query.exec()) {
        logStockEntry(category, barcode, name, stock, "Նոր ապրանքի մուտք");
        if (filterCategoryCombo->findText(category) == -1) {
            filterCategoryCombo->addItem(category);
        }
        adminBarcodeEdit->clear();
        adminNameEdit->clear();
        adminPriceSpin->setValue(0);
        adminStockSpin->setValue(1);
        loadProductsFromDB();
    }
     else {
        QMessageBox::critical(this, "Բազայի սխալ", query.lastError().text());
    }
}

void MainWindow::onWarehouseRowSelected() {
    int row = warehouseTable->currentRow();
    if (row < 0) return;

    adminCategoryCombo->setCurrentText(warehouseTable->item(row, 1)->text());
    adminBarcodeEdit->setText(warehouseTable->item(row, 2)->text());
    adminNameEdit->setText(warehouseTable->item(row, 3)->text());
    adminPriceSpin->setValue(warehouseTable->item(row, 4)->text().toDouble());
    adminStockSpin->setValue(warehouseTable->item(row, 5)->text().toInt());
}

void MainWindow::updateProductInDB() {
    int row = warehouseTable->currentRow();
    if (row < 0) {
        QMessageBox::warning(this, "Ընտրություն", "Նախ ընտրեք ապրանքը աղյուսակից՝ խմբագրելու համար։");
        return;
    }

    QString id = warehouseTable->item(row, 0)->text();
    int oldStock = warehouseTable->item(row, 5)->text().toInt(); // Հին մնացորդը

    QString category = adminCategoryCombo->currentText().trimmed();
    QString barcode = adminBarcodeEdit->text().trimmed();
    QString name = adminNameEdit->text().trimmed();
    double price = adminPriceSpin->value();
    int newStock = adminStockSpin->value();

    if (category.isEmpty() || barcode.isEmpty() || name.isEmpty() || price <= 0) {
        QMessageBox::warning(this, "Սխալ", "Լրացրեք բոլոր դաշտերը ճիշտ տվյալներով։");
        return;
    }

    QSqlQuery query;
    query.prepare("UPDATE products SET category = :category, barcode = :barcode, name = :name, price = :price, stock = :stock WHERE id = :id");
    query.bindValue(":category", category);
    query.bindValue(":barcode", barcode);
    query.bindValue(":name", name);
    query.bindValue(":price", price);
    query.bindValue(":stock", newStock);
    query.bindValue(":id", id);

    if (query.exec()) {
        // Եթե քանակն ավելացել է, գրանցում ենք համալրումը պատմության մեջ
        int diff = newStock - oldStock;
        if (diff > 0) {
            logStockEntry(category, barcode, name, diff, "Պահեստի համալրում");
        } else if (diff < 0) {
            logStockEntry(category, barcode, name, diff, "Քանակի ուղղում (նվազեցում)");
        }

        QMessageBox::information(this, "Թարմացվեց", "Ապրանքի տվյալները հաջողությամբ փոփոխվեցին։");
        adminBarcodeEdit->clear();
        adminNameEdit->clear();
        adminPriceSpin->setValue(0);
        adminStockSpin->setValue(1);
        loadProductsFromDB();
    } else {
        QMessageBox::critical(this, "Բազայի սխալ", query.lastError().text());
    }
}

void MainWindow::loadProductsFromDB() {
    warehouseTable->setRowCount(0);
    QString selectedCat = filterCategoryCombo ? filterCategoryCombo->currentText() : "Բոլոր բաժինները";

    QSqlQuery query;
    if (selectedCat == "Բոլոր բաժինները") {
        query.prepare("SELECT id, category, barcode, name, price, stock FROM products ORDER BY id DESC");
    } else {
        query.prepare("SELECT id, category, barcode, name, price, stock FROM products WHERE category = :cat ORDER BY id DESC");
        query.bindValue(":cat", selectedCat);
    }

    query.exec();
    while (query.next()) {
        int row = warehouseTable->rowCount();
        warehouseTable->insertRow(row);
        warehouseTable->setItem(row, 0, new QTableWidgetItem(query.value(0).toString()));
        warehouseTable->setItem(row, 1, new QTableWidgetItem(query.value(1).toString()));
        warehouseTable->setItem(row, 2, new QTableWidgetItem(query.value(2).toString()));
        warehouseTable->setItem(row, 3, new QTableWidgetItem(query.value(3).toString()));
        warehouseTable->setItem(row, 4, new QTableWidgetItem(query.value(4).toString()));
        warehouseTable->setItem(row, 5, new QTableWidgetItem(query.value(5).toString()));
    }
}

void MainWindow::deleteProductFromDB() {
    int currentRow = warehouseTable->currentRow();
    if (currentRow < 0) {
        QMessageBox::information(this, "Ընտրություն", "Նախ ընտրեք ապրանքը աղյուսակից։");
        return;
    }

    QString id = warehouseTable->item(currentRow, 0)->text();
    QSqlQuery query;
    query.prepare("DELETE FROM products WHERE id = :id");
    query.bindValue(":id", id);

    if (query.exec()) {
        loadProductsFromDB();
    }
}
//  3. ՎԱՃԱՌՔՆԵՐԻ ՊԱՏՄՈՒԹՅՈՒՆ ԵՎ ՎԵՐԱԴԱՐՁ
QWidget* MainWindow::createReportsTab() {
    QWidget *reportPage = new QWidget();
    QVBoxLayout *layout = new QVBoxLayout(reportPage);

    QHBoxLayout *summaryLayout = new QHBoxLayout();

    todayRevenueLabel = new QLabel("Այսօր Ընդհանուր՝ 0 ֏");
    todayRevenueLabel->setStyleSheet("background-color: #2ecc71; color: white; font-size: 14px; font-weight: bold; padding: 10px; border-radius: 6px;");

    todayCashLabel = new QLabel("Այսօր Կանխիկ՝ 0 ֏");
    todayCashLabel->setStyleSheet("background-color: #16a085; color: white; font-size: 14px; font-weight: bold; padding: 10px; border-radius: 6px;");

    todayCardLabel = new QLabel("Այսօր Քարտով՝ 0 ֏");
    todayCardLabel->setStyleSheet("background-color: #2980b9; color: white; font-size: 14px; font-weight: bold; padding: 10px; border-radius: 6px;");

    totalRevenueLabel = new QLabel("Ընդամենը՝ 0 ֏");
    totalRevenueLabel->setStyleSheet("background-color: #34495e; color: white; font-size: 14px; font-weight: bold; padding: 10px; border-radius: 6px;");

    QPushButton *returnBtn = new QPushButton("Հետ Վերադարձ");
    returnBtn->setStyleSheet("background-color: #8e44ad; color: white; font-size: 13px; font-weight: bold; padding: 10px 14px; border-radius: 6px;");

    QPushButton *refreshBtn = new QPushButton("Թարմացնել");
    refreshBtn->setStyleSheet("padding: 10px 12px; font-weight: bold;");

    summaryLayout->addWidget(todayRevenueLabel);
    summaryLayout->addWidget(todayCashLabel);
    summaryLayout->addWidget(todayCardLabel);
    summaryLayout->addWidget(totalRevenueLabel);
    summaryLayout->addStretch();
    summaryLayout->addWidget(returnBtn);
    summaryLayout->addWidget(refreshBtn);

    salesHistoryTable = new QTableWidget(0, 7);
    salesHistoryTable->setHorizontalHeaderLabels({"Կտրոն №", "Ամսաթիվ և Ժամ", "Վաճառող", "Վաճառված ապրանքներ", "Զեղչ", "Վճարում", "Վճարված (֏)"});
    salesHistoryTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    salesHistoryTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    salesHistoryTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

    layout->addLayout(summaryLayout);
    layout->addWidget(salesHistoryTable);

    connect(returnBtn, &QPushButton::clicked, this, &MainWindow::handleReturnProduct);
    connect(refreshBtn, &QPushButton::clicked, this, &MainWindow::loadSalesHistory);
    connect(salesHistoryTable, &QTableWidget::cellDoubleClicked, this, &MainWindow::onHistoryRowDoubleClicked);

    loadSalesHistory();

    return reportPage;
}

void MainWindow::loadSalesHistory() {
    salesHistoryTable->setRowCount(0);
    QSqlQuery query("SELECT id, sale_date, seller, items, discount, payment_method, total FROM sales ORDER BY id DESC");

    QString todayStr = QDate::currentDate().toString("yyyy-MM-dd");
    double todaySum = 0.0;
    double todayCash = 0.0;
    double todayCard = 0.0;
    double allTimeSum = 0.0;

    while (query.next()) {
        int row = salesHistoryTable->rowCount();
        salesHistoryTable->insertRow(row);

        QString dateStr = query.value(1).toString();
        QString payMethod = query.value(5).toString();
        if (payMethod.isEmpty()) payMethod = "Կանխիկ";
        double total = query.value(6).toDouble();

        salesHistoryTable->setItem(row, 0, new QTableWidgetItem(query.value(0).toString()));
        salesHistoryTable->setItem(row, 1, new QTableWidgetItem(dateStr));
        salesHistoryTable->setItem(row, 2, new QTableWidgetItem(query.value(2).toString()));
        salesHistoryTable->setItem(row, 3, new QTableWidgetItem(query.value(3).toString()));
        salesHistoryTable->setItem(row, 4, new QTableWidgetItem(query.value(4).toString() + "%"));
        salesHistoryTable->setItem(row, 5, new QTableWidgetItem(payMethod));
        salesHistoryTable->setItem(row, 6, new QTableWidgetItem(QString::number(total)));

        allTimeSum += total;
        if (dateStr.startsWith(todayStr)) {
            todaySum += total;
            if (payMethod == "Քարտով") {
                todayCard += total;
            } else {
                todayCash += total;
            }
        }
    }

    todayRevenueLabel->setText(QString("Այսօր Ընդհանուր՝ %1 ֏").arg(todaySum));
    todayCashLabel->setText(QString("Այսօր Կանխիկ՝ %1 ֏").arg(todayCash));
    todayCardLabel->setText(QString("Այսօր Քարտով՝ %1 ֏").arg(todayCard));
    totalRevenueLabel->setText(QString("Ընդամենը՝ %1 ֏").arg(allTimeSum));
}


void MainWindow::handleReturnProduct() {
    ReturnDialog dialog(this);
    if (dialog.exec() == QDialog::Accepted) {
        if (warehouseTable) loadProductsFromDB();
        if (salesHistoryTable) loadSalesHistory();
    }
}

void MainWindow::onHistoryRowDoubleClicked(int row, int /*column*/) {
    QString id = salesHistoryTable->item(row, 0)->text();
    QString date = salesHistoryTable->item(row, 1)->text();
    QString seller = salesHistoryTable->item(row, 2)->text();
    QString items = salesHistoryTable->item(row, 3)->text();
    QString discountStr = salesHistoryTable->item(row, 4)->text().remove("%");
    QString payMethod = salesHistoryTable->item(row, 5)->text();
    double total = salesHistoryTable->item(row, 6)->text().toDouble();

    QString itemsHtml = QString("<tr><td colspan='3'>%1</td></tr>").arg(items);
    showReceiptDialog(id, date, seller, payMethod, itemsHtml, total, discountStr.toInt(), total);
}

//  4. ԱՇԽԱՏԱԿԻՑՆԵՐԻ ԵՎ ԲԱԺԻՆՆԵՐԻ ԿԱՌԱՎԱՐՈՒՄ
QWidget* MainWindow::createUsersTab() {
    QWidget *usersPage = new QWidget();
    QVBoxLayout *layout = new QVBoxLayout(usersPage);

    QHBoxLayout *formLayout = new QHBoxLayout();

    newFullNameEdit = new QLineEdit();
    newFullNameEdit->setPlaceholderText("Անուն Ազգանուն");

    newUsernameEdit = new QLineEdit();
    newUsernameEdit->setPlaceholderText("Մուտքանուն");

    newPasswordEdit = new QLineEdit();
    newPasswordEdit->setPlaceholderText("Գաղտնաբառ");

    newRoleCombo = new QComboBox();
    newRoleCombo->addItem("Գանձապահ", "cashier");
    newRoleCombo->addItem("Ադմին", "admin");

    newDepartmentCombo = new QComboBox();
    newDepartmentCombo->setEditable(true);
    newDepartmentCombo->addItems({"Մթերային", "Ըմպելիքներ", "Քաղցրավենիք", "Տնտեսական", "Հագուստ", "Բոլոր բաժինները"});

    QPushButton *addUserBtn = new QPushButton("Ավելացնել Նոր");
    addUserBtn->setStyleSheet("background-color: #27ae60; color: white; font-weight: bold; padding: 6px 12px; border-radius: 4px;");

    QPushButton *replaceUserBtn = new QPushButton("Փոխարինել / Թարմացնել");
    replaceUserBtn->setStyleSheet("background-color: #f39c12; color: white; font-weight: bold; padding: 6px 12px; border-radius: 4px;");

    formLayout->addWidget(newFullNameEdit, 2);
    formLayout->addWidget(newUsernameEdit, 1);
    formLayout->addWidget(newPasswordEdit, 1);
    formLayout->addWidget(newRoleCombo, 1);
    formLayout->addWidget(newDepartmentCombo, 1);
    formLayout->addWidget(addUserBtn);
    formLayout->addWidget(replaceUserBtn);

    usersTable = new QTableWidget(0, 5);
    usersTable->setHorizontalHeaderLabels({"ID", "Անուն Ազգանուն", "Մուտքանուն", "Պաշտոն", "Կցված Բաժին"});
    usersTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    usersTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    usersTable->setSelectionMode(QAbstractItemView::SingleSelection);
    usersTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

    QHBoxLayout *bottomLayout = new QHBoxLayout();
    QLabel *hintLabel = new QLabel("Հուշում. Բաժնի գանձապահին փոխարինելու համար ընտրեք նրան աղյուսակից, փոխեք տվյալները և սեղմեք «Փոխարինել»։");
    hintLabel->setStyleSheet("color: #7f8c8d; font-style: italic;");

    QPushButton *deleteUserBtn = new QPushButton("Հեռացնել աշխատակցին");
    deleteUserBtn->setStyleSheet("background-color: #c0392b; color: white; padding: 6px 12px; border-radius: 4px;");

    bottomLayout->addWidget(hintLabel);
    bottomLayout->addStretch();
    bottomLayout->addWidget(deleteUserBtn);

    layout->addLayout(formLayout);
    layout->addWidget(usersTable);
    layout->addLayout(bottomLayout);

    connect(addUserBtn, &QPushButton::clicked, this, &MainWindow::addUserToDB);
    connect(replaceUserBtn, &QPushButton::clicked, this, &MainWindow::updateUserInDB);
    connect(deleteUserBtn, &QPushButton::clicked, this, &MainWindow::deleteUserFromDB);
    connect(usersTable, &QTableWidget::itemSelectionChanged, this, &MainWindow::onUserRowSelected);

    loadUsersFromDB();

    return usersPage;
}

void MainWindow::onUserRowSelected() {
    int row = usersTable->currentRow();
    if (row < 0) return;

    newFullNameEdit->setText(usersTable->item(row, 1)->text());
    newUsernameEdit->setText(usersTable->item(row, 2)->text());
    newPasswordEdit->clear();
    newPasswordEdit->setPlaceholderText("Նոր գաղտնաբառ (թողեք դատարկ, եթե չեք փոխում)");

    QString roleText = usersTable->item(row, 3)->text();
    newRoleCombo->setCurrentIndex(roleText == "Ադմին" ? 1 : 0);
    newDepartmentCombo->setCurrentText(usersTable->item(row, 4)->text());
}

void MainWindow::addUserToDB() {
    QString fullName = newFullNameEdit->text().trimmed();
    QString username = newUsernameEdit->text().trimmed();
    QString password = newPasswordEdit->text().trimmed();
    QString role = newRoleCombo->currentData().toString();
    QString dept = newDepartmentCombo->currentText().trimmed();

    if (fullName.isEmpty() || username.isEmpty() || password.isEmpty() || dept.isEmpty()) {
        QMessageBox::warning(this, "Սխալ", "Լրացրեք բոլոր դաշտերը։");
        return;
    }

    QSqlQuery query;
    query.prepare("INSERT INTO users (username, password, full_name, role, department) "
                  "VALUES (:u, :p, :fn, :r, :dept)");
    query.bindValue(":u", username);
    query.bindValue(":p", password);
    query.bindValue(":fn", fullName);
    query.bindValue(":r", role);
    query.bindValue(":dept", dept);

    if (query.exec()) {
        QMessageBox::information(this, "Հաջողվեց", "Նոր աշխատակիցը կցվեց «" + dept + "» բաժնին։");
        newFullNameEdit->clear();
        newUsernameEdit->clear();
        newPasswordEdit->clear();
        loadUsersFromDB();
    } else {
        QMessageBox::critical(this, "Սխալ", "Այս մուտքանունն արդեն զբաղված է։\n" + query.lastError().text());
    }
}

void MainWindow::updateUserInDB() {
    int row = usersTable->currentRow();
    if (row < 0) {
        QMessageBox::warning(this, "Ընտրություն", "Նախ ընտրեք աշխատակցին աղյուսակից՝ փոխարինելու համար։");
        return;
    }

    QString id = usersTable->item(row, 0)->text();
    QString fullName = newFullNameEdit->text().trimmed();
    QString username = newUsernameEdit->text().trimmed();
    QString password = newPasswordEdit->text().trimmed();
    QString role = newRoleCombo->currentData().toString();
    QString dept = newDepartmentCombo->currentText().trimmed();

    if (fullName.isEmpty() || username.isEmpty() || dept.isEmpty()) {
        QMessageBox::warning(this, "Սխալ", "Լրացրեք անունը, մուտքանունը և բաժինը։");
        return;
    }

    QSqlQuery query;
    if (password.isEmpty()) {
        query.prepare("UPDATE users SET username = :u, full_name = :fn, role = :r, department = :dept WHERE id = :id");
    } else {
        query.prepare("UPDATE users SET username = :u, password = :p, full_name = :fn, role = :r, department = :dept WHERE id = :id");
        query.bindValue(":p", password);
    }
    query.bindValue(":u", username);
    query.bindValue(":fn", fullName);
    query.bindValue(":r", role);
    query.bindValue(":dept", dept);
    query.bindValue(":id", id);

    if (query.exec()) {
        QMessageBox::information(this, "Փոխարինվեց", "Բաժնի աշխատակցի տվյալները հաջողությամբ թարմացվեցին։");
        newFullNameEdit->clear();
        newUsernameEdit->clear();
        newPasswordEdit->clear();
        newPasswordEdit->setPlaceholderText("Գաղտնաբառ");
        loadUsersFromDB();
    } else {
        QMessageBox::critical(this, "Սխալ", query.lastError().text());
    }
}

void MainWindow::loadUsersFromDB() {
    usersTable->setRowCount(0);
    QSqlQuery query("SELECT id, full_name, username, role, department FROM users ORDER BY id ASC");

    while (query.next()) {
        int row = usersTable->rowCount();
        usersTable->insertRow(row);
        usersTable->setItem(row, 0, new QTableWidgetItem(query.value(0).toString()));
        usersTable->setItem(row, 1, new QTableWidgetItem(query.value(1).toString()));
        usersTable->setItem(row, 2, new QTableWidgetItem(query.value(2).toString()));

        QString roleDisplay = (query.value(3).toString() == "admin") ? "Ադմին" : "Գանձապահ";
        usersTable->setItem(row, 3, new QTableWidgetItem(roleDisplay));
        usersTable->setItem(row, 4, new QTableWidgetItem(query.value(4).toString()));
    }
}

void MainWindow::deleteUserFromDB() {
    int row = usersTable->currentRow();
    if (row < 0) {
        QMessageBox::information(this, "Ընտրություն", "Նախ ընտրեք աշխատակցին աղյուսակից։");
        return;
    }

    QString username = usersTable->item(row, 2)->text();
    if (username == "admin") {
        QMessageBox::warning(this, "Արգելված է", "Գլխավոր admin հաշիվը հնարավոր չէ ջնջել։");
        return;
    }

    QString id = usersTable->item(row, 0)->text();
    QSqlQuery query;
    query.prepare("DELETE FROM users WHERE id = :id");
    query.bindValue(":id", id);

    if (query.exec()) {
        loadUsersFromDB();
    }
}
//  5. ՎԻՃԱԿԱԳՐՈՒԹՅՈՒՆ ԸՍՏ ԲԱԺԻՆՆԵՐԻ ԵՎ ԱՇԽԱՏԱԿԻՑՆԵՐԻ
QWidget* MainWindow::createStatisticsTab() {
    QWidget *statsPage = new QWidget();
    QVBoxLayout *layout = new QVBoxLayout(statsPage);

    // Վերևի ֆիլտր՝ ժամանակահատվածի ընտրություն
    QHBoxLayout *topLayout = new QHBoxLayout();
    QLabel *periodLabel = new QLabel("Ժամանակահատված՝");
    periodLabel->setStyleSheet("font-weight: bold; font-size: 14px;");

    statsPeriodCombo = new QComboBox();
    statsPeriodCombo->addItems({"Այսօր", "Այս ամիս", "Ամբողջ ժամանակահատվածը"});
    statsPeriodCombo->setStyleSheet("padding: 6px 12px; font-size: 13px; min-width: 180px;");

    QPushButton *refreshStatsBtn = new QPushButton("Թարմացնել");
    refreshStatsBtn->setStyleSheet("padding: 6px 15px; font-weight: bold;");

    topLayout->addWidget(periodLabel);
    topLayout->addWidget(statsPeriodCombo);
    topLayout->addStretch();
    topLayout->addWidget(refreshStatsBtn);

    // Երկու կողք-կողքի աղյուսակներ
    QHBoxLayout *tablesLayout = new QHBoxLayout();

    // 1. Բաժինների վիճակագրություն
    QVBoxLayout *deptBox = new QVBoxLayout();
    QLabel *deptTitle = new QLabel("Վաճառքներ ըստ Բաժինների");
    deptTitle->setStyleSheet("font-size: 15px; font-weight: bold; color: #2c3e50; margin-bottom: 4px;");

    deptStatsTable = new QTableWidget(0, 3);
    deptStatsTable->setHorizontalHeaderLabels({"Բաժին", "Կտրոնների քանակ", "Ընդհանուր գումար (֏)"});
    deptStatsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    deptStatsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

    deptBox->addWidget(deptTitle);
    deptBox->addWidget(deptStatsTable);

    // 2. Աշխատակիցների վիճակագրություն
    QVBoxLayout *empBox = new QVBoxLayout();
    QLabel *empTitle = new QLabel("Վաճառքներ ըստ Աշխատակիցների");
    empTitle->setStyleSheet("font-size: 15px; font-weight: bold; color: #2c3e50; margin-bottom: 4px;");

    empStatsTable = new QTableWidget(0, 4);
    empStatsTable->setHorizontalHeaderLabels({"Աշխատակից", "Բաժին", "Կտրոններ", "Վաճառված գումար (֏)"});
    empStatsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    empStatsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

    empBox->addWidget(empTitle);
    empBox->addWidget(empStatsTable);

    tablesLayout->addLayout(deptBox, 1);
    tablesLayout->addSpacing(15);
    tablesLayout->addLayout(empBox, 1);

    layout->addLayout(topLayout);
    layout->addLayout(tablesLayout);

    connect(statsPeriodCombo, &QComboBox::currentTextChanged, this, &MainWindow::loadStatistics);
    connect(refreshStatsBtn, &QPushButton::clicked, this, &MainWindow::loadStatistics);

    loadStatistics();

    return statsPage;
}

void MainWindow::loadStatistics() {
    deptStatsTable->setRowCount(0);
    empStatsTable->setRowCount(0);

    QString period = statsPeriodCombo->currentText();
    QString datePrefix = "";
    if (period == "Այսօր") {
        datePrefix = QDate::currentDate().toString("yyyy-MM-dd");
    } else if (period == "Այս ամիս") {
        datePrefix = QDate::currentDate().toString("yyyy-MM");
    }

    QSqlQuery query;
    if (datePrefix.isEmpty()) {
        query.prepare("SELECT seller, total FROM sales WHERE total > 0");
    } else {
        query.prepare("SELECT seller, total FROM sales WHERE total > 0 AND sale_date LIKE :dt");
        query.bindValue(":dt", datePrefix + "%");
    }
    query.exec();

    // Քարտեզներ՝ բաժինների և աշխատակիցների տվյալները հավաքելու համար
    QMap<QString, double> deptSum;
    QMap<QString, int> deptCount;

    QMap<QString, double> empSum;
    QMap<QString, int> empCount;
    QMap<QString, QString> empDeptMap;

    while (query.next()) {
        QString sellerRaw = query.value(0).toString();
        double total = query.value(1).toDouble();

        // Առանձնացնում ենք «Անուն (Բաժին)» ձևաչափից անունն ու բաժինը
        QString empName = sellerRaw;
        QString deptName = "Ընդհանուր";

        int openParen = sellerRaw.lastIndexOf('(');
        int closeParen = sellerRaw.lastIndexOf(')');
        if (openParen != -1 && closeParen > openParen) {
            empName = sellerRaw.left(openParen).trimmed();
            deptName = sellerRaw.mid(openParen + 1, closeParen - openParen - 1).trimmed();
        }

        deptSum[deptName] += total;
        deptCount[deptName] += 1;

        empSum[empName] += total;
        empCount[empName] += 1;
        empDeptMap[empName] = deptName;
    }

    // Լրացնում ենք Բաժինների աղյուսակը
    for (auto it = deptSum.begin(); it != deptSum.end(); ++it) {
        int row = deptStatsTable->rowCount();
        deptStatsTable->insertRow(row);
        deptStatsTable->setItem(row, 0, new QTableWidgetItem(it.key()));
        deptStatsTable->setItem(row, 1, new QTableWidgetItem(QString::number(deptCount[it.key()])));
        deptStatsTable->setItem(row, 2, new QTableWidgetItem(QString::number(it.value())));
    }

    // Լրացնում ենք Աշխատակիցների աղյուսակը
    for (auto it = empSum.begin(); it != empSum.end(); ++it) {
        int row = empStatsTable->rowCount();
        empStatsTable->insertRow(row);
        empStatsTable->setItem(row, 0, new QTableWidgetItem(it.key()));
        empStatsTable->setItem(row, 1, new QTableWidgetItem(empDeptMap[it.key()]));
        empStatsTable->setItem(row, 2, new QTableWidgetItem(QString::number(empCount[it.key()])));
        empStatsTable->setItem(row, 3, new QTableWidgetItem(QString::number(it.value())));
    }
}
void MainWindow::logStockEntry(const QString &category, const QString &barcode,
                               const QString &name, int addedQty, const QString &note) {
    QSqlQuery logQuery;
    logQuery.prepare("INSERT INTO stock_logs (log_date, admin_name, category, barcode, product_name, added_qty, note) "
                     "VALUES (:date, :admin, :cat, :bc, :name, :qty, :note)");
    logQuery.bindValue(":date", QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));
    logQuery.bindValue(":admin", currentUserName);
    logQuery.bindValue(":cat", category);
    logQuery.bindValue(":bc", barcode);
    logQuery.bindValue(":name", name);
    logQuery.bindValue(":qty", addedQty);
    logQuery.bindValue(":note", note);
    logQuery.exec();
}

void MainWindow::showStockLogsDialog() {
    QDialog logsDlg(this);
    logsDlg.setWindowTitle("Պահեստի Մուտքագրումների Պատմություն");
    logsDlg.resize(820, 460);

    QVBoxLayout *layout = new QVBoxLayout(&logsDlg);

    QLabel *title = new QLabel("Ապրանքների մուտքագրման և համալրման մատյան");
    title->setStyleSheet("font-size: 16px; font-weight: bold; color: #2c3e50;");

    QTableWidget *logsTable = new QTableWidget(0, 7);
    logsTable->setHorizontalHeaderLabels({"Ամսաթիվ և Ժամ", "Ադմին", "Բաժին", "Կոդ", "Ապրանք", "Քանակ", "Նշում"});
    logsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    logsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    logsTable->setSelectionBehavior(QAbstractItemView::SelectRows);

    QSqlQuery query("SELECT log_date, admin_name, category, barcode, product_name, added_qty, note FROM stock_logs ORDER BY id DESC");
    while (query.next()) {
        int row = logsTable->rowCount();
        logsTable->insertRow(row);

        int qty = query.value(5).toInt();
        QString qtyStr = (qty > 0) ? QString("+%1").arg(qty) : QString::number(qty);

        logsTable->setItem(row, 0, new QTableWidgetItem(query.value(0).toString()));
        logsTable->setItem(row, 1, new QTableWidgetItem(query.value(1).toString()));
        logsTable->setItem(row, 2, new QTableWidgetItem(query.value(2).toString()));
        logsTable->setItem(row, 3, new QTableWidgetItem(query.value(3).toString()));
        logsTable->setItem(row, 4, new QTableWidgetItem(query.value(4).toString()));
        logsTable->setItem(row, 5, new QTableWidgetItem(qtyStr));
        logsTable->setItem(row, 6, new QTableWidgetItem(query.value(6).toString()));

        if (qty > 0) {
            logsTable->item(row, 5)->setForeground(QColor("#27ae60"));
        } else {
            logsTable->item(row, 5)->setForeground(QColor("#c0392b"));
        }
    }

    QPushButton *closeBtn = new QPushButton("Փակել");
    closeBtn->setStyleSheet("padding: 8px 20px; font-weight: bold;");

    QHBoxLayout *btnLayout = new QHBoxLayout();
    btnLayout->addStretch();
    btnLayout->addWidget(closeBtn);

    layout->addWidget(title);
    layout->addWidget(logsTable);
    layout->addLayout(btnLayout);

    connect(closeBtn, &QPushButton::clicked, &logsDlg, &QDialog::accept);

    logsDlg.exec();
}

