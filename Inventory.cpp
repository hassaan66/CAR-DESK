#include <iostream>
#include <string>
#include <iomanip>
#include <algorithm>
using namespace std;

const int MAX_CARS = 100;

struct Car {
  int car_id;
  string registration_no;
  string company;
  string name;
  int model;               // model year, e.g. 2021
  string colour;
  string condition;        // New or Used
  int mileage;             // in km
  double purchaseCost;
  double sellingPrice;
  string dateAdded;        // YYYY-MM-DD
  string dateSold;         // empty while the car is unsold
};

Car cars[MAX_CARS];
int carCount = 0;
int nextCarId = 1;         // only ever goes up, so an ID is never reused

void mainMenu();
void addCar();
void displayStock();
void displayCarsData();
bool isSold(const Car& car);

int main()
{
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
    getline(cin,choice);         
    choice.erase(remove(choice.begin(),choice.end(),' '), choice.end());
    
    // cout << choice << endl;  testing if the spaces are removed or not
    if (choice=="1")
    {
      addCar();
    }
    else if (choice=="2")
    {
      displayStock();
    }
    else if (choice=="3")
    {
      displayCarsData();
    }
    else if (choice=="4")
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

  cout << "Enter the registration number:\n";
  getline(cin, newCar.registration_no);  

  cout << "Enter the company name:\n";
  getline(cin, newCar.company);                  

  cout << "Enter the name of the car:\n";
  getline(cin, newCar.name);                     

  cout << "Enter the model (year) of the car:\n";
  cin >> newCar.model;                           
  cin.ignore(1000, '\n');

  cout << "Enter the colour of the car:\n";
  getline(cin, newCar.colour);                   

  cout << "Enter the condition of the car (New/Used):\n";
  getline(cin, newCar.condition);                

  cout << "Enter today's date (Format: YYYY-MM-DD):\n";
  getline(cin, newCar.dateAdded);                

  cout << "Enter the mileage in km (Enter 0 if a new car is added):\n";
  cin >> newCar.mileage;                         
  cin.ignore(1000, '\n');

  cout << "Enter the purchasing cost:\n";
  cin >> newCar.purchaseCost;                    
  cin.ignore(1000, '\n');

  cout << "Enter the selling price:\n";
  cin >> newCar.sellingPrice;                    
  cin.ignore(1000, '\n');


  newCar.car_id = nextCarId; //sets the car Id
  nextCarId++;
  newCar.dateSold = "";

  cars[carCount] = newCar; //adds a new car in the array
  carCount++;

  cout << "Car added successfully! Car ID: " << newCar.car_id << "\n";
}

// A car counts as sold once it has a sold date
bool isSold(const Car& car)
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