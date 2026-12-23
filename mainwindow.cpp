#include "mainwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QFrame>
#include <QHeaderView>
#include <QMessageBox>
#include <QDialog>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QFile>
#include <QTextStream>
#include <QDate>
#include <QLocale>
#include <QStringList>
#include <QStyle>
struct sqlite3;
extern sqlite3 *db;
namespace {

QString resolveDatabasePath() {
    QStringList candidates = {
        QDir(QCoreApplication::applicationDirPath()).filePath("data/showroom.db"),
        QDir(QCoreApplication::applicationDirPath()).filePath("../data/showroom.db"),
        QDir(QCoreApplication::applicationDirPath()).filePath("../../data/showroom.db"),
        QDir(QCoreApplication::applicationDirPath()).filePath("../../../data/showroom.db"),
        QDir(QCoreApplication::applicationDirPath()).filePath("../../../../data/showroom.db"),
        QDir::current().filePath("data/showroom.db")
    };
    for (const QString &path : candidates) {
        if (QFileInfo::exists(path)) {
            return QDir::cleanPath(path);
        }
    }
    QString defaultDir = QDir(QCoreApplication::applicationDirPath()).filePath("data");
    QDir().mkpath(defaultDir);
    return QDir::cleanPath(QDir(defaultDir).filePath("showroom.db"));
}

QString formatMoney(double amount) {
    QLocale loc(QLocale::English);
    return "PKR " + loc.toString(amount, 'f', 0);
}

bool isSellingPriceValid(double purchaseCost, double sellingPrice) {
    return sellingPrice >= purchaseCost;
}

void styleCarTable(QTableWidget *table) {
    QStringList headers = {
        "ID", "Reg No", "Company", "Vehicle Name", "Model", "Colour",
        "Condition", "Mileage (km)", "Purchase Cost", "Selling Price", "Date Added", "Status"
    };
    table->setColumnCount(headers.size());
    table->setHorizontalHeaderLabels(headers);
    table->verticalHeader()->setVisible(false);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setAlternatingRowColors(true);
    table->setShowGrid(false);
    table->setFocusPolicy(Qt::NoFocus);
    table->verticalHeader()->setDefaultSectionSize(38);
    table->horizontalHeader()->setStretchLastSection(true);
    table->horizontalHeader()->setHighlightSections(false);
}

void styleSalesTable(QTableWidget *table) {
    QStringList headers = {
        "Sale ID", "Car ID", "Purchase Cost", "Selling Price",
        "Profit", "Date Sold", "Customer Name", "Phone No"
    };
    table->setColumnCount(headers.size());
    table->setHorizontalHeaderLabels(headers);
    table->verticalHeader()->setVisible(false);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setAlternatingRowColors(true);
    table->setShowGrid(false);
    table->setFocusPolicy(Qt::NoFocus);
    table->verticalHeader()->setDefaultSectionSize(38);
    table->horizontalHeader()->setStretchLastSection(true);
    table->horizontalHeader()->setHighlightSections(false);
}

void populateCarTable(QTableWidget *table, const Car list[], int count,
                      bool useFilteredIndices = false, const int filteredIdx[] = nullptr) {
    table->setSortingEnabled(false);
    table->clearContents();
    table->setRowCount(count);

    QLocale loc(QLocale::English);

    for (int r = 0; r < count; ++r) {
        int idx = useFilteredIndices ? filteredIdx[r] : r;
        const Car &c = list[idx];
        bool sold = isSold(c);
        QString status = sold
                             ? QString("Sold • %1").arg(QString::fromStdString(c.dateSold))
                             : "In Stock";

        QStringList rowValues = {
            QString::number(c.car_id),
            QString::fromStdString(c.registration_no),
            QString::fromStdString(c.company),
            QString::fromStdString(c.name),
            QString::number(c.model),
            QString::fromStdString(c.colour),
            QString::fromStdString(c.condition),
            loc.toString(c.mileage),
            loc.toString(c.purchaseCost, 'f', 0),
            loc.toString(c.sellingPrice, 'f', 0),
            QString::fromStdString(c.dateAdded),
            status
        };

        for (int col = 0; col < rowValues.size(); ++col) {
            QTableWidgetItem *item = new QTableWidgetItem(rowValues[col]);
            item->setFlags(item->flags() & ~Qt::ItemIsEditable);

            if (col == 0 || col == 4 || col == 6 || col == 10) {
                item->setTextAlignment(Qt::AlignCenter);
            } else if (col == 7 || col == 8 || col == 9) {
                item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
            } else {
                item->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
            }

            if (col == 1) {
                QFont f = item->font();
                f.setBold(true);
                item->setFont(f);
                item->setForeground(QColor("#38BDF8"));
            } else if (col == 9) {
                QFont f = item->font();
                f.setBold(true);
                item->setFont(f);
            } else if (col == 11) {
                QFont f = item->font();
                f.setBold(true);
                item->setFont(f);
                item->setForeground(sold ? QColor("#FBBF24") : QColor("#34D399"));
            }

            table->setItem(r, col, item);
        }
    }

    table->resizeColumnsToContents();
    table->setColumnWidth(0, 52);
    table->setColumnWidth(1, 95);
    table->setColumnWidth(3, 130);
    table->setColumnWidth(8, 125);
    table->setColumnWidth(9, 125);
}

QFrame *createKpiCard(const QString &title, QLabel *&valueLabel, const QString &accentHex) {
    QFrame *card = new QFrame();
    card->setObjectName("kpiCard");
    card->setStyleSheet(QString(
                            "QFrame#kpiCard {"
                            "  background-color: #1E293B;"
                            "  border: 1px solid #334155;"
                            "  border-left: 4px solid %1;"
                            "  border-radius: 10px;"
                            "}"
                            ).arg(accentHex));

    QVBoxLayout *v = new QVBoxLayout(card);
    v->setContentsMargins(16, 14, 16, 14);
    v->setSpacing(4);

    QLabel *lblTitle = new QLabel(title, card);
    lblTitle->setStyleSheet("color: #94A3B8; font-size: 12px; font-weight: 600; text-transform: uppercase;");

    valueLabel = new QLabel("0", card);
    valueLabel->setStyleSheet("color: #F8FAFC; font-size: 22px; font-weight: 700;");

    v->addWidget(lblTitle);
    v->addWidget(valueLabel);
    return card;
}

QWidget *createLabeledField(const QString &labelText, QWidget *inputWidget, QWidget *parent) {
    QWidget *wrap = new QWidget(parent);
    QVBoxLayout *v = new QVBoxLayout(wrap);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(6);

    QLabel *lbl = new QLabel(labelText, wrap);
    lbl->setObjectName("fieldLabel");
    v->addWidget(lbl);
    v->addWidget(inputWidget);
    return wrap;
}

QString escapeCsv(const std::string &raw) {
    QString s = QString::fromStdString(raw);
    s.replace("\"", "\"\"");
    return "\"" + s + "\"";
}

} // namespace

