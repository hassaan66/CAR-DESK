#include <iostream>
#include <string>
#include <iomanip>
#include <algorithm>
#include <cctype>
#include <sstream>
#include <fstream>
using namespace std;

const int MAX_CARS = 100;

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

Car cars[MAX_CARS];
int carCount = 0;
int nextCarId = 1; // only ever goes up, so an ID is never reused

void mainMenu();
void addCar();
void displayStock();
void displayCarsData();
void saveCar();
void loadCars();
//sold validator... will be used later
bool isSold(const Car &car);

// Cleaning helpers
string trimText(string text);
string removeSpaces(string text);
string toUpperText(string text);

// Validators: they only answer true or false, and print nothing
bool isNotEmpty(const string &text);
bool isWholeNumberInRange(const string &text, int minValue, int maxValue);
bool isPositiveNumber(const string &text, double maxValue);
bool isLeapYear(int year);
int daysInMonth(int year, int month);
bool isValidDate(const string &text);
bool isRegistrationUnique(const string &registration, const Car list[], int total, int ignoreCarId);

// Read functions: ask, check, and ask again until the answer is accepted
string readRequiredText(const string &prompt, const string &errorMessage);
string readRegistration(int ignoreCarId);
int readWholeNumber(const string &prompt, const string &errorMessage, int minValue, int maxValue);
double readPrice(const string &prompt, const string &errorMessage);
string readDate(const string &prompt);
string readCondition();

int main()
{
  loadCars();
  mainMenu();
  return 0;
}

// Shows the menu again and again until the user chooses Exit.
// The actions below just do their job and return here.
void mainMenu()
{
  string choice;
  do
  {
    cout << "\n=============MAIN MENU=============\n";
    cout << "1) Add Car\n2) View Stock\n3) View Cars Info\n4) Exit\n";
    cout << "===================================\n";
    cout << "Enter your Choice(1-4): ";
    getline(cin, choice);
    choice.erase(remove(choice.begin(), choice.end(), ' '), choice.end());

    // cout << choice << endl;  testing if the spaces are removed or not
    if (choice == "1")
    {
      addCar();
      saveCar();
    }
    else if (choice == "2")
    {
      displayStock();
    }
    else if (choice == "3")
    {
      displayCarsData();
    }
    else if (choice == "4")
    {
      cout << "Goodbye!\n";
      break;
    }
    else
    {
      cout << "Wrong Choice! Try Again...\n";
    }
  } while (choice != "4");
}

void addCar()
{
  // Check first, so the user does not type everything and then hear it is full
  if (carCount >= MAX_CARS)
  {
    cout << "Stock is full (" << MAX_CARS << " cars). Delete a car first.\n";
    return;
  }

  // Fill a temporary car, and copy it into the array only when it is complete

  Car newCar;

  newCar.registration_no = readRegistration(-1); // -1 means "no car to ignore"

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

  newCar.sellingPrice = readPrice("Enter the selling price:\n",
                                  "Price must be a number above 0 and up to 1000000000 (for example 3600000 or 3600000.50).\n");

  newCar.car_id = nextCarId; // sets the car Id
  nextCarId++;
  newCar.dateSold = "";

  cars[carCount] = newCar; // adds a new car in the array
  carCount++;

  cout << "Car added successfully! Car ID: " << newCar.car_id << "\n";
}

// A car counts as sold once it has a sold date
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
}

void displayCarsData()
{
  if (carCount == 0)
  {
    cout << "Nothing to show... Please add cars!" << endl;
    return;
  }

  cout << fixed << setprecision(2);
  for (int i = 0; i < carCount; i++)
  {
    cout << "\nCar " << i + 1 << " Info:" << endl;
    cout << "Car ID: " << cars[i].car_id << endl;
    cout << "Registration Number: " << cars[i].registration_no << endl;
    cout << "Company: " << cars[i].company << endl;
    cout << "Car Name: " << cars[i].name << endl;
    cout << "Model: " << cars[i].model << endl;
    cout << "Colour: " << cars[i].colour << endl;
    cout << "Condition: " << cars[i].condition << endl;
    cout << "Mileage: " << cars[i].mileage << " km" << endl;
    cout << "Purchase Cost: " << cars[i].purchaseCost << endl;
    cout << "Selling Price: " << cars[i].sellingPrice << endl;
    cout << "Date Added: " << cars[i].dateAdded << endl;
    cout << "Status: " << (isSold(cars[i]) ? "Sold on " + cars[i].dateSold : "In stock") << endl;
  }
}

