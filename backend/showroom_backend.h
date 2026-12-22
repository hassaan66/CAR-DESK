#ifndef SHOWROOM_BACKEND_H
#define SHOWROOM_BACKEND_H

#include <string>

const int MAX_CARS = 5000;
const int MAX_SALES_RECORDS = MAX_CARS;

struct Car
{
    int car_id;
    std::string registration_no;
    std::string company;
    std::string name;
    int model; // model year, e.g. 2021
    std::string colour;
    std::string condition; // New or Used
    int mileage;      // in km
    double purchaseCost;
    double sellingPrice;
    std::string dateAdded; // YYYY-MM-DD
    std::string dateSold;  // empty while the car is unsold
};

struct searchCar
{
    int id = -1;
    std::string Registration = "";
    std::string company = "";
    std::string name = "";
    int model = -1;
    std::string colour = "";
};

struct Sale_Record
{
    int sale_id;
    int car_id;
    double purchaseCost;
    double sellingPrice;
    double profit;
    std::string dateSold;
    std::string customer_name;
    std::string phone_no;
};

extern Car cars[MAX_CARS];
extern int carCount;
extern int nextCarId; // only ever goes up, so an ID is never reused

extern Sale_Record sale_record[MAX_SALES_RECORDS];
extern int Sales_Count;
extern int nextSaleID;
extern double TotalProfit;

// Sold validator
bool isSold(const Car &car);

// Database & auth functions
bool openDatabase(const std::string &dbPath = "data/showroom.db", std::string *errOut = nullptr);
void closeDatabase();
bool authenticateUser(const std::string &username,
                      const std::string &password,
                      std::string &roleOut,
                      std::string *errOut = nullptr);
bool saveCar(const Car &car, std::string *errOut = nullptr);
bool loadCar(std::string *errOut = nullptr);
bool updateCarInDB(const Car &car, std::string *errOut = nullptr);
bool saveSale(const Sale_Record &sale, std::string *errOut = nullptr);
bool loadSale(std::string *errOut = nullptr);

// Cleaning helpers
std::string trimText(std::string text);
std::string removeSpaces(std::string text);
std::string toUpperText(std::string text);

// Validators
bool isNotEmpty(const std::string &text);
bool isWholeNumberInRange(const std::string &text, int minValue, int maxValue);
bool isPositiveNumber(const std::string &text, double maxValue);
bool isLeapYear(int year);
int daysInMonth(int year, int month);
bool isValidDate(const std::string &text);
bool isRegistrationUnique(const std::string &registration, const Car list[], int total, int ignoreCarId);

// Searching for cars in memory
bool matchCarSingle(const Car &car,
                    int id,
                    const std::string &Registration,
                    const std::string &company,
                    const std::string &name,
                    int model,
                    const std::string &colour);

#endif // SHOWROOM_BACKEND_H