#include "returndialog.h"
#include <QVBoxLayout>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QSqlQuery>
#include <QMessageBox>
#include <QDateTime>

ReturnDialog::ReturnDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle("Ապրանքի Հետ Վերադարձի Ձևակերպում");
    setFixedSize(420, 310);

    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QLabel *titleLabel = new QLabel("Ապրանքի Հետ Վերադարձ");
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet("font-size: 16px; font-weight: bold; color: #8e44ad; margin-bottom: 5px;");

    QFormLayout *formLayout = new QFormLayout();

    productCombo = new QComboBox();
    productCombo->setEditable(true); // Թույլ է տալիս նաև գրելով որոնել
    productCombo->setInsertPolicy(QComboBox::NoInsert);

    priceInfoLabel = new QLabel("Միավորի գինը՝ 0 ֏ | Պահեստում՝ 0 հատ");
    priceInfoLabel->setStyleSheet("color: #555; font-size: 12px;");

    qtySpin = new QSpinBox();
    qtySpin->setRange(1, 1000);
    qtySpin->setValue(1);

    reasonEdit = new QLineEdit();
    reasonEdit->setPlaceholderText("Օր.՝ Չափսը չհամապատասխանեց (ոչ պարտադիր)");

    formLayout->addRow("Ընտրեք ապրանքը՝", productCombo);
    formLayout->addRow("", priceInfoLabel);
    formLayout->addRow("Վերադարձվող քանակ՝", qtySpin);
    formLayout->addRow("Պատճառ / Նշում՝", reasonEdit);

    refundTotalLabel = new QLabel("Վերադարձվող գումար՝ 0 ֏");
    refundTotalLabel->setAlignment(Qt::AlignCenter);
    refundTotalLabel->setStyleSheet("font-size: 16px; font-weight: bold; color: #c0392b; background-color: #fadbd8; padding: 8px; border-radius: 5px;");

    QHBoxLayout *btnLayout = new QHBoxLayout();
    QPushButton *cancelBtn = new QPushButton("Չեղարկել");
    QPushButton *confirmBtn = new QPushButton("Հաստատել Վերադարձը");
    confirmBtn->setStyleSheet("background-color: #8e44ad; color: white; font-weight: bold; padding: 8px 15px;");

    btnLayout->addWidget(cancelBtn);
    btnLayout->addStretch();
    btnLayout->addWidget(confirmBtn);

    mainLayout->addWidget(titleLabel);
    mainLayout->addLayout(formLayout);
    mainLayout->addWidget(refundTotalLabel);
    mainLayout->addLayout(btnLayout);

    connect(productCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &ReturnDialog::onProductChanged);
    connect(qtySpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ReturnDialog::updateRefundTotal);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    connect(confirmBtn, &QPushButton::clicked, this, &ReturnDialog::processReturn);

    loadProducts();
}

void ReturnDialog::loadProducts() {
    productCombo->clear();
    QSqlQuery query("SELECT barcode, name, price, stock FROM products ORDER BY name ASC");
    while (query.next()) {
        QString barcode = query.value(0).toString();
        QString name = query.value(1).toString();
        double price = query.value(2).toDouble();
        int stock = query.value(3).toInt();

        QString displayText = QString("%1 — %2").arg(barcode, name);
        // Պահում ենք ապրանքի տվյալները տարրի ներսում
        QVariantList itemData;
        itemData << barcode << name << price << stock;
        productCombo->addItem(displayText, itemData);
    }

    if (productCombo->count() > 0) {
        onProductChanged(0);
    }
}

void ReturnDialog::onProductChanged(int index) {
    if (index < 0) return;

    QVariantList data = productCombo->itemData(index).toList();
    if (data.size() < 4) return;

    currentBarcode = data[0].toString();
    currentProductName = data[1].toString();
    currentUnitPrice = data[2].toDouble();
    int stock = data[3].toInt();

    priceInfoLabel->setText(QString("Միավորի գինը՝ %1 ֏ | Պահեստում՝ %2 հատ").arg(currentUnitPrice).arg(stock));
    updateRefundTotal();
}

void ReturnDialog::updateRefundTotal() {
    double total = currentUnitPrice * qtySpin->value();
    refundTotalLabel->setText(QString("Վերադարձվող գումար՝ %1 ֏").arg(total));
}

void ReturnDialog::processReturn() {
    if (productCombo->currentIndex() < 0 || currentBarcode.isEmpty()) {
        QMessageBox::warning(this, "Սխալ", "Խնդրում ենք ցուցակից ընտրել ապրանք։");
        return;
    }

    int returnQty = qtySpin->value();
    double refundAmount = currentUnitPrice * returnQty;
    QString reason = reasonEdit->text().trimmed();

    // 1. Ավելացնում ենք քանակը պահեստի մնացորդին
    QSqlQuery updateStock;
    updateStock.prepare("UPDATE products SET stock = stock + :qty WHERE barcode = :barcode");
    updateStock.bindValue(":qty", returnQty);
    updateStock.bindValue(":barcode", currentBarcode);
    updateStock.exec();

    // 2. Գրանցում ենք վերադարձը sales աղյուսակում
    QString currentDateTime = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");
    QString summary = QString("[ՎԵՐԱԴԱՐՁ] %1 (%2 հատ)").arg(currentProductName).arg(returnQty);
    if (!reason.isEmpty()) {
        summary += QString(" — Պատճառ՝ %1").arg(reason);
    }

    QSqlQuery refundQuery;
    refundQuery.prepare("INSERT INTO sales (sale_date, seller, items, discount, total) "
                        "VALUES (:date, 'Ադմին', :items, 0, :total)");
    refundQuery.bindValue(":date", currentDateTime);
    refundQuery.bindValue(":items", summary);
    refundQuery.bindValue(":total", -refundAmount);
    refundQuery.exec();

    QMessageBox::information(this, "Հաջողվեց",
                             QString("Վերադարձը հաջողությամբ գրանցվեց։\nՊահեստի մնացորդը թարմացվեց։"));

    accept(); // Փակում ենք պատուհանը և վերադարձնում QDialog::Accepted
}
