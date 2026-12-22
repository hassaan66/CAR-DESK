#include "sqlite3.h"
#include "showroom_backend.h"
#include <algorithm>
#include <cctype>
using namespace std;

sqlite3 *db = nullptr;

Car cars[MAX_CARS];
int carCount = 0;
int nextCarId = 1; // only ever goes up, so an ID is never reused

Sale_Record sale_record[MAX_SALES_RECORDS];
int Sales_Count = 0;
int nextSaleID = 1;
double TotalProfit = 0.0;

// A car counts as sold once it has a sold date
bool isSold(const Car &car)
{
    return !car.dateSold.empty();
}

// ===================== Cleaning helpers =====================

string trimText(string text)
{
    size_t first = text.find_first_not_of(" \t");
    if (first == string::npos)
    {
        return "";
    }
    return text.substr(first, text.find_last_not_of(" \t") - first + 1);
}

string removeSpaces(string text)
{
    text.erase(remove(text.begin(), text.end(), ' '), text.end());
    return text;
}

string toUpperText(string text)
{
    transform(text.begin(), text.end(), text.begin(),
              [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return text;
}

// ========================= Validators =========================

bool isNotEmpty(const string &text)
{
    return text.find_first_not_of(" \t") != string::npos;
}

bool isWholeNumberInRange(const string &text, int minValue, int maxValue)
{
    if (text.empty() || text.find_first_not_of("0123456789") != string::npos)
    {
        return false;
    }
    if (text.length() > 9)
    {
        return false;
    }
    int value = stoi(text);
    return value >= minValue && value <= maxValue;
}

bool isPositiveNumber(const string &text, double maxValue)
{
    if (text.empty() || text.length() > 12)
    {
        return false;
    }
    if (text.find_first_not_of("0123456789.") != string::npos)
    {
        return false;
    }
    if (text.find_first_of("0123456789") == string::npos)
    {
        return false;
    }
    if (count(text.begin(), text.end(), '.') > 1)
    {
        return false;
    }
    double value = stod(text);
    return value > 0 && value <= maxValue;
}

bool isLeapYear(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

int daysInMonth(int year, int month)
{
    if (month == 2)
    {
        return isLeapYear(year) ? 29 : 28;
    }
    if (month == 4 || month == 6 || month == 9 || month == 11)
    {
        return 30;
    }
    return 31;
}

bool isValidDate(const string &text)
{
    if (text.length() != 10 || text[4] != '-' || text[7] != '-')
    {
        return false;
    }
    string digits = text.substr(0, 4) + text.substr(5, 2) + text.substr(8, 2);
    if (digits.find_first_not_of("0123456789") != string::npos)
    {
        return false;
    }
    int year = stoi(text.substr(0, 4));
    int month = stoi(text.substr(5, 2));
    int day = stoi(text.substr(8, 2));
    if (year < 2000 || year > 2100)
    {
        return false;
    }
    if (month < 1 || month > 12)
    {
        return false;
    }
    return day >= 1 && day <= daysInMonth(year, month);
}

bool isRegistrationUnique(const string &registration, const Car list[], int total, int ignoreCarId)
{
    string normalizedTarget = toUpperText(trimText(registration));
    for (int i = 0; i < total; i++)
    {
        if (list[i].car_id != ignoreCarId && toUpperText(list[i].registration_no) == normalizedTarget)
        {
            return false;
        }
    }
    return true;
}

static string readText(sqlite3_stmt *stmt, int index)
{
    const unsigned char *text = sqlite3_column_text(stmt, index);
    return text ? reinterpret_cast<const char *>(text) : "";
}

// ============= Database & Auth logic =============

bool openDatabase(const string &dbPath, string *errOut)
{
    int returnValue = sqlite3_open(dbPath.c_str(), &db);
    if (returnValue != SQLITE_OK)
    {
        if (errOut && db)
        {
            *errOut = sqlite3_errmsg(db);
        }
        closeDatabase();
        return false;
    }

    sqlite3_exec(db, "PRAGMA foreign_keys = ON;", 0, 0, nullptr);

    string sqlQuery1 = "CREATE TABLE IF NOT EXISTS Cars("
                       "car_id INTEGER PRIMARY KEY AUTOINCREMENT, "
                       "registration_no TEXT NOT NULL UNIQUE, "
                       "company TEXT NOT NULL, "
                       "name TEXT NOT NULL, "
                       "model INTEGER NOT NULL, "
                       "colour TEXT NOT NULL, "
                       "condition TEXT NOT NULL, "
                       "mileage INTEGER NOT NULL, "
                       "purchaseCost REAL NOT NULL, "
                       "sellingPrice REAL NOT NULL, "
                       "dateAdded TEXT NOT NULL, "
                       "dateSold TEXT NOT NULL DEFAULT ''"
                       ");";

    string sqlQuery2 = "CREATE TABLE IF NOT EXISTS Sales("
                       "sale_id INTEGER PRIMARY KEY AUTOINCREMENT, "
                       "car_id INTEGER NOT NULL UNIQUE, "
                       "purchaseCost REAL NOT NULL, "
                       "sellingPrice REAL NOT NULL, "
                       "profit REAL NOT NULL, "
                       "dateSold TEXT NOT NULL, "
                       "customer_name TEXT NOT NULL, "
                       "phone_no TEXT NOT NULL, "
                       "FOREIGN KEY (car_id) REFERENCES Cars(car_id)"
                       ");";

    string sqlQuery3 = "CREATE TABLE IF NOT EXISTS Users("
                       "user_id INTEGER PRIMARY KEY AUTOINCREMENT, "
                       "username TEXT NOT NULL UNIQUE, "
                       "password TEXT NOT NULL, "
                       "role TEXT NOT NULL CHECK(role IN ('Admin', 'User'))"
                       ");";

    string seedUsers = "INSERT OR IGNORE INTO Users (username, password, role) VALUES "
                       "('admin', 'admin123', 'Admin'), "
                       "('user', 'user123', 'User');";

    char *errMsg = nullptr;
    const char *queries[] = {
        sqlQuery1.c_str(),
        sqlQuery2.c_str(),
        sqlQuery3.c_str(),
        seedUsers.c_str()
    };

    for (const char *q : queries)
    {
        returnValue = sqlite3_exec(db, q, 0, 0, &errMsg);
        if (returnValue != SQLITE_OK)
        {
            if (errOut && errMsg)
            {
                *errOut = errMsg;
            }
            sqlite3_free(errMsg);
            return false;
        }
    }

    return true;
}

void closeDatabase()
{
    if (db != nullptr)
    {
        sqlite3_close(db);
        db = nullptr;
    }
}

bool authenticateUser(const string &username,
                      const string &password,
                      string &roleOut,
                      string *errOut)
{
    roleOut.clear();
    if (!db)
    {
        if (errOut)
        {
            *errOut = "Database is not open.";
        }
        return false;
    }

    sqlite3_stmt *stmt = nullptr;
    const char *sql = "SELECT role FROM Users WHERE username = ? AND password = ?;";

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK)
    {
        if (errOut)
        {
            *errOut = sqlite3_errmsg(db);
        }
        return false;
    }

    sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, password.c_str(), -1, SQLITE_TRANSIENT);

    bool ok = false;
    if (sqlite3_step(stmt) == SQLITE_ROW)
    {
        roleOut = readText(stmt, 0);
        ok = !roleOut.empty();
    }

    sqlite3_finalize(stmt);
    return ok;
}

bool saveCar(const Car &car, string *errOut)
{
    sqlite3_stmt *stmt = nullptr;
    const char *sql =
        "INSERT INTO Cars (car_id, registration_no, company, name, model, colour, condition, "
        "mileage, purchaseCost, sellingPrice, dateAdded, dateSold) "
        "VALUES (?,?,?,?,?,?,?,?,?,?,?,?);";
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK)
    {
        if (errOut)
        {
            *errOut = sqlite3_errmsg(db);
        }
        return false;
    }
    sqlite3_bind_int(stmt, 1, car.car_id);
    sqlite3_bind_text(stmt, 2, car.registration_no.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, car.company.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, car.name.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 5, car.model);
    sqlite3_bind_text(stmt, 6, car.colour.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 7, car.condition.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 8, car.mileage);
    sqlite3_bind_double(stmt, 9, car.purchaseCost);
    sqlite3_bind_double(stmt, 10, car.sellingPrice);
    sqlite3_bind_text(stmt, 11, car.dateAdded.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 12, car.dateSold.c_str(), -1, SQLITE_TRANSIENT);

    bool ok = (sqlite3_step(stmt) == SQLITE_DONE);
    if (!ok && errOut)
    {
        *errOut = sqlite3_errmsg(db);
    }
    sqlite3_finalize(stmt);
    return ok;
}