MainWindow::MainWindow(const QString &username, const QString &role, QWidget *parent)
    : QMainWindow(parent), m_username(username), m_role(role), m_isAdmin(role == "Admin")
{
    setWindowTitle(QString("CAR-DESK • Showroom Suite (%1)").arg(m_role));
    resize(1260, 780);
    setMinimumSize(1040, 660);

    applyModernTheme();
    buildUI();
    applyRolePermissions();

    std::string dbError;
    if (!db) {
        std::string dbPath = resolveDatabasePath().toStdString();
        if (!openDatabase(dbPath, &dbError)) {
            QMessageBox::critical(this, "Database Error",
                                  QString("Could not open database:\n%1").arg(QString::fromStdString(dbError)));
        }
    }

    if (db && (!loadCar(&dbError) || !loadSale(&dbError))) {
        QMessageBox::critical(this, "Load Error",
                              QString("Could not load database records:\n%1").arg(QString::fromStdString(dbError)));
    }

    refreshStockTable();
    refreshSalesPage();
    showStockPage();
}

MainWindow::~MainWindow()
{
    // Database connection lifetime is owned by main() so logging out does not close it.
}

void MainWindow::applyModernTheme()
{
    setStyleSheet(R"(
        QMainWindow, QWidget#centralRoot {
            background-color: #0F172A;
            color: #F8FAFC;
            font-family: "Segoe UI", "Inter", sans-serif;
            font-size: 13px;
        }
        QFrame#sidebar {
            background-color: #111827;
            border-right: 1px solid #1E293B;
        }
        QFrame#topHeader {
            background-color: #0F172A;
            border-bottom: 1px solid #1E293B;
        }
        QFrame#cardPanel {
            background-color: #1E293B;
            border: 1px solid #334155;
            border-radius: 12px;
        }
        QLabel#brandTitle {
            color: #F8FAFC;
            font-size: 20px;
            font-weight: 800;
            letter-spacing: 1px;
        }
        QLabel#brandSub {
            color: #38BDF8;
            font-size: 11px;
            font-weight: 600;
            letter-spacing: 1.5px;
        }
        QLabel#pageTitle {
            color: #F8FAFC;
            font-size: 21px;
            font-weight: 700;
        }
        QLabel#pageSubtitle {
            color: #94A3B8;
            font-size: 13px;
        }
        QLabel#fieldLabel {
            color: #CBD5E1;
            font-size: 12px;
            font-weight: 600;
        }
        QPushButton#navBtn {
            background-color: transparent;
            color: #94A3B8;
            border: none;
            border-radius: 8px;
            padding: 12px 14px;
            text-align: left;
            font-size: 14px;
            font-weight: 600;
        }
        QPushButton#navBtn:hover {
            background-color: #1E293B;
            color: #F8FAFC;
        }
        QPushButton#navBtn[active="true"] {
            background-color: #1D4ED8;
            color: #FFFFFF;
        }
        QPushButton#primaryBtn {
            background-color: #2563EB;
            color: #FFFFFF;
            border: none;
            border-radius: 8px;
            padding: 11px 22px;
            font-size: 14px;
            font-weight: 700;
        }
        QPushButton#primaryBtn:hover {
            background-color: #3B82F6;
        }
        QPushButton#primaryBtn:pressed {
            background-color: #1D4ED8;
        }
        QPushButton#secondaryBtn {
            background-color: #334155;
            color: #F8FAFC;
            border: 1px solid #475569;
            border-radius: 8px;
            padding: 10px 18px;
            font-size: 13px;
            font-weight: 600;
        }
        QPushButton#secondaryBtn:hover {
            background-color: #475569;
        }
        QLineEdit, QComboBox {
            background-color: #0F172A;
            color: #F8FAFC;
            border: 1px solid #334155;
            border-radius: 8px;
            padding: 9px 12px;
            font-size: 13px;
            selection-background-color: #2563EB;
        }
        QLineEdit:focus, QComboBox:focus {
            border: 1px solid #38BDF8;
        }
        QComboBox::drop-down {
            border: none;
            width: 26px;
        }
        QComboBox QAbstractItemView {
            background-color: #1E293B;
            color: #F8FAFC;
            selection-background-color: #2563EB;
            border: 1px solid #334155;
        }
        QTableWidget {
            background-color: #1E293B;
            alternate-background-color: #172033;
            color: #E2E8F0;
            border: 1px solid #334155;
            border-radius: 10px;
            selection-background-color: #1E3A8A;
            selection-color: #FFFFFF;
            font-size: 13px;
        }
        QTableWidget::item {
            padding: 6px 10px;
            border-bottom: 1px solid #263244;
        }
        QHeaderView::section {
            background-color: #0F172A;
            color: #94A3B8;
            font-weight: 700;
            font-size: 12px;
            padding: 10px 8px;
            border: none;
            border-bottom: 1px solid #334155;
        }
        QScrollBar:vertical {
            background: #0F172A;
            width: 10px;
            margin: 0px;
        }
        QScrollBar::handle:vertical {
            background: #334155;
            min-height: 24px;
            border-radius: 5px;
        }
        QScrollBar::handle:vertical:hover {
            background: #475569;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            height: 0px;
        }
    )");
}

void MainWindow::applyRolePermissions()
{
    btnNavAdd->setVisible(m_isAdmin);
    btnNavUpdate->setVisible(m_isAdmin);
    btnNavSell->setVisible(m_isAdmin);

    if (lblSessionInfo) {
        lblSessionInfo->setText(QString("Signed in: %1 (%2)").arg(m_username, m_role));
    }
}

