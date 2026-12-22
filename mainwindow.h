#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QPushButton>
#include <QStackedWidget>
#include <QLabel>
#include <QTableWidget>
#include <QLineEdit>
#include <QComboBox>
#include <QString>
#include "backend/showroom_backend.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(const QString &username, const QString &role, QWidget *parent = nullptr);
    ~MainWindow();

    bool logoutRequested() const { return m_logoutRequested; }

private slots:
    void showStockPage();
    void showAddPage();
    void showFilterPage();
    void showUpdatePage();
    void showSellPage();
    void handleLogout();

    void handleSaveCar();
    void handleSearchCars();
    void handleClearFilters();
    void handleLoadCarForUpdate();
    void handleUpdateCar();
    void handleMarkSoldToday();
    void handleTableDoubleClick(int row, int column);

    void handleLoadCarForSale();
    void handleCompleteSale();
    void handleExportSalesCsv();

private:
    void buildUI();
    void applyModernTheme();
    void applyRolePermissions();
    void setActiveNav(QPushButton *activeBtn);

    QWidget *createStockPage();
    QWidget *createAddPage();
    QWidget *createFilterPage();
    QWidget *createUpdatePage();
    QWidget *createSellPage();

    void refreshStockTable();
    void refreshSalesPage();
    void clearAddForm();
    void clearUpdateForm();
    void clearSaleForm();
    void loadCarByIdIntoUpdateForm(int targetId);
    void loadCarByIdIntoSaleForm(int targetId);

    // Session & Role
    QString m_username;
    QString m_role;
    bool m_isAdmin = false;
    bool m_logoutRequested = false;

    // Header & Sidebar Navigation
    QLabel *lblPageTitle = nullptr;
    QLabel *lblPageSubtitle = nullptr;
    QLabel *lblSessionInfo = nullptr;
    QPushButton *btnNavStock = nullptr;
    QPushButton *btnNavAdd = nullptr;
    QPushButton *btnNavFilter = nullptr;
    QPushButton *btnNavUpdate = nullptr;
    QPushButton *btnNavSell = nullptr;
    QPushButton *btnLogout = nullptr;
    QStackedWidget *stackedWidget = nullptr;

    // Page 0: Stock Summary KPI Cards & Table
    QLabel *lblTotalCars = nullptr;
    QLabel *lblInStock = nullptr;
    QLabel *lblSoldCars = nullptr;
    QLabel *lblStockValue = nullptr;
    QTableWidget *tableStock = nullptr;

    // Page 1: Add Car
    QLineEdit *addReg = nullptr;
    QLineEdit *addCompany = nullptr;
    QLineEdit *addName = nullptr;
    QLineEdit *addModel = nullptr;
    QLineEdit *addColour = nullptr;
    QComboBox *addCondition = nullptr;
    QLineEdit *addMileage = nullptr;
    QLineEdit *addDate = nullptr;
    QLineEdit *addPurchaseCost = nullptr;
    QLineEdit *addSellingPrice = nullptr;
    QPushButton *btnSaveCar = nullptr;

    // Page 2: Filter & Search
    QLineEdit *filterId = nullptr;
    QLineEdit *filterReg = nullptr;
    QLineEdit *filterCompany = nullptr;
    QLineEdit *filterName = nullptr;
    QLineEdit *filterModel = nullptr;
    QLineEdit *filterColour = nullptr;
    QPushButton *btnSearch = nullptr;
    QPushButton *btnClearFilter = nullptr;
    QTableWidget *tableFilterResults = nullptr;

    // Page 3: Update Car
    QLineEdit *updSearchId = nullptr;
    QPushButton *btnLoadCarForUpdate = nullptr;
    QLineEdit *updReg = nullptr;
    QLineEdit *updCompany = nullptr;
    QLineEdit *updName = nullptr;
    QLineEdit *updModel = nullptr;
    QLineEdit *updColour = nullptr;
    QComboBox *updCondition = nullptr;
    QLineEdit *updMileage = nullptr;
    QLineEdit *updDate = nullptr;
    QLineEdit *updPurchaseCost = nullptr;
    QLineEdit *updSellingPrice = nullptr;
    QLineEdit *updDateSold = nullptr;
    QPushButton *btnMarkSoldToday = nullptr;
    QPushButton *btnUpdateCar = nullptr;
    int activeUpdateCarId = -1;

    // Page 4: Sell Car, Total Profit & Sales History
    QLabel *lblTotalProfit = nullptr;
    QLabel *lblSalesCount = nullptr;
    QLineEdit *sellSearchId = nullptr;
    QPushButton *btnLoadCarForSale = nullptr;
    QLabel *lblSelectedCarSummary = nullptr;
    QLabel *lblExpectedProfit = nullptr;
    QLineEdit *sellDateSold = nullptr;
    QLineEdit *sellCustomerName = nullptr;
    QLineEdit *sellPhoneNo = nullptr;
    QPushButton *btnCompleteSale = nullptr;
    QPushButton *btnExportCsv = nullptr;
    QTableWidget *tableSales = nullptr;
    int activeSaleCarId = -1;
};

#endif // MAINWINDOW_H