bool updateCarInDB(const Car &car, string *errOut)
{
    sqlite3_stmt *stmt = nullptr;
    const char *sql =
        "UPDATE Cars SET "
        "registration_no = ?, company = ?, name = ?, model = ?, colour = ?, "
        "condition = ?, mileage = ?, purchaseCost = ?, sellingPrice = ?, "
        "dateAdded = ?, dateSold = ? "
        "WHERE car_id = ?;";

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK)
    {
        if (errOut)
        {
            *errOut = sqlite3_errmsg(db);
        }
        return false;
    }

    sqlite3_bind_text(stmt, 1, car.registration_no.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, car.company.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, car.name.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 4, car.model);
    sqlite3_bind_text(stmt, 5, car.colour.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 6, car.condition.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 7, car.mileage);
    sqlite3_bind_double(stmt, 8, car.purchaseCost);
    sqlite3_bind_double(stmt, 9, car.sellingPrice);
    sqlite3_bind_text(stmt, 10, car.dateAdded.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 11, car.dateSold.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 12, car.car_id);

    bool ok = (sqlite3_step(stmt) == SQLITE_DONE);
    if (!ok && errOut)
    {
        *errOut = sqlite3_errmsg(db);
    }
    sqlite3_finalize(stmt);
    return ok;
}