void MainWindow::buildUI()
{
    QWidget *central = new QWidget(this);
    central->setObjectName("centralRoot");

    QHBoxLayout *rootLayout = new QHBoxLayout(central);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    // Left Sidebar
    QFrame *sidebar = new QFrame(central);
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(235);

    QVBoxLayout *sideLayout = new QVBoxLayout(sidebar);
    sideLayout->setContentsMargins(18, 24, 18, 20);
    sideLayout->setSpacing(8);

    QLabel *brandTitle = new QLabel("CAR-DESK", sidebar);
    brandTitle->setObjectName("brandTitle");
    QLabel *brandSub = new QLabel("SHOWROOM MANAGER", sidebar);
    brandSub->setObjectName("brandSub");

    lblSessionInfo = new QLabel(sidebar);
    lblSessionInfo->setStyleSheet("color: #CBD5E1; font-size: 12px; font-weight: 600; padding-top: 4px;");

    sideLayout->addWidget(brandTitle);
    sideLayout->addWidget(brandSub);
    sideLayout->addWidget(lblSessionInfo);
    sideLayout->addSpacing(20);

    btnNavStock = new QPushButton("  Inventory Overview", sidebar);
    btnNavAdd = new QPushButton("  Add New Vehicle", sidebar);
    btnNavFilter = new QPushButton("  Search & Filter", sidebar);
    btnNavUpdate = new QPushButton("  Update Vehicle", sidebar);
    btnNavSell = new QPushButton("  Sell Vehicle", sidebar);

    QList<QPushButton*> navButtons = {btnNavStock, btnNavAdd, btnNavFilter, btnNavUpdate, btnNavSell};
    for (QPushButton *btn : navButtons) {
        btn->setObjectName("navBtn");
        btn->setCursor(Qt::PointingHandCursor);
        sideLayout->addWidget(btn);
    }

    sideLayout->addStretch();

    QLabel *footerHint = new QLabel(
        m_isAdmin
            ? "Tip: Double-click any car row\nto load it into Update Vehicle."
            : "Standard User View:\nBrowse stock and filter vehicles.",
        sidebar);
    footerHint->setStyleSheet("color: #64748B; font-size: 11px; line-height: 1.4;");
    sideLayout->addWidget(footerHint);
    sideLayout->addSpacing(8);

    btnLogout = new QPushButton("Logout", sidebar);
    btnLogout->setObjectName("secondaryBtn");
    btnLogout->setCursor(Qt::PointingHandCursor);
    sideLayout->addWidget(btnLogout);

    // Right Content Column
    QWidget *rightArea = new QWidget(central);
    QVBoxLayout *rightLayout = new QVBoxLayout(rightArea);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(0);

    QFrame *topHeader = new QFrame(rightArea);
    topHeader->setObjectName("topHeader");
    QVBoxLayout *headerLayout = new QVBoxLayout(topHeader);
    headerLayout->setContentsMargins(28, 18, 28, 18);
    headerLayout->setSpacing(4);

    lblPageTitle = new QLabel("Inventory Overview", topHeader);
    lblPageTitle->setObjectName("pageTitle");
    lblPageSubtitle = new QLabel("Live showroom vehicle stock, pricing, and availability", topHeader);
    lblPageSubtitle->setObjectName("pageSubtitle");

    headerLayout->addWidget(lblPageTitle);
    headerLayout->addWidget(lblPageSubtitle);

    stackedWidget = new QStackedWidget(rightArea);
    stackedWidget->addWidget(createStockPage());   // 0
    stackedWidget->addWidget(createAddPage());     // 1
    stackedWidget->addWidget(createFilterPage());  // 2
    stackedWidget->addWidget(createUpdatePage());  // 3
    stackedWidget->addWidget(createSellPage());    // 4

    rightLayout->addWidget(topHeader);
    rightLayout->addWidget(stackedWidget, 1);

    rootLayout->addWidget(sidebar);
    rootLayout->addWidget(rightArea, 1);
    setCentralWidget(central);

    connect(btnNavStock, &QPushButton::clicked, this, &MainWindow::showStockPage);
    connect(btnNavAdd, &QPushButton::clicked, this, &MainWindow::showAddPage);
    connect(btnNavFilter, &QPushButton::clicked, this, &MainWindow::showFilterPage);
    connect(btnNavUpdate, &QPushButton::clicked, this, &MainWindow::showUpdatePage);
    connect(btnNavSell, &QPushButton::clicked, this, &MainWindow::showSellPage);
    connect(btnLogout, &QPushButton::clicked, this, &MainWindow::handleLogout);

    connect(btnSaveCar, &QPushButton::clicked, this, &MainWindow::handleSaveCar);
    connect(btnSearch, &QPushButton::clicked, this, &MainWindow::handleSearchCars);
    connect(btnClearFilter, &QPushButton::clicked, this, &MainWindow::handleClearFilters);
    connect(btnLoadCarForUpdate, &QPushButton::clicked, this, &MainWindow::handleLoadCarForUpdate);
    connect(btnMarkSoldToday, &QPushButton::clicked, this, &MainWindow::handleMarkSoldToday);
    connect(btnUpdateCar, &QPushButton::clicked, this, &MainWindow::handleUpdateCar);

    connect(btnLoadCarForSale, &QPushButton::clicked, this, &MainWindow::handleLoadCarForSale);
    connect(btnCompleteSale, &QPushButton::clicked, this, &MainWindow::handleCompleteSale);
    connect(btnExportCsv, &QPushButton::clicked, this, &MainWindow::handleExportSalesCsv);

    if (m_isAdmin) {
        connect(tableStock, &QTableWidget::cellDoubleClicked, this, &MainWindow::handleTableDoubleClick);
        connect(tableFilterResults, &QTableWidget::cellDoubleClicked, this, &MainWindow::handleTableDoubleClick);
    }
}

void MainWindow::setActiveNav(QPushButton *activeBtn)
{
    QList<QPushButton*> navButtons = {btnNavStock, btnNavAdd, btnNavFilter, btnNavUpdate, btnNavSell};
    for (QPushButton *btn : navButtons) {
        btn->setProperty("active", btn == activeBtn);
        btn->style()->unpolish(btn);
        btn->style()->polish(btn);
    }
}

void MainWindow::handleLogout()
{
    m_logoutRequested = true;
    close();
}

QWidget *MainWindow::createStockPage()
{
    QWidget *page = new QWidget();
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setContentsMargins(28, 22, 28, 24);
    layout->setSpacing(18);

    QHBoxLayout *kpiLayout = new QHBoxLayout();
    kpiLayout->setSpacing(16);
    kpiLayout->addWidget(createKpiCard("Total Vehicles", lblTotalCars, "#38BDF8"));
    kpiLayout->addWidget(createKpiCard("Available In Stock", lblInStock, "#10B981"));
    kpiLayout->addWidget(createKpiCard("Vehicles Sold", lblSoldCars, "#F59E0B"));
    kpiLayout->addWidget(createKpiCard("In-Stock Value", lblStockValue, "#8B5CF6"));

    tableStock = new QTableWidget(page);
    styleCarTable(tableStock);

    layout->addLayout(kpiLayout);
    layout->addWidget(tableStock, 1);
    return page;
}

QWidget *MainWindow::createAddPage()
{
    QWidget *page = new QWidget();
    QVBoxLayout *outer = new QVBoxLayout(page);
    outer->setContentsMargins(28, 22, 28, 24);

    QFrame *card = new QFrame(page);
    card->setObjectName("cardPanel");
    QVBoxLayout *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(26, 24, 26, 24);
    cardLayout->setSpacing(18);

    QGridLayout *grid = new QGridLayout();
    grid->setHorizontalSpacing(20);
    grid->setVerticalSpacing(16);

    addReg = new QLineEdit(card);
    addReg->setPlaceholderText("e.g. LHR-789");
    addCompany = new QLineEdit(card);
    addCompany->setPlaceholderText("e.g. TOYOTA");
    addName = new QLineEdit(card);
    addName->setPlaceholderText("e.g. COROLLA GRANDE");
    addModel = new QLineEdit(card);
    addModel->setPlaceholderText("1990 - 2027");
    addColour = new QLineEdit(card);
    addColour->setPlaceholderText("e.g. WHITE");
    addCondition = new QComboBox(card);
    addCondition->addItems({"New", "Used"});
    addMileage = new QLineEdit(card);
    addMileage->setPlaceholderText("0 for New, or km driven");
    addDate = new QLineEdit(card);
    addDate->setText(QDate::currentDate().toString("yyyy-MM-dd"));
    addDate->setPlaceholderText("YYYY-MM-DD");
    addPurchaseCost = new QLineEdit(card);
    addPurchaseCost->setPlaceholderText("e.g. 6500000");
    addSellingPrice = new QLineEdit(card);
    addSellingPrice->setPlaceholderText("e.g. 6950000");

    grid->addWidget(createLabeledField("Registration Number *", addReg, card), 0, 0);
    grid->addWidget(createLabeledField("Company / Make *", addCompany, card), 0, 1);
    grid->addWidget(createLabeledField("Vehicle Name *", addName, card), 1, 0);
    grid->addWidget(createLabeledField("Model Year (1990 - 2027) *", addModel, card), 1, 1);
    grid->addWidget(createLabeledField("Colour *", addColour, card), 2, 0);
    grid->addWidget(createLabeledField("Condition *", addCondition, card), 2, 1);
    grid->addWidget(createLabeledField("Mileage (km)", addMileage, card), 3, 0);
    grid->addWidget(createLabeledField("Date Added (YYYY-MM-DD) *", addDate, card), 3, 1);
    grid->addWidget(createLabeledField("Purchase Cost (PKR) *", addPurchaseCost, card), 4, 0);
    grid->addWidget(createLabeledField("Selling Price (PKR) *", addSellingPrice, card), 4, 1);

    QHBoxLayout *btnRow = new QHBoxLayout();
    btnSaveCar = new QPushButton("Save Vehicle to Inventory", card);
    btnSaveCar->setObjectName("primaryBtn");
    btnSaveCar->setCursor(Qt::PointingHandCursor);
    btnRow->addStretch();
    btnRow->addWidget(btnSaveCar);

    cardLayout->addLayout(grid);
    cardLayout->addSpacing(8);
    cardLayout->addLayout(btnRow);

    outer->addWidget(card);
    outer->addStretch();
    return page;
}

