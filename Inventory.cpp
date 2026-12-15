#include <iostream>
#include <string>
#include <iomanip>
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <windows.h>
#include <fstream>
#include "lib/sqlite/sqlite3.h"
using namespace std;

const int MAX_CARS = 5000;
const int MAX_SALES_RECORDS = MAX_CARS;

sqlite3 *db = nullptr;

struct Car
{
  int car_id;
  string registration_no;
  string company;
  string name;
  int model; // model year, e.g. 2021
  string colour;
  string condition; // New or Used
  int mileage;      // in km
  double purchaseCost;
  double sellingPrice;
  string dateAdded; // YYYY-MM-DD
  string dateSold;  // empty while the car is unsold
};

struct searchCar
{
  int id = -1;
  string Registration = "";
  string company = "";
  string name = "";
  int model = -1;
  string colour = "";
};

struct Sale_Record
{
  int sale_id;
  int car_id;
  double purchaseCost;
  double sellingPrice;
  double profit;
  string dateSold;
  string customer_name;
  string phone_no;
};

Car cars[MAX_CARS];
int carCount = 0;
int nextCarId = 1; // only ever goes up, so an ID is never reused

double TotalProfit = 0.0;
int Sales_Count = 0;
int nextSaleID = 1;
Sale_Record sale_record[MAX_SALES_RECORDS];

string loginUser();
void mainMenu(const string &role);
void addCar();
void displayStock();
void Filter();
void updateCar();
void sellCar();
void showTotalProfit();
void generateReport(const Sale_Record sales[], int salesCount);

void clearScreen()
{
#ifdef _WIN32
  std::system("cls");
#else
  std::system("clear");
#endif
}

// Sold validator
bool isSold(const Car &car);

// Database functions
bool openDatabase();
void closeDatabase();
bool authenticateUser(const string &username, const string &password, string &roleOut);
bool saveCar(const Car &car);
bool updateCarInDB(const Car &car);
bool saveSale(const Sale_Record &sale);
bool loadCar();
bool loadSale();
string readText(sqlite3_stmt *stmt, int index);

// Search helpers
bool matchCarSingle(const Car &car,
                    int id,
                    const string &Registration,
                    const string &company,
                    const string &name,
                    int model,
                    const string &colour);
bool matchCar(int id,
              const string &Registration,
              const string &company,
              const string &name,
              int model,
              const string &colour);
void displaySingleCar(const Car &car);

// Cleaning helpers
string trimText(string text);
string removeSpaces(string text);
string toUpperText(string text);

// Validators
bool isNotEmpty(const string &text);
bool isWholeNumberInRange(const string &text, int minValue, int maxValue);
bool isPositiveNumber(const string &text, double maxValue);
bool isLeapYear(int year);
int daysInMonth(int year, int month);
bool isValidDate(const string &text);
bool isRegistrationUnique(const string &registration, const Car list[], int total, int ignoreCarId);

// Read functions
string readRequiredText(const string &prompt, const string &errorMessage);
string readRegistration(int ignoreCarId);
int readWholeNumber(const string &prompt, const string &errorMessage, int minValue, int maxValue);
double readPrice(const string &prompt, const string &errorMessage);
string readDate(const string &prompt);
string readCondition();

int main()
{
  clearScreen();
  if (!openDatabase())
  {
    return 1;
  }
  if (!loadCar())
  {
    closeDatabase();
    return 1;
  }
  if (!loadSale())
  {
    closeDatabase();
    return 1;
  }

  while (true)
  {
    string role = loginUser();
    if (role.empty())
    {
      cout << "Exiting system...\n";
      break;
    }
    mainMenu(role);
  }

  closeDatabase();
  return 0;
}

// ===================== Login Module =====================

bool authenticateUser(const string &username, const string &password, string &roleOut)
{
  sqlite3_stmt *stmt = nullptr;
  const char *sql = "SELECT role FROM Users WHERE username = ? AND password = ?;";

  if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK)
  {
    cout << sqlite3_errmsg(db) << endl;
    return false;
  }

  sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_bind_text(stmt, 2, password.c_str(), -1, SQLITE_TRANSIENT);

  bool found = false;
  if (sqlite3_step(stmt) == SQLITE_ROW)
  {
    roleOut = readText(stmt, 0);
    found = true;
  }

  sqlite3_finalize(stmt);
  return found;
}