void saveCar()
{
  ofstream out("cars.csv"); // rewrites the whole file from the array each time
  out << fixed << setprecision(2); // without this, big prices are saved like 3.6e+06 and lose digits
  for (int i = 0; i < carCount; i++)
  {
    out << cars[i].car_id << "," << cars[i].registration_no << "," << cars[i].company << ","
        << cars[i].name << "," << cars[i].model << ","
        << cars[i].colour << "," << cars[i].mileage << ","
        << cars[i].dateAdded << "," << cars[i].purchaseCost << "," << cars[i].sellingPrice << ","
        << cars[i].condition << "," << cars[i].dateSold << "\n";
  }
}
void loadCars()
{
  ifstream in("cars.csv");
  string line, temp;
  carCount = 0;
  while (carCount < MAX_CARS && getline(in, line))
  {
    if (!line.empty() && line.back() == '\r')
    {
      line.pop_back(); // removes the extra character if the file came from another system
    }
    if (line.empty())
    {
      continue; // skips blank lines
    }
    stringstream ss(line);
    getline(ss, temp, ',');
    cars[carCount].car_id = stoi(temp);
    getline(ss, cars[carCount].registration_no, ',');
    getline(ss, cars[carCount].company, ',');
    getline(ss, cars[carCount].name, ',');
    getline(ss, temp, ',');
    cars[carCount].model = stoi(temp);
    getline(ss, cars[carCount].colour, ',');
    getline(ss, temp, ',');
    cars[carCount].mileage = stoi(temp);
    getline(ss, cars[carCount].dateAdded, ',');
    getline(ss, temp, ',');
    cars[carCount].purchaseCost = stod(temp);
    getline(ss, temp, ',');
    cars[carCount].sellingPrice = stod(temp);
    getline(ss, cars[carCount].condition, ',');
    getline(ss, cars[carCount].dateSold, ',');
    if (cars[carCount].car_id >= nextCarId)
    {
      nextCarId = cars[carCount].car_id + 1; // so a new car never reuses an old ID
    }
    carCount++;
  }
}

// ===================== Cleaning helpers =====================

// Removes spaces and tabs from the start and the end only
string trimText(string text)
{
  size_t first = text.find_first_not_of(" \t");
  if (first == string::npos)
  {
    return "";
  }
  return text.substr(first, text.find_last_not_of(" \t") - first + 1);
}

// Removes every space (used for numbers, dates and choices)
string removeSpaces(string text)
{
  text.erase(remove(text.begin(), text.end(), ' '), text.end());
  return text;
}

string toUpperText(string text)
{
  transform(text.begin(), text.end(), text.begin(), ::toupper);
  return text;
}

// ========================= Validators =========================

// True if the text has at least one character that is not a space
bool isNotEmpty(const string &text)
{
  return text.find_first_not_of(" \t") != string::npos;
}

// True if the text is digits only and its value is between minValue and maxValue
bool isWholeNumberInRange(const string &text, int minValue, int maxValue)
{
  if (text.empty() || text.find_first_not_of("0123456789") != string::npos)
  {
    return false;
  }
  if (text.length() > 9) // too long to be in range, and keeps stoi safe
  {
    return false;
  }
  int value = stoi(text);
  return value >= minValue && value <= maxValue;
}

// True if the text is a number above 0 (one dot allowed) and not above maxValue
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
  if (text.find_first_of("0123456789") == string::npos) // for example "."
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

// True if the text is a real date in the form YYYY-MM-DD (year 2000 to 2100)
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

// True if no other car has this registration (capital letters do not matter).
// ignoreCarId lets a car keep its own registration when it is edited later.
bool isRegistrationUnique(const string &registration, const Car list[], int total, int ignoreCarId)
{
  string upperRegistration = toUpperText(registration);
  for (int i = 0; i < total; i++)
  {
    if (list[i].car_id != ignoreCarId && toUpperText(list[i].registration_no) == upperRegistration)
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
      return stod(input); // coverts the string into double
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