bool saveSale(const Sale_Record &sale, string *errOut)
{
    sqlite3_stmt *stmt = nullptr;
    if (sqlite3_exec(db, "BEGIN;", 0, 0, nullptr) != SQLITE_OK)
    {
        if (errOut)
        {
            *errOut = sqlite3_errmsg(db);
        }
        return false;
    }

    const char *sql =
        "INSERT INTO Sales (sale_id, car_id, purchaseCost, sellingPrice, profit, "
        "dateSold, customer_name, phone_no) "
        "VALUES (?,?,?,?,?,?,?,?);";

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK)
    {
        if (errOut)
        {
            *errOut = sqlite3_errmsg(db);
        }
        sqlite3_exec(db, "ROLLBACK;", 0, 0, nullptr);
        return false;
    }

    sqlite3_bind_int(stmt, 1, sale.sale_id);
    sqlite3_bind_int(stmt, 2, sale.car_id);
    sqlite3_bind_double(stmt, 3, sale.purchaseCost);
    sqlite3_bind_double(stmt, 4, sale.sellingPrice);
    sqlite3_bind_double(stmt, 5, sale.profit);
    sqlite3_bind_text(stmt, 6, sale.dateSold.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 7, sale.customer_name.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 8, sale.phone_no.c_str(), -1, SQLITE_TRANSIENT);

    bool ok = (sqlite3_step(stmt) == SQLITE_DONE);
    sqlite3_finalize(stmt);

    if (!ok)
    {
        if (errOut)
        {
            *errOut = sqlite3_errmsg(db);
        }
        sqlite3_exec(db, "ROLLBACK;", 0, 0, nullptr);
        return false;
    }

    stmt = nullptr;
    const char *sql2 = "UPDATE Cars SET dateSold = ? WHERE car_id = ?;";
    if (sqlite3_prepare_v2(db, sql2, -1, &stmt, nullptr) != SQLITE_OK)
    {
        if (errOut)
        {
            *errOut = sqlite3_errmsg(db);
        }
        sqlite3_exec(db, "ROLLBACK;", 0, 0, nullptr);
        return false;
    }

    sqlite3_bind_text(stmt, 1, sale.dateSold.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 2, sale.car_id);
    ok = (sqlite3_step(stmt) == SQLITE_DONE);
    sqlite3_finalize(stmt);

    if (ok)
    {
        sqlite3_exec(db, "COMMIT;", 0, 0, nullptr);
    }
    else
    {
        if (errOut)
        {
            *errOut = sqlite3_errmsg(db);
        }
        sqlite3_exec(db, "ROLLBACK;", 0, 0, nullptr);
    }
    return ok;
}