QWidget *MainWindow::createFilterPage()
{
    QWidget *page = new QWidget();
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setContentsMargins(28, 22, 28, 24);
    layout->setSpacing(18);

    QFrame *filterCard = new QFrame(page);
    filterCard->setObjectName("cardPanel");
    QVBoxLayout *cardLayout = new QVBoxLayout(filterCard);
    cardLayout->setContentsMargins(22, 18, 22, 18);
    cardLayout->setSpacing(14);

    QGridLayout *grid = new QGridLayout();
    grid->setHorizontalSpacing(16);
    grid->setVerticalSpacing(12);

    filterId = new QLineEdit(filterCard);
    filterId->setPlaceholderText("Exact Car ID");
    filterReg = new QLineEdit(filterCard);
    filterReg->setPlaceholderText("e.g. ICT-321");
    filterCompany = new QLineEdit(filterCard);
    filterCompany->setPlaceholderText("e.g. HONDA");
    filterName = new QLineEdit(filterCard);
    filterName->setPlaceholderText("e.g. CIVIC");
    filterModel = new QLineEdit(filterCard);
    filterModel->setPlaceholderText("e.g. 2026");
    filterColour = new QLineEdit(filterCard);
    filterColour->setPlaceholderText("e.g. BLACK");

    grid->addWidget(createLabeledField("Car ID", filterId, filterCard), 0, 0);
    grid->addWidget(createLabeledField("Registration No", filterReg, filterCard), 0, 1);
    grid->addWidget(createLabeledField("Company", filterCompany, filterCard), 0, 2);
    grid->addWidget(createLabeledField("Vehicle Name", filterName, filterCard), 1, 0);
    grid->addWidget(createLabeledField("Model Year", filterModel, filterCard), 1, 1);
    grid->addWidget(createLabeledField("Colour", filterColour, filterCard), 1, 2);

    QHBoxLayout *actionRow = new QHBoxLayout();
    btnClearFilter = new QPushButton("Clear Filters", filterCard);
    btnClearFilter->setObjectName("secondaryBtn");
    btnClearFilter->setCursor(Qt::PointingHandCursor);

    btnSearch = new QPushButton("Search Vehicles", filterCard);
    btnSearch->setObjectName("primaryBtn");
    btnSearch->setCursor(Qt::PointingHandCursor);

    actionRow->addStretch();
    actionRow->addWidget(btnClearFilter);
    actionRow->addWidget(btnSearch);

    cardLayout->addLayout(grid);
    cardLayout->addLayout(actionRow);

    tableFilterResults = new QTableWidget(page);
    styleCarTable(tableFilterResults);

    layout->addWidget(filterCard);
    layout->addWidget(tableFilterResults, 1);
    return page;
}

QWidget *MainWindow::createUpdatePage()
{
    QWidget *page = new QWidget();
    QVBoxLayout *outer = new QVBoxLayout(page);
    outer->setContentsMargins(28, 22, 28, 24);
    outer->setSpacing(16);

    QFrame *lookupCard = new QFrame(page);
    lookupCard->setObjectName("cardPanel");
    QHBoxLayout *loadRow = new QHBoxLayout(lookupCard);
    loadRow->setContentsMargins(22, 16, 22, 16);
    loadRow->setSpacing(12);

    updSearchId = new QLineEdit(lookupCard);
    updSearchId->setPlaceholderText("Enter Car ID (e.g. 12) to load vehicle record...");
    btnLoadCarForUpdate = new QPushButton("Load Vehicle", lookupCard);
    btnLoadCarForUpdate->setObjectName("secondaryBtn");
    btnLoadCarForUpdate->setCursor(Qt::PointingHandCursor);

    loadRow->addWidget(updSearchId, 1);
    loadRow->addWidget(btnLoadCarForUpdate);

    QFrame *editCard = new QFrame(page);
    editCard->setObjectName("cardPanel");
    QVBoxLayout *editLayout = new QVBoxLayout(editCard);
    editLayout->setContentsMargins(26, 22, 26, 22);
    editLayout->setSpacing(16);

    QGridLayout *grid = new QGridLayout();
    grid->setHorizontalSpacing(20);
    grid->setVerticalSpacing(14);

    updReg = new QLineEdit(editCard);
    updCompany = new QLineEdit(editCard);
    updName = new QLineEdit(editCard);
    updModel = new QLineEdit(editCard);
    updColour = new QLineEdit(editCard);
    updCondition = new QComboBox(editCard);
    updCondition->addItems({"New", "Used"});
    updMileage = new QLineEdit(editCard);
    updDate = new QLineEdit(editCard);
    updPurchaseCost = new QLineEdit(editCard);
    updSellingPrice = new QLineEdit(editCard);
    updDateSold = new QLineEdit(editCard);
    updDateSold->setPlaceholderText("Leave empty if unsold, or YYYY-MM-DD");

    grid->addWidget(createLabeledField("Registration Number *", updReg, editCard), 0, 0);
    grid->addWidget(createLabeledField("Company / Make *", updCompany, editCard), 0, 1);
    grid->addWidget(createLabeledField("Vehicle Name *", updName, editCard), 1, 0);
    grid->addWidget(createLabeledField("Model Year (1990 - 2027) *", updModel, editCard), 1, 1);
    grid->addWidget(createLabeledField("Colour *", updColour, editCard), 2, 0);
    grid->addWidget(createLabeledField("Condition *", updCondition, editCard), 2, 1);
    grid->addWidget(createLabeledField("Mileage (km)", updMileage, editCard), 3, 0);
    grid->addWidget(createLabeledField("Date Added (YYYY-MM-DD) *", updDate, editCard), 3, 1);
    grid->addWidget(createLabeledField("Purchase Cost (PKR) *", updPurchaseCost, editCard), 4, 0);
    grid->addWidget(createLabeledField("Selling Price (PKR) *", updSellingPrice, editCard), 4, 1);
    grid->addWidget(createLabeledField("Date Sold (YYYY-MM-DD)", updDateSold, editCard), 5, 0);

    QHBoxLayout *btnRow = new QHBoxLayout();
    btnMarkSoldToday = new QPushButton("Fill Today's Date as Sold", editCard);
    btnMarkSoldToday->setObjectName("secondaryBtn");
    btnMarkSoldToday->setCursor(Qt::PointingHandCursor);

    btnUpdateCar = new QPushButton("Save Changes", editCard);
    btnUpdateCar->setObjectName("primaryBtn");
    btnUpdateCar->setCursor(Qt::PointingHandCursor);

    btnRow->addWidget(btnMarkSoldToday);
    btnRow->addStretch();
    btnRow->addWidget(btnUpdateCar);

    editLayout->addLayout(grid);
    editLayout->addSpacing(6);
    editLayout->addLayout(btnRow);

    outer->addWidget(lookupCard);
    outer->addWidget(editCard);
    outer->addStretch();
    return page;
}

