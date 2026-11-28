#ifndef RETURNDIALOG_H
#define RETURNDIALOG_H

#include <QDialog>
#include <QComboBox>
#include <QSpinBox>
#include <QLineEdit>
#include <QLabel>

class ReturnDialog : public QDialog {
    Q_OBJECT

public:
    explicit ReturnDialog(QWidget *parent = nullptr);

private slots:
    void onProductChanged(int index);
    void updateRefundTotal();
    void processReturn();

private:
    QComboBox *productCombo;
    QLabel *priceInfoLabel;
    QSpinBox *qtySpin;
    QLineEdit *reasonEdit;
    QLabel *refundTotalLabel;

    double currentUnitPrice = 0.0;
    QString currentBarcode;
    QString currentProductName;

    void loadProducts();
};

#endif // RETURNDIALOG_H
