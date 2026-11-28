#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLineEdit>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QTableWidget>
#include <QLabel>
#include <QTabWidget>
#include <QComboBox>

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(const QString &role, const QString &fullName, const QString &department, QWidget *parent = nullptr);
    ~MainWindow();
    bool isLoggedOut() const { return loggedOut; }

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    // Վաճառքի սլոթեր
    void addToCart();
    void removeFromCart();
    void recalculateTotal();
    void finishSale();
    void handleLogout();

    // Պահեստի (Admin) սլոթեր
    void addProductToDB();
    void updateProductInDB();
    void onWarehouseRowSelected();
    void loadProductsFromDB();
    void deleteProductFromDB();

    // Հաշվետվությունների և վերադարձի սլոթեր
    void loadSalesHistory();
    void handleReturnProduct();
    void onHistoryRowDoubleClicked(int row, int column);

    // Օգտատերերի և բաժինների կառավարման սլոթեր
    void addUserToDB();
    void updateUserInDB();
    void onUserRowSelected();
    void loadUsersFromDB();
    void deleteUserFromDB();
    void loadStatistics();
    void showStockLogsDialog();



private:
    QString currentRole;
    QString currentUserName;
    QString currentDepartment;
    bool loggedOut = false;
    QTabWidget *tabWidget;

    // Վաճառքի էջի տարրեր
    QLineEdit *searchEdit;
    QSpinBox *qtySpin;
    QSpinBox *discountSpin;
    QTableWidget *table;
    QLabel *totalLabel;
    double totalSum = 0.0;
    double finalSum = 0.0;
    QComboBox *paymentMethodCombo;


    // Պահեստի էջի տարրեր
    QComboBox *filterCategoryCombo = nullptr;
    QComboBox *adminCategoryCombo;
    QLineEdit *adminBarcodeEdit;
    QLineEdit *adminNameEdit;
    QDoubleSpinBox *adminPriceSpin;
    QSpinBox *adminStockSpin;
    QTableWidget *warehouseTable = nullptr;

    // Հաշվետվությունների էջի տարրեր
    QTableWidget *salesHistoryTable = nullptr;
    QLabel *todayRevenueLabel;
    QLabel *totalRevenueLabel;
    QLabel *todayCashLabel;
    QLabel *todayCardLabel;


    // Օգտատերերի էջի տարրեր
    QLineEdit *newUsernameEdit;
    QLineEdit *newPasswordEdit;
    QLineEdit *newFullNameEdit;
    QComboBox *newRoleCombo;
    QComboBox *newDepartmentCombo;
    QTableWidget *usersTable = nullptr;

    QWidget* createSalesTab();
    QWidget* createAdminWarehouseTab();
    QWidget* createReportsTab();
    QWidget* createUsersTab();
    // Վիճակագրության էջի տարրեր
    QComboBox *productSelectCombo;
    // Վիճակագրության էջի տարրեր
    QComboBox *statsPeriodCombo;
    QTableWidget *deptStatsTable;
    QTableWidget *empStatsTable;


    QWidget* createStatisticsTab();


    void showReceiptDialog(const QString &receiptId, const QString &dateTime, const QString &seller,
                           const QString &payMethod, const QString &itemsHtml,
                           double subtotal, int discount, double finalTotal,
                           double cashGiven = 0.0, double changeAmount = 0.0);

    void logStockEntry(const QString &category, const QString &barcode,
                       const QString &name, int addedQty, const QString &note);

    void loadProductsForCashier();


};
#endif // MAINWINDOW_H