string loginUser()
{
  const int MAX_ATTEMPTS = 3;
  string username, password, role;

  for (int attempt = 1; attempt <= MAX_ATTEMPTS; attempt++)
  {
    clearScreen();
    cout << "\n============= LOGIN =============\n";
    cout << "Default Admin \n";
    cout << "Default User \n";
    cout << "=================================\n";
    cout << "Attempt " << attempt << " of " << MAX_ATTEMPTS << "\n";

    cout << "Enter Username (or type EXIT to quit): ";
    getline(cin, username);
    username = trimText(username);

    if (toUpperText(username) == "EXIT")
    {
      return "";
    }

    cout << "Enter Password: ";
    getline(cin, password);
    password = trimText(password);

    if (authenticateUser(username, password, role))
    {
      cout << "\nLogin successful! Welcome, " << username << " (" << role << ").\n";
      Sleep(1500);
      clearScreen();
      return role;
    }

    cout << "\nInvalid username or password!\n";
    Sleep(1500);
  }

  cout << "\nToo many failed login attempts.\n";
  Sleep(2000);
  return "";
}

// ===================== Main Menu (Role-Based) =====================

void mainMenu(const string &role)
{
  bool isAdmin = (role == "Admin");
  string choice;

  do
  {
    cout << "\n============= MAIN MENU (" << toUpperText(role) << ") =============\n";
    if (isAdmin)
    {
      cout << "1) Add Car\n"
           << "2) View Stock\n"
           << "3) Filter and Search\n"
           << "4) Update Car details\n"
           << "5) Sell Car\n"
           << "6) Total Profit\n"
           << "7) Generate Report\n"
           << "8) Logout\n";
      cout << "===============================================\n";
      cout << "Enter your Choice (1-8): ";
    }
    else
    {
      cout << "1) View Stock\n"
           << "2) Filter and Search\n"
           << "3) Logout\n";
      cout << "==============================================\n";
      cout << "Enter your Choice (1-3): ";
    }

    getline(cin, choice);
    choice = removeSpaces(choice);

    if (isAdmin)
    {
      if (choice == "1")
      {
        addCar();
        if (carCount > 0 && !saveCar(cars[carCount - 1]))
        {
          cout << "Could not save the car.\n";
          carCount--;
        }
      }
      else if (choice == "2")
      {
        displayStock();
      }
      else if (choice == "3")
      {
        Filter();
      }
      else if (choice == "4")
      {
        updateCar();
      }
      else if (choice == "5")
      {
        sellCar();
      }
      else if (choice == "6")
      {
        showTotalProfit();
      }
      else if (choice == "7")
      {
        generateReport(sale_record, Sales_Count);
      }
      else if (choice == "8")
      {
        cout << "Logging out...\n";
        Sleep(1000);
        break;
      }
      else
      {
        cout << "Wrong Choice! Try Again...\n";
      }
    }
    else
    {
      if (choice == "1")
      {
        displayStock();
      }
      else if (choice == "2")
      {
        Filter();
      }
      else if (choice == "3")
      {
        cout << "Logging out...\n";
        Sleep(1000);
        break;
      }
      else
      {
        cout << "Wrong Choice! Try Again...\n";
      }
    }
  } while (true);
}

void addCar()
{
  if (carCount >= MAX_CARS)
  {
    cout << "Stock is full (" << MAX_CARS << " cars). Delete a car first.\n";
    return;
  }

  Car newCar;

  newCar.registration_no = readRegistration(-1);
  newCar.company = readRequiredText("Enter the company name:\n", "Company name cannot be empty.\n");
  newCar.name = readRequiredText("Enter the name of the car:\n", "Car name cannot be empty.\n");
  newCar.model = readWholeNumber("Enter the model (year) of the car:\n",
                                 "Model year must be a whole number from 1990 to 2027.\n", 1990, 2027);
  newCar.colour = readRequiredText("Enter the colour of the car:\n", "Colour cannot be empty.\n");
  newCar.condition = readCondition();

  if (newCar.condition == "Used")
  {
    newCar.mileage = readWholeNumber("Enter the mileage in km:\n",
                                     "Mileage must be a whole number from 0 to 999999.\n", 0, 999999);
  }
  else
  {
    newCar.mileage = 0;
  }

  newCar.dateAdded = readDate("Enter today's date (Format: YYYY-MM-DD):\n");
  newCar.purchaseCost = readPrice("Enter the purchasing cost:\n",
                                  "Cost must be a number above 0 and up to 100000000 (for example 3200000 or 3200000.50).\n");

  while (true)
  {
    newCar.sellingPrice = readPrice("Enter the selling price:\n",
                                    "Price must be a number above 0 and up to 1000000000 (for example 3600000 or 3600000.50).\n");
    if (newCar.sellingPrice >= newCar.purchaseCost)
    {
      break;
    }
    cout << "Selling price cannot be lower than purchase cost (" << newCar.purchaseCost << ").\n";
  }

  newCar.car_id = nextCarId;
  nextCarId++;
  newCar.dateSold = "";

  cars[carCount] = newCar;
  carCount++;

  cout << "Car added successfully! Car ID: " << newCar.car_id << "\n";
  Sleep(3000);
  clearScreen();
}