QWidget *MainWindow::createSellPage()
{
    QWidget *page = new QWidget();
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setContentsMargins(28, 22, 28, 24);
    layout->setSpacing(16);

    QHBoxLayout *kpiRow = new QHBoxLayout();
    kpiRow->setSpacing(16);
    kpiRow->addWidget(createKpiCard("Total Sales Profit", lblTotalProfit, "#10B981"));
    kpiRow->addWidget(createKpiCard("Completed Sales", lblSalesCount, "#38BDF8"));

    QFrame *saleCard = new QFrame(page);
    saleCard->setObjectName("cardPanel");
    QVBoxLayout *saleLayout = new QVBoxLayout(saleCard);
    saleLayout->setContentsMargins(22, 18, 22, 18);
    saleLayout->setSpacing(14);

    QHBoxLayout *lookupRow = new QHBoxLayout();
    lookupRow->setSpacing(12);
    sellSearchId = new QLineEdit(saleCard);
    sellSearchId->setPlaceholderText("Enter available Car ID to sell (e.g. 5)...");
    btnLoadCarForSale = new QPushButton("Select Car", saleCard);
    btnLoadCarForSale->setObjectName("secondaryBtn");
    btnLoadCarForSale->setCursor(Qt::PointingHandCursor);
    lookupRow->addWidget(sellSearchId, 1);
    lookupRow->addWidget(btnLoadCarForSale);

    QHBoxLayout *summaryRow = new QHBoxLayout();
    lblSelectedCarSummary = new QLabel("Selected Vehicle: None", saleCard);
    lblSelectedCarSummary->setStyleSheet("color: #E2E8F0; font-weight: 600;");
    lblExpectedProfit = new QLabel("Sale Profit: PKR 0", saleCard);
    lblExpectedProfit->setStyleSheet("color: #34D399; font-weight: 700;");
    summaryRow->addWidget(lblSelectedCarSummary, 1);
    summaryRow->addWidget(lblExpectedProfit);

    QGridLayout *grid = new QGridLayout();
    grid->setHorizontalSpacing(16);
    grid->setVerticalSpacing(12);

    sellDateSold = new QLineEdit(saleCard);
    sellDateSold->setText(QDate::currentDate().toString("yyyy-MM-dd"));
    sellDateSold->setPlaceholderText("YYYY-MM-DD");

    sellCustomerName = new QLineEdit(saleCard);
    sellCustomerName->setPlaceholderText("Customer full name");

    sellPhoneNo = new QLineEdit(saleCard);
    sellPhoneNo->setPlaceholderText("e.g. 0300-1234567");

    grid->addWidget(createLabeledField("Date Sold (YYYY-MM-DD) *", sellDateSold, saleCard), 0, 0);
    grid->addWidget(createLabeledField("Customer Name *", sellCustomerName, saleCard), 0, 1);
    grid->addWidget(createLabeledField("Customer Phone No", sellPhoneNo, saleCard), 0, 2);

    QHBoxLayout *actionRow = new QHBoxLayout();
    btnExportCsv = new QPushButton("Export Sales CSV", saleCard);
    btnExportCsv->setObjectName("secondaryBtn");
    btnExportCsv->setCursor(Qt::PointingHandCursor);

    btnCompleteSale = new QPushButton("Record Sale", saleCard);
    btnCompleteSale->setObjectName("primaryBtn");
    btnCompleteSale->setCursor(Qt::PointingHandCursor);

    actionRow->addWidget(btnExportCsv);
    actionRow->addStretch();
    actionRow->addWidget(btnCompleteSale);

    saleLayout->addLayout(lookupRow);
    saleLayout->addLayout(summaryRow);
    saleLayout->addLayout(grid);
    saleLayout->addLayout(actionRow);

    tableSales = new QTableWidget(page);
    styleSalesTable(tableSales);

    layout->addLayout(kpiRow);
    layout->addWidget(saleCard);
    layout->addWidget(tableSales, 1);
    return page;
}

void MainWindow::showStockPage()
{
    refreshStockTable();
    stackedWidget->setCurrentIndex(0);
    setActiveNav(btnNavStock);
    lblPageTitle->setText("Inventory Overview");
    lblPageSubtitle->setText("Live showroom vehicle stock, pricing, and availability");
}

void MainWindow::showAddPage()
{
    if (!m_isAdmin) {
        QMessageBox::warning(this, "Access Denied", "Only Admin can add vehicles.");
        return;
    }
    stackedWidget->setCurrentIndex(1);
    setActiveNav(btnNavAdd);
    lblPageTitle->setText("Add New Vehicle");
    lblPageSubtitle->setText("Register a new car into the SQLite showroom inventory");
}

void MainWindow::showFilterPage()
{
    stackedWidget->setCurrentIndex(2);
    setActiveNav(btnNavFilter);
    lblPageTitle->setText("Search & Filter");
    lblPageSubtitle->setText("Find matching cars by ID, registration, make, model, or colour");
}

void MainWindow::showUpdatePage()
{
    if (!m_isAdmin) {
        QMessageBox::warning(this, "Access Denied", "Only Admin can update vehicles.");
        return;
    }
    stackedWidget->setCurrentIndex(3);
    setActiveNav(btnNavUpdate);
    lblPageTitle->setText("Update Vehicle");
    lblPageSubtitle->setText("Edit existing vehicle records in the SQLite database");
}

void MainWindow::showSellPage()
{
    if (!m_isAdmin) {
        QMessageBox::warning(this, "Access Denied", "Only Admin can sell vehicles or view profit reports.");
        return;
    }
    refreshSalesPage();
    stackedWidget->setCurrentIndex(4);
    setActiveNav(btnNavSell);
    lblPageTitle->setText("Sell Vehicle & Profit Report");
    lblPageSubtitle->setText("Record car sales, track total profit, and export sales history");
}

void MainWindow::refreshStockTable()
{
    int inStock = 0;
    double inStockValue = 0.0;

    for (int i = 0; i < carCount; ++i) {
        if (!isSold(cars[i])) {
            inStock++;
            inStockValue += cars[i].sellingPrice;
        }
    }

    lblTotalCars->setText(QString::number(carCount));
    lblInStock->setText(QString::number(inStock));
    lblSoldCars->setText(QString::number(carCount - inStock));
    lblStockValue->setText(formatMoney(inStockValue));

    populateCarTable(tableStock, cars, carCount);
}