bool loadCar(string *errOut)
{
    carCount = 0;
    nextCarId = 1;
    sqlite3_stmt *stmt = nullptr;
    const char *sql = "SELECT car_id, registration_no, company, name, model, colour, condition,"
                      "mileage, purchaseCost, sellingPrice, dateAdded, dateSold FROM Cars ORDER BY car_id";
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK)
    {
        if (errOut)
        {
            *errOut = sqlite3_errmsg(db);
        }
        return false;
    }
    while (sqlite3_step(stmt) == SQLITE_ROW && carCount < MAX_CARS)
    {
        cars[carCount].car_id = sqlite3_column_int(stmt, 0);
        cars[carCount].registration_no = readText(stmt, 1);
        cars[carCount].company = readText(stmt, 2);
        cars[carCount].name = readText(stmt, 3);
        cars[carCount].model = sqlite3_column_int(stmt, 4);
        cars[carCount].colour = readText(stmt, 5);
        cars[carCount].condition = readText(stmt, 6);
        cars[carCount].mileage = sqlite3_column_int(stmt, 7);
        cars[carCount].purchaseCost = sqlite3_column_double(stmt, 8);
        cars[carCount].sellingPrice = sqlite3_column_double(stmt, 9);
        cars[carCount].dateAdded = readText(stmt, 10);
        cars[carCount].dateSold = readText(stmt, 11);
        if (cars[carCount].car_id >= nextCarId)
        {
            nextCarId = cars[carCount].car_id + 1;
        }
        carCount++;
    }
    sqlite3_finalize(stmt);
    return true;
}

bool loadSale(string *errOut)
{
    TotalProfit = 0.0;
    Sales_Count = 0;
    nextSaleID = 1;
    sqlite3_stmt *stmt = nullptr;
    const char *sql = "SELECT sale_id, car_id, purchaseCost, sellingPrice, profit,"
                      "dateSold, customer_name, phone_no FROM Sales ORDER BY sale_id";
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK)
    {
        if (errOut)
        {
            *errOut = sqlite3_errmsg(db);
        }
        return false;
    }
    while (sqlite3_step(stmt) == SQLITE_ROW && Sales_Count < MAX_SALES_RECORDS)
    {
        sale_record[Sales_Count].sale_id = sqlite3_column_int(stmt, 0);
        sale_record[Sales_Count].car_id = sqlite3_column_int(stmt, 1);
        sale_record[Sales_Count].purchaseCost = sqlite3_column_double(stmt, 2);
        sale_record[Sales_Count].sellingPrice = sqlite3_column_double(stmt, 3);
        sale_record[Sales_Count].profit = sqlite3_column_double(stmt, 4);
        sale_record[Sales_Count].dateSold = readText(stmt, 5);
        sale_record[Sales_Count].customer_name = readText(stmt, 6);
        sale_record[Sales_Count].phone_no = readText(stmt, 7);
        if (sale_record[Sales_Count].sale_id >= nextSaleID)
        {
            nextSaleID = sale_record[Sales_Count].sale_id + 1;
        }
        TotalProfit += sale_record[Sales_Count].profit;
        Sales_Count++;
    }
    sqlite3_finalize(stmt);
    return true;
}

bool matchCarSingle(const Car &car,
                    int id,
                    const string &Registration,
                    const string &company,
                    const string &name,
                    int model,
                    const string &colour)
{
    if (id > 0 && car.car_id != id)
        return false;
    if (!Registration.empty() && car.registration_no != Registration)
        return false;
    if (!company.empty() && car.company != company)
        return false;
    if (!name.empty() && car.name != name)
        return false;
    if (model >= 1990 && car.model != model)
        return false;
    if (!colour.empty() && car.colour != colour)
        return false;
    return true;
}