bool isSold(const Car &car)
{
  return !car.dateSold.empty();
}

void displayStock()
{
  int inStock = 0;
  for (int i = 0; i < carCount; i++)
  {
    if (!isSold(cars[i]))
    {
      inStock++;
    }
  }
  cout << "Total cars recorded: " << carCount << endl;
  cout << "Cars in stock: " << inStock << endl;
  cout << "Cars sold: " << carCount - inStock << endl;
  Sleep(4000);
  clearScreen();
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

// ======================= Read functions =======================

string readRequiredText(const string &prompt, const string &errorMessage)
{
  string input;
  while (true)
  {
    cout << prompt;
    getline(cin, input);
    input = trimText(input);
    input = toUpperText(input);
    if (isNotEmpty(input))
    {
      return input;
    }
    cout << errorMessage;
  }
}

string readRegistration(int ignoreCarId)
{
  string input;
  while (true)
  {
    cout << "Enter the registration number:\n";
    getline(cin, input);
    input = trimText(input);
    input = toUpperText(input);
    if (!isNotEmpty(input))
    {
      cout << "Registration number cannot be empty.\n";
    }
    else if (!isRegistrationUnique(input, cars, carCount, ignoreCarId))
    {
      cout << "This registration number already exists.\n";
    }
    else
    {
      return input;
    }
  }
}

int readWholeNumber(const string &prompt, const string &errorMessage, int minValue, int maxValue)
{
  string input;
  while (true)
  {
    cout << prompt;
    getline(cin, input);
    input = removeSpaces(input);
    if (isWholeNumberInRange(input, minValue, maxValue))
    {
      return stoi(input);
    }
    cout << errorMessage;
  }
}

double readPrice(const string &prompt, const string &errorMessage)
{
  string input;
  while (true)
  {
    cout << prompt;
    getline(cin, input);
    input = removeSpaces(input);
    if (isPositiveNumber(input, 1000000000))
    {
      return stod(input);
    }
    cout << errorMessage;
  }
}

string readDate(const string &prompt)
{
  string input;
  while (true)
  {
    cout << prompt;
    getline(cin, input);
    input = removeSpaces(input);
    if (isValidDate(input))
    {
      return input;
    }
    cout << "Date must be a real date in the form YYYY-MM-DD, year 2000 to 2100 (for example 2026-11-21).\n";
  }
}

string readCondition()
{
  string input;
  while (true)
  {
    cout << "Enter the condition of the car (New/Used):\n";
    getline(cin, input);
    input = toUpperText(removeSpaces(input));
    if (input == "NEW")
    {
      return "New";
    }
    if (input == "USED")
    {
      return "Used";
    }
    cout << "Condition must be New or Used.\n";
  }
}

// ============= Database functions =============

bool openDatabase()
{
  int returnValue = sqlite3_open("data/showroom.db", &db);
  if (returnValue != SQLITE_OK)
  {
    cout << "Unable to open the database: " << sqlite3_errmsg(db) << endl;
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
  const char *setupQueries[] = {
      sqlQuery1.c_str(),
      sqlQuery2.c_str(),
      sqlQuery3.c_str(),
      seedUsers.c_str()};

  for (const char *q : setupQueries)
  {
    returnValue = sqlite3_exec(db, q, 0, 0, &errMsg);
    if (returnValue != SQLITE_OK)
    {
      cout << "Database setup error: " << errMsg << endl;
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

bool saveCar(const Car &car)
{
  sqlite3_stmt *stmt = nullptr;
  const char *sql =
      "INSERT INTO Cars (car_id, registration_no, company, name, model, colour, condition, "
      "mileage, purchaseCost, sellingPrice, dateAdded, dateSold) "
      "VALUES (?,?,?,?,?,?,?,?,?,?,?,?);";
  if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK)
  {
    cout << sqlite3_errmsg(db) << endl;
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
  if (!ok)
  {
    cout << sqlite3_errmsg(db) << endl;
  }
  sqlite3_finalize(stmt);
  return ok;
}

bool updateCarInDB(const Car &car)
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
    cout << sqlite3_errmsg(db) << endl;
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
  if (!ok)
  {
    cout << sqlite3_errmsg(db) << endl;
  }
  sqlite3_finalize(stmt);
  return ok;
}

bool loadCar()
{
  carCount = 0;
  nextCarId = 1;
  sqlite3_stmt *stmt = nullptr;
  const char *sql = "SELECT car_id, registration_no, company, name, model, colour, condition,"
                    "mileage, purchaseCost, sellingPrice, dateAdded, dateSold FROM Cars ORDER BY car_id";
  if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK)
  {
    cout << sqlite3_errmsg(db) << endl;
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

bool loadSale()
{
  TotalProfit = 0.0;
  Sales_Count = 0;
  nextSaleID = 1;
  sqlite3_stmt *stmt = nullptr;
  const char *sql = "SELECT sale_id, car_id, purchaseCost, sellingPrice, profit,"
                    "dateSold, customer_name, phone_no FROM Sales ORDER BY sale_id";
  if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK)
  {
    cout << sqlite3_errmsg(db) << endl;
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

string readText(sqlite3_stmt *stmt, int index)
{
  const unsigned char *text = sqlite3_column_text(stmt, index);
  return text ? reinterpret_cast<const char *>(text) : "";
}

// ===================== Search & Update & Sales =====================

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

bool matchCar(int id,
              const string &Registration,
              const string &company,
              const string &name,
              int model,
              const string &colour)
{
  for (int i = 0; i < carCount; i++)
  {
    if (matchCarSingle(cars[i], id, Registration, company, name, model, colour))
    {
      return true;
    }
  }
  return false;
}

void displaySingleCar(const Car &car)
{
  cout << fixed << setprecision(2);
  cout << "\nCar ID: " << car.car_id << endl;
  cout << "Registration Number: " << car.registration_no << endl;
  cout << "Company: " << car.company << endl;
  cout << "Car Name: " << car.name << endl;
  cout << "Model: " << car.model << endl;
  cout << "Colour: " << car.colour << endl;
  cout << "Condition: " << car.condition << endl;
  cout << "Mileage: " << car.mileage << " km" << endl;
  cout << "Purchase Cost: " << car.purchaseCost << endl;
  cout << "Selling Price: " << car.sellingPrice << endl;
  cout << "Date Added: " << car.dateAdded << endl;
  cout << "Status: " << (isSold(car) ? "Sold on " + car.dateSold : "In stock") << endl;
}

void Filter()
{
  searchCar target;
  string line;

  cout << "\nLeave any field blank and press Enter to skip it.\n";

  cout << "Enter the car ID: ";
  getline(cin, line);
  line = removeSpaces(line);
  if (isWholeNumberInRange(line, 1, 1000000000))
  {
    target.id = stoi(line);
  }

  cout << "Enter the registration number: ";
  getline(cin, line);
  target.Registration = toUpperText(trimText(line));

  cout << "Enter the company of the car: ";
  getline(cin, line);
  target.company = toUpperText(trimText(line));

  cout << "Enter the name of car: ";
  getline(cin, line);
  target.name = toUpperText(trimText(line));

  cout << "Enter the model of the car: ";
  getline(cin, line);
  line = removeSpaces(line);
  if (isWholeNumberInRange(line, 1990, 2027))
  {
    target.model = stoi(line);
  }

  cout << "Enter the colour of the car: ";
  getline(cin, line);
  target.colour = toUpperText(trimText(line));

  if (matchCar(target.id, target.Registration, target.company, target.name, target.model, target.colour))
  {
    int matches = 0;
    for (int i = 0; i < carCount; i++)
    {
      if (matchCarSingle(cars[i], target.id, target.Registration, target.company, target.name, target.model, target.colour))
      {
        matches++;
        cout << "Car found -> Car ID: " << cars[i].car_id << endl;
        cout << "Do you want to see details of a found car? (y/n): ";
        getline(cin, line);
        line = toUpperText(trimText(line));
        if (line == "Y" || line == "YES")
          displaySingleCar(cars[i]);
        cout << endl;
      }
    }
  }
  else
  {
    cout << "No matching car found.\n";
  }
}

void updateCar()
{
  if (carCount == 0)
  {
    cout << "No cars in inventory to update.\n";
    return;
  }

  int id = readWholeNumber("Enter the car ID:\n",
                           "Car ID must be a valid positive number.\n", 1, 1000000000);

  for (int i = 0; i < carCount; i++)
  {
    if (id == cars[i].car_id)
    {
      Car updated = cars[i];
      cout << fixed << setprecision(2);

      cout << "Old Registration Number: " << updated.registration_no << endl;
      updated.registration_no = readRegistration(updated.car_id);

      cout << "Old Company name: " << updated.company << endl;
      updated.company = readRequiredText("Enter the updated company name:\n", "Company name cannot be empty.\n");

      cout << "Old Car Name: " << updated.name << endl;
      updated.name = readRequiredText("Enter the updated name of the car:\n", "Car name cannot be empty.\n");

      cout << "Old Model of the car: " << updated.model << endl;
      updated.model = readWholeNumber("Enter the updated model (year) of the car:\n",
                                      "Model year must be a whole number from 1990 to 2027.\n", 1990, 2027);

      cout << "Old Colour of the car: " << updated.colour << endl;
      updated.colour = readRequiredText("Enter the updated colour of the car:\n", "Colour cannot be empty.\n");

      cout << "Condition (Old one): " << updated.condition << endl;
      updated.condition = readCondition();

      if (updated.condition == "Used")
      {
        updated.mileage = readWholeNumber("Enter the mileage in km:\n",
                                          "Mileage must be a whole number from 0 to 999999.\n", 0, 999999);
      }
      else
      {
        updated.mileage = 0;
      }

      cout << "Date Added (Old one): " << updated.dateAdded << endl;
      updated.dateAdded = readDate("Enter today's date (Format: YYYY-MM-DD):\n(Updated one)\n");

      cout << "Purchase Cost (Old one): " << updated.purchaseCost << endl;
      updated.purchaseCost = readPrice("Enter the updated purchasing cost:\n",
                                       "Cost must be a number above 0 and up to 100000000 (for example 3200000 or 3200000.50).\n");

      cout << "Selling Price (Old one): " << updated.sellingPrice << endl;
      while (true)
      {
        updated.sellingPrice = readPrice("Enter the updated selling price:\n",
                                         "Price must be a number above 0 and up to 1000000000 (for example 3600000 or 3600000.50).\n");
        if (updated.sellingPrice >= updated.purchaseCost)
        {
          break;
        }
        cout << "Selling price cannot be lower than purchase cost (" << updated.purchaseCost << ").\n";
      }

      if (updateCarInDB(updated))
      {
        cars[i] = updated;
        cout << "\nCar details updated successfully.\n";
      }
      else
      {
        cout << "\nFailed to update car details in the database.\n";
      }
      return;
    }
  }

  cout << "No such car ID in database.\n";
}

void sellCar()
{
  if (Sales_Count >= MAX_SALES_RECORDS)
  {
    cout << "Sales records are full!\n";
    return;
  }

  searchCar target;
  string line;
  cout << "Which car you want to sell? Please Enter details.";
  cout << "\nLeave any field blank and press Enter to skip it.\n";

  cout << "Enter the car ID: ";
  getline(cin, line);
  line = removeSpaces(line);
  if (isWholeNumberInRange(line, 1, 1000000000))
  {
    target.id = stoi(line);
  }

  cout << "Enter the registration number: ";
  getline(cin, line);
  target.Registration = toUpperText(trimText(line));

  cout << "Enter the company of the car: ";
  getline(cin, line);
  target.company = toUpperText(trimText(line));

  cout << "Enter the name of car: ";
  getline(cin, line);
  target.name = toUpperText(trimText(line));

  cout << "Enter the model of the car: ";
  getline(cin, line);
  line = removeSpaces(line);
  if (isWholeNumberInRange(line, 1990, 2027))
  {
    target.model = stoi(line);
  }

  cout << "Enter the colour of the car: ";
  getline(cin, line);
  target.colour = toUpperText(trimText(line));

  if (target.id == -1 && target.Registration.empty() && target.company.empty() &&
      target.name.empty() && target.model == -1 && target.colour.empty())
  {
    cout << "Please enter at least one detail to find the car.\n";
    Sleep(3000);
    clearScreen();
    return;
  }

  int matches = 0;
  for (int i = 0; i < carCount; i++)
  {
    if (!isSold(cars[i]))
    {
      if (matchCarSingle(cars[i], target.id, target.Registration, target.company, target.name, target.model, target.colour))
      {
        matches++;
        cout << "Car found -> Car ID: " << cars[i].car_id << endl;
        cout << "Do you want to sell this car? (y/n): ";
        getline(cin, line);
        line = toUpperText(trimText(line));
        if (line == "Y" || line == "YES")
        {
          Sale_Record newSaleRecord;
          newSaleRecord.sale_id = nextSaleID;
          newSaleRecord.car_id = cars[i].car_id;
          newSaleRecord.purchaseCost = cars[i].purchaseCost;
          newSaleRecord.sellingPrice = cars[i].sellingPrice;
          newSaleRecord.profit = (cars[i].sellingPrice - cars[i].purchaseCost);
          newSaleRecord.dateSold = readDate("Enter Sold Date (Format: YYYY-MM-DD):\n");
          newSaleRecord.customer_name = readRequiredText("Enter the name of the Customer:\n", "Customer name cannot be empty.\n");
          cout << "Enter Customer's Phone no: ";
          getline(cin, newSaleRecord.phone_no);

          if (saveSale(newSaleRecord))
          {
            cars[i].dateSold = newSaleRecord.dateSold;
            sale_record[Sales_Count] = newSaleRecord;
            Sales_Count++;
            nextSaleID++;
            TotalProfit += newSaleRecord.profit;
            cout << "Car sold Successfully!" << endl;
          }
          else
          {
            cout << "Couldn't save the Sale!\n";
          }
          break;
        }
        cout << endl;
      }
    }
  }

  if (matches == 0)
  {
    cout << "No matching car found.\n";
  }
  Sleep(3000);
  clearScreen();
}

void showTotalProfit()
{
  cout << fixed << setprecision(2);
  cout << "Total Profit: Rs. " << TotalProfit << endl;
}

bool saveSale(const Sale_Record &sale)
{
  sqlite3_stmt *stmt = nullptr;
  if (sqlite3_exec(db, "BEGIN;", 0, 0, nullptr) != SQLITE_OK)
  {
    cout << sqlite3_errmsg(db) << endl;
    return false;
  }

  const char *sql =
      "INSERT INTO Sales (sale_id, car_id, "
      "purchaseCost, sellingPrice, profit, dateSold, customer_name, phone_no) "
      "VALUES (?,?,?,?,?,?,?,?);";

  if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK)
  {
    cout << sqlite3_errmsg(db) << endl;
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
    cout << sqlite3_errmsg(db) << endl;
    sqlite3_exec(db, "ROLLBACK;", 0, 0, nullptr);
    return false;
  }

  stmt = nullptr;
  const char *sql2 = "UPDATE Cars SET dateSold = ? WHERE car_id = ?;";
  if (sqlite3_prepare_v2(db, sql2, -1, &stmt, nullptr) != SQLITE_OK)
  {
    cout << sqlite3_errmsg(db) << endl;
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
    cout << sqlite3_errmsg(db) << endl;
    sqlite3_exec(db, "ROLLBACK;", 0, 0, nullptr);
  }
  return ok;
}

void generateReport(const Sale_Record sales[], int salesCount)
{
  if (salesCount == 0)
  {
    cout << "No Sales recorded! Please sell cars to generate report!\n";
    return;
  }

  ofstream out("report.csv", ios::out);
  if (!out.is_open())
  {
    cerr << "Could not Open the file!\n";
    return;
  }

  out << fixed << setprecision(2);
  out << "sale_id,car_id,purchaseCost,sellingPrice,profit,dateSold,customer_name,phone_no\n";
  for (int i = 0; i < salesCount; i++)
  {
    out << sales[i].sale_id << ","
        << sales[i].car_id << ","
        << sales[i].purchaseCost << ","
        << sales[i].sellingPrice << ","
        << sales[i].profit << ","
        << sales[i].dateSold << ","
        << "\"" << sales[i].customer_name << "\","
        << "\"" << sales[i].phone_no << "\"\n";
  }

  cout << "Report Generated Successfully!\n";
  out.close();
}