void MainWindow::refreshSalesPage()
{
    if (lblTotalProfit) {
        lblTotalProfit->setText(formatMoney(TotalProfit));
    }
    if (lblSalesCount) {
        lblSalesCount->setText(QString::number(Sales_Count));
    }
    if (!tableSales) {
        return;
    }

    tableSales->setSortingEnabled(false);
    tableSales->clearContents();
    tableSales->setRowCount(Sales_Count);

    QLocale loc(QLocale::English);

    for (int r = 0; r < Sales_Count; ++r) {
        const Sale_Record &s = sale_record[r];
        QStringList rowValues = {
            QString::number(s.sale_id),
            QString::number(s.car_id),
            loc.toString(s.purchaseCost, 'f', 0),
            loc.toString(s.sellingPrice, 'f', 0),
            loc.toString(s.profit, 'f', 0),
            QString::fromStdString(s.dateSold),
            QString::fromStdString(s.customer_name),
            QString::fromStdString(s.phone_no)
        };

        for (int col = 0; col < rowValues.size(); ++col) {
            QTableWidgetItem *item = new QTableWidgetItem(rowValues[col]);
            item->setFlags(item->flags() & ~Qt::ItemIsEditable);

            if (col == 0 || col == 1 || col == 5) {
                item->setTextAlignment(Qt::AlignCenter);
            } else if (col == 2 || col == 3 || col == 4) {
                item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
            } else {
                item->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
            }

            if (col == 4) {
                QFont f = item->font();
                f.setBold(true);
                item->setFont(f);
                item->setForeground(s.profit >= 0.0 ? QColor("#34D399") : QColor("#F87171"));
            }

            tableSales->setItem(r, col, item);
        }
    }

    tableSales->resizeColumnsToContents();
}

void MainWindow::clearAddForm()
{
    addReg->clear();
    addCompany->clear();
    addName->clear();
    addModel->clear();
    addColour->clear();
    addCondition->setCurrentIndex(0);
    addMileage->clear();
    addDate->setText(QDate::currentDate().toString("yyyy-MM-dd"));
    addPurchaseCost->clear();
    addSellingPrice->clear();
}

void MainWindow::clearUpdateForm()
{
    activeUpdateCarId = -1;
    updReg->clear();
    updCompany->clear();
    updName->clear();
    updModel->clear();
    updColour->clear();
    updCondition->setCurrentIndex(0);
    updMileage->clear();
    updDate->clear();
    updPurchaseCost->clear();
    updSellingPrice->clear();
    updDateSold->clear();
}

void MainWindow::clearSaleForm()
{
    activeSaleCarId = -1;
    sellSearchId->clear();
    lblSelectedCarSummary->setText("Selected Vehicle: None");
    lblExpectedProfit->setText("Sale Profit: PKR 0");
    sellDateSold->setText(QDate::currentDate().toString("yyyy-MM-dd"));
    sellCustomerName->clear();
    sellPhoneNo->clear();
}

void MainWindow::handleSaveCar()
{
    if (!m_isAdmin) {
        QMessageBox::warning(this, "Access Denied", "Only Admin can add vehicles.");
        return;
    }

    if (carCount >= MAX_CARS) {
        QMessageBox::warning(this, "Stock Full",
                             QString("Stock is full (%1 cars).").arg(MAX_CARS));
        return;
    }

    std::string reg = toUpperText(trimText(addReg->text().toStdString()));
    if (!isNotEmpty(reg)) {
        QMessageBox::warning(this, "Validation", "Registration number cannot be empty.");
        return;
    }
    if (!isRegistrationUnique(reg, cars, carCount, -1)) {
        QMessageBox::warning(this, "Validation", "This registration number already exists.");
        return;
    }

    std::string company = toUpperText(trimText(addCompany->text().toStdString()));
    if (!isNotEmpty(company)) {
        QMessageBox::warning(this, "Validation", "Company name cannot be empty.");
        return;
    }

    std::string name = toUpperText(trimText(addName->text().toStdString()));
    if (!isNotEmpty(name)) {
        QMessageBox::warning(this, "Validation", "Car name cannot be empty.");
        return;
    }

    std::string modelStr = removeSpaces(addModel->text().toStdString());
    if (!isWholeNumberInRange(modelStr, 1990, 2027)) {
        QMessageBox::warning(this, "Validation", "Model year must be a whole number from 1990 to 2027.");
        return;
    }

    std::string colour = toUpperText(trimText(addColour->text().toStdString()));
    if (!isNotEmpty(colour)) {
        QMessageBox::warning(this, "Validation", "Colour cannot be empty.");
        return;
    }

    std::string condition = addCondition->currentText().toStdString();
    int mileage = 0;
    if (condition == "Used") {
        std::string mileageStr = removeSpaces(addMileage->text().toStdString());
        if (!isWholeNumberInRange(mileageStr, 0, 999999)) {
            QMessageBox::warning(this, "Validation", "Mileage must be a whole number from 0 to 999999.");
            return;
        }
        mileage = std::stoi(mileageStr);
    }

    std::string dateAdded = removeSpaces(addDate->text().toStdString());
    if (!isValidDate(dateAdded)) {
        QMessageBox::warning(this, "Validation",
                             "Date must be a real date in the form YYYY-MM-DD, year 2000 to 2100.");
        return;
    }

    std::string purchaseStr = removeSpaces(addPurchaseCost->text().toStdString());
    if (!isPositiveNumber(purchaseStr, 100000000.0)) {
        QMessageBox::warning(this, "Validation",
                             "Cost must be a number above 0 and up to 100000000.");
        return;
    }

    std::string sellingStr = removeSpaces(addSellingPrice->text().toStdString());
    if (!isPositiveNumber(sellingStr, 1000000000.0)) {
        QMessageBox::warning(this, "Validation",
                             "Price must be a number above 0 and up to 1000000000.");
        return;
    }

    double purchaseCost = std::stod(purchaseStr);
    double sellingPrice = std::stod(sellingStr);
    if (!isSellingPriceValid(purchaseCost, sellingPrice)) {
        QMessageBox::warning(this, "Validation",
                             "Selling price cannot be lower than the purchase cost.");
        return;
    }

    Car newCar;
    newCar.car_id = nextCarId;
    newCar.registration_no = reg;
    newCar.company = company;
    newCar.name = name;
    newCar.model = std::stoi(modelStr);
    newCar.colour = colour;
    newCar.condition = condition;
    newCar.mileage = mileage;
    newCar.dateAdded = dateAdded;
    newCar.purchaseCost = purchaseCost;
    newCar.sellingPrice = sellingPrice;
    newCar.dateSold = "";

    std::string errMsg;
    if (!saveCar(newCar, &errMsg)) {
        QMessageBox::critical(this, "Database Error",
                              QString("Could not save the car:\n%1").arg(QString::fromStdString(errMsg)));
        return;
    }

    nextCarId++;
    cars[carCount] = newCar;
    carCount++;
    refreshStockTable();
    clearAddForm();

    QMessageBox::information(this, "Saved",
                             QString("Vehicle added successfully! Car ID: %1").arg(newCar.car_id));
    showStockPage();
}

void MainWindow::handleSearchCars()
{
    searchCar target;

    std::string idStr = removeSpaces(filterId->text().toStdString());
    if (isWholeNumberInRange(idStr, 1, 1000000000)) {
        target.id = std::stoi(idStr);
    }

    target.Registration = toUpperText(trimText(filterReg->text().toStdString()));
    target.company = toUpperText(trimText(filterCompany->text().toStdString()));
    target.name = toUpperText(trimText(filterName->text().toStdString()));

    std::string modelStr = removeSpaces(filterModel->text().toStdString());
    if (isWholeNumberInRange(modelStr, 1990, 2027)) {
        target.model = std::stoi(modelStr);
    }

    target.colour = toUpperText(trimText(filterColour->text().toStdString()));

    int matchedIndices[MAX_CARS];
    int matchCount = 0;

    for (int i = 0; i < carCount; ++i) {
        if (matchCarSingle(cars[i], target.id, target.Registration, target.company,
                           target.name, target.model, target.colour)) {
            matchedIndices[matchCount++] = i;
        }
    }

    populateCarTable(tableFilterResults, cars, matchCount, true, matchedIndices);

    if (matchCount == 0) {
        QMessageBox::information(this, "Search", "No matching vehicle found.");
    }
}

void MainWindow::handleClearFilters()
{
    filterId->clear();
    filterReg->clear();
    filterCompany->clear();
    filterName->clear();
    filterModel->clear();
    filterColour->clear();
    tableFilterResults->clearContents();
    tableFilterResults->setRowCount(0);
}

void MainWindow::loadCarByIdIntoUpdateForm(int targetId)
{
    for (int i = 0; i < carCount; ++i) {
        if (cars[i].car_id == targetId) {
            activeUpdateCarId = cars[i].car_id;
            updSearchId->setText(QString::number(targetId));
            updReg->setText(QString::fromStdString(cars[i].registration_no));
            updCompany->setText(QString::fromStdString(cars[i].company));
            updName->setText(QString::fromStdString(cars[i].name));
            updModel->setText(QString::number(cars[i].model));
            updColour->setText(QString::fromStdString(cars[i].colour));
            updCondition->setCurrentIndex(cars[i].condition == "Used" ? 1 : 0);
            updMileage->setText(QString::number(cars[i].mileage));
            updDate->setText(QString::fromStdString(cars[i].dateAdded));
            updPurchaseCost->setText(QString::number(cars[i].purchaseCost, 'f', 0));
            updSellingPrice->setText(QString::number(cars[i].sellingPrice, 'f', 0));
            updDateSold->setText(QString::fromStdString(cars[i].dateSold));
            return;
        }
    }

    clearUpdateForm();
    QMessageBox::warning(this, "Not Found", "No such car ID in database.");
}

void MainWindow::handleLoadCarForUpdate()
{
    std::string idStr = removeSpaces(updSearchId->text().toStdString());
    if (!isWholeNumberInRange(idStr, 1, 1000000000)) {
        QMessageBox::warning(this, "Validation", "Enter a valid positive Car ID.");
        return;
    }
    loadCarByIdIntoUpdateForm(std::stoi(idStr));
}

void MainWindow::handleMarkSoldToday()
{
    if (activeUpdateCarId <= 0) {
        QMessageBox::warning(this, "No Car Loaded", "Load a vehicle by ID first.");
        return;
    }
    updDateSold->setText(QDate::currentDate().toString("yyyy-MM-dd"));
}

void MainWindow::handleTableDoubleClick(int row, int)
{
    if (!m_isAdmin) {
        return;
    }
    QTableWidget *senderTable = qobject_cast<QTableWidget*>(sender());
    if (!senderTable || !senderTable->item(row, 0)) {
        return;
    }
    int carId = senderTable->item(row, 0)->text().toInt();
    showUpdatePage();
    loadCarByIdIntoUpdateForm(carId);
}

void MainWindow::handleUpdateCar()
{
    if (!m_isAdmin) {
        QMessageBox::warning(this, "Access Denied", "Only Admin can update vehicles.");
        return;
    }

    if (activeUpdateCarId <= 0) {
        QMessageBox::warning(this, "No Car Loaded", "Load a vehicle by ID first before updating.");
        return;
    }

    int idx = -1;
    for (int i = 0; i < carCount; ++i) {
        if (cars[i].car_id == activeUpdateCarId) {
            idx = i;
            break;
        }
    }
    if (idx == -1) {
        QMessageBox::warning(this, "Not Found", "No such car ID in database.");
        return;
    }

    std::string reg = toUpperText(trimText(updReg->text().toStdString()));
    if (!isNotEmpty(reg)) {
        QMessageBox::warning(this, "Validation", "Registration number cannot be empty.");
        return;
    }
    if (!isRegistrationUnique(reg, cars, carCount, cars[idx].car_id)) {
        QMessageBox::warning(this, "Validation", "This registration number already exists.");
        return;
    }

    std::string company = toUpperText(trimText(updCompany->text().toStdString()));
    if (!isNotEmpty(company)) {
        QMessageBox::warning(this, "Validation", "Company name cannot be empty.");
        return;
    }

    std::string name = toUpperText(trimText(updName->text().toStdString()));
    if (!isNotEmpty(name)) {
        QMessageBox::warning(this, "Validation", "Car name cannot be empty.");
        return;
    }

    std::string modelStr = removeSpaces(updModel->text().toStdString());
    if (!isWholeNumberInRange(modelStr, 1990, 2027)) {
        QMessageBox::warning(this, "Validation", "Model year must be a whole number from 1990 to 2027.");
        return;
    }

    std::string colour = toUpperText(trimText(updColour->text().toStdString()));
    if (!isNotEmpty(colour)) {
        QMessageBox::warning(this, "Validation", "Colour cannot be empty.");
        return;
    }

    std::string condition = updCondition->currentText().toStdString();
    int mileage = 0;
    if (condition == "Used") {
        std::string mileageStr = removeSpaces(updMileage->text().toStdString());
        if (!isWholeNumberInRange(mileageStr, 0, 999999)) {
            QMessageBox::warning(this, "Validation", "Mileage must be a whole number from 0 to 999999.");
            return;
        }
        mileage = std::stoi(mileageStr);
    }

    std::string dateAdded = removeSpaces(updDate->text().toStdString());
    if (!isValidDate(dateAdded)) {
        QMessageBox::warning(this, "Validation",
                             "Date must be a real date in the form YYYY-MM-DD, year 2000 to 2100.");
        return;
    }

    std::string purchaseStr = removeSpaces(updPurchaseCost->text().toStdString());
    if (!isPositiveNumber(purchaseStr, 100000000.0)) {
        QMessageBox::warning(this, "Validation",
                             "Cost must be a number above 0 and up to 100000000.");
        return;
    }

    std::string sellingStr = removeSpaces(updSellingPrice->text().toStdString());
    if (!isPositiveNumber(sellingStr, 1000000000.0)) {
        QMessageBox::warning(this, "Validation",
                             "Price must be a number above 0 and up to 1000000000.");
        return;
    }

    double purchaseCost = std::stod(purchaseStr);
    double sellingPrice = std::stod(sellingStr);
    if (!isSellingPriceValid(purchaseCost, sellingPrice)) {
        QMessageBox::warning(this, "Validation",
                             "Selling price cannot be lower than the purchase cost.");
        return;
    }

    std::string dateSold = removeSpaces(updDateSold->text().toStdString());
    if (!dateSold.empty() && !isValidDate(dateSold)) {
        QMessageBox::warning(this, "Validation",
                             "Date sold must be empty or a real date in the form YYYY-MM-DD (2000-2100).");
        return;
    }

    Car updated = cars[idx];
    updated.registration_no = reg;
    updated.company = company;
    updated.name = name;
    updated.model = std::stoi(modelStr);
    updated.colour = colour;
    updated.condition = condition;
    updated.mileage = mileage;
    updated.dateAdded = dateAdded;
    updated.purchaseCost = purchaseCost;
    updated.sellingPrice = sellingPrice;
    updated.dateSold = dateSold;

    std::string errMsg;
    if (!updateCarInDB(updated, &errMsg)) {
        QMessageBox::critical(this, "Database Error",
                              QString("Could not update car:\n%1").arg(QString::fromStdString(errMsg)));
        return;
    }

    loadCar(&errMsg);
    refreshStockTable();
    QMessageBox::information(this, "Updated", "Vehicle details updated successfully!");
    showStockPage();
}

void MainWindow::loadCarByIdIntoSaleForm(int targetId)
{
    for (int i = 0; i < carCount; ++i) {
        if (cars[i].car_id == targetId) {
            if (isSold(cars[i])) {
                activeSaleCarId = -1;
                lblSelectedCarSummary->setText("Selected Vehicle: None");
                lblExpectedProfit->setText("Sale Profit: PKR 0");
                QMessageBox::warning(this, "Already Sold",
                                     QString("Car ID %1 is already marked as sold on %2.")
                                         .arg(targetId)
                                         .arg(QString::fromStdString(cars[i].dateSold)));
                return;
            }

            activeSaleCarId = cars[i].car_id;
            sellSearchId->setText(QString::number(targetId));
            lblSelectedCarSummary->setText(
                QString("Selected: #%1 • %2 %3 (%4) | Reg: %5 | Price: %6")
                    .arg(cars[i].car_id)
                    .arg(QString::fromStdString(cars[i].company))
                    .arg(QString::fromStdString(cars[i].name))
                    .arg(cars[i].model)
                    .arg(QString::fromStdString(cars[i].registration_no))
                    .arg(formatMoney(cars[i].sellingPrice)));

            double expectedProfit = cars[i].sellingPrice - cars[i].purchaseCost;
            lblExpectedProfit->setText(QString("Sale Profit: %1").arg(formatMoney(expectedProfit)));
            return;
        }
    }

    activeSaleCarId = -1;
    lblSelectedCarSummary->setText("Selected Vehicle: None");
    lblExpectedProfit->setText("Sale Profit: PKR 0");
    QMessageBox::warning(this, "Not Found", "No such car ID in inventory.");
}

void MainWindow::handleLoadCarForSale()
{
    std::string idStr = removeSpaces(sellSearchId->text().toStdString());
    if (!isWholeNumberInRange(idStr, 1, 1000000000)) {
        QMessageBox::warning(this, "Validation", "Enter a valid positive Car ID.");
        return;
    }
    loadCarByIdIntoSaleForm(std::stoi(idStr));
}

void MainWindow::handleCompleteSale()
{
    if (!m_isAdmin) {
        QMessageBox::warning(this, "Access Denied", "Only Admin can record vehicle sales.");
        return;
    }

    if (Sales_Count >= MAX_SALES_RECORDS) {
        QMessageBox::warning(this, "Sales Full", "Sales records limit reached.");
        return;
    }

    if (activeSaleCarId <= 0) {
        QMessageBox::warning(this, "No Vehicle Selected", "Select an available Car ID first.");
        return;
    }

    int idx = -1;
    for (int i = 0; i < carCount; ++i) {
        if (cars[i].car_id == activeSaleCarId) {
            idx = i;
            break;
        }
    }
    if (idx == -1) {
        QMessageBox::warning(this, "Not Found", "Selected vehicle no longer exists.");
        return;
    }
    if (isSold(cars[idx])) {
        QMessageBox::warning(this, "Already Sold", "This vehicle has already been sold.");
        return;
    }

    std::string dateSold = removeSpaces(sellDateSold->text().toStdString());
    if (!isValidDate(dateSold)) {
        QMessageBox::warning(this, "Validation",
                             "Sold date must be a real date in YYYY-MM-DD format (2000-2100).");
        return;
    }

    std::string customer = toUpperText(trimText(sellCustomerName->text().toStdString()));
    if (!isNotEmpty(customer)) {
        QMessageBox::warning(this, "Validation", "Customer name cannot be empty.");
        return;
    }

    std::string phone = trimText(sellPhoneNo->text().toStdString());

    Sale_Record rec;
    rec.sale_id = nextSaleID;
    rec.car_id = cars[idx].car_id;
    rec.purchaseCost = cars[idx].purchaseCost;
    rec.sellingPrice = cars[idx].sellingPrice;
    rec.profit = cars[idx].sellingPrice - cars[idx].purchaseCost;
    rec.dateSold = dateSold;
    rec.customer_name = customer;
    rec.phone_no = phone;

    std::string errMsg;
    if (!saveSale(rec, &errMsg)) {
        QMessageBox::critical(this, "Database Error",
                              QString("Could not record sale:\n%1").arg(QString::fromStdString(errMsg)));
        return;
    }

    loadCar(&errMsg);
    loadSale(&errMsg);
    refreshStockTable();
    refreshSalesPage();
    clearSaleForm();

    QMessageBox::information(this, "Sale Recorded",
                             QString("Sale #%1 recorded! Profit: %2")
                                 .arg(rec.sale_id)
                                 .arg(formatMoney(rec.profit)));
}

void MainWindow::handleExportSalesCsv()
{
    if (!m_isAdmin) {
        QMessageBox::warning(this, "Access Denied", "Only Admin can export sales reports.");
        return;
    }

    if (Sales_Count == 0) {
        QMessageBox::information(this, "No Sales", "No sales recorded yet to export.");
        return;
    }

    QString outPath = QDir(QCoreApplication::applicationDirPath()).filePath("report.csv");
    QFile file(outPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "Export Error",
                              QString("Could not write CSV report at:\n%1").arg(outPath));
        return;
    }

    QTextStream out(&file);
    out << "sale_id,car_id,purchaseCost,sellingPrice,profit,dateSold,customer_name,phone_no\n";
    for (int i = 0; i < Sales_Count; ++i) {
        const Sale_Record &s = sale_record[i];
        out << s.sale_id << ","
            << s.car_id << ","
            << QString::number(s.purchaseCost, 'f', 2) << ","
            << QString::number(s.sellingPrice, 'f', 2) << ","
            << QString::number(s.profit, 'f', 2) << ","
            << QString::fromStdString(s.dateSold) << ","
            << escapeCsv(s.customer_name) << ","
            << escapeCsv(s.phone_no) << "\n";
    }
    file.close();

    QMessageBox::information(this, "Exported",
                             QString("Sales report saved to:\n%1").arg(QDir::cleanPath(outPath)));
}
