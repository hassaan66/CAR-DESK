#include <iostream>
#include <string>
#include <sstream>
#include <iomanip>
#include <fstream>

using namespace std;

int carCount = 0;
struct Car
{
  int car_id;
  int model;
  string registration_no;
  string company;
  string name;
  string colour;
  string status;
  double mileage;
  double purchaseCost;
  double sellingPrice;
  string dateAdded;
  string dateSold;
};
Car cars[100];
// Function for adding a car.
void addCar()
{
  bool reg;
  cin.ignore();

  do
  {
    reg = true;
    cout << "Enter the registration number.\n";
    getline(cin, cars[carCount].registration_no);

    for (int i = 0; i < carCount; i++)
    {
      if (cars[carCount].registration_no == cars[i].registration_no)
      {
        cout << "Invalid Registration Number!!!\n";
        reg = false;
        break;
      }
    }
  } while (reg == false);

  cout << "Enter the company name:\n";
  getline(cin, cars[carCount].company);
  cout << "Enter the name of car:\n";
  getline(cin, cars[carCount].name);
  cout << "Enter the model(Year) of the car:\n";
  cin >> cars[carCount].model;
  cin.ignore();
  cout << "Enter the colour of the car:\n";
  getline(cin, cars[carCount].colour);
  cout << "Enter today's date.(Format: DD-MM-YYYY)\n";
  getline(cin, cars[carCount].dateAdded);
  cout << "Enter the mileage in km(Enter 0 if new car is added):\n";
  cin >> cars[carCount].mileage;
  cout << "Enter the purchasing cost:\n";
  cin >> cars[carCount].purchaseCost;
  cout << "Purchase cost is: " << fixed << setprecision(0);
  cout << cars[carCount].purchaseCost << " Rupees\n";

  carCount++;
}

void saveCar()
{ 
  ofstream out("cars.csv"); // keeps old data, adds at the end
   for (int i = 0; i < carCount; i++)
  {
    out << cars[i].registration_no << "," << cars[i].company << ","
        << cars[i].name << "," << cars[i].model << ","
        << cars[i].colour << "," << cars[i].mileage << ","
        << cars[i].dateAdded << "," << cars[i].purchaseCost << "\n";
  }
}
void loadCars()
{
  ifstream in("cars.csv");
  string line, temp;
  carCount = 0;
  while (carCount < 100 && getline(in, line))
  {
    stringstream ss(line);
    getline(ss, cars[carCount].registration_no, ',');
    getline(ss, cars[carCount].company, ',');
    getline(ss, cars[carCount].name, ',');
    getline(ss, temp, ',');   cars[carCount].model = stoi(temp);
    getline(ss, cars[carCount].colour, ',');
    getline(ss, temp, ',');   cars[carCount].mileage = stod(temp);
    getline(ss, cars[carCount].dateAdded, ',');
    getline(ss, temp, ',');   cars[carCount].purchaseCost = stod(temp);
    carCount++;
  }
}
int main()
{
  loadCars();
  int x;
  cout << "\nWrite 1 to add a car\n";
  cin >> x;
  do
  {
    if (x == 1)
    {
      addCar();
      saveCar();
    }
    cout << "Enter 1 to again add or enter 2 to exit addCar function.\n";
    cin >> x;
    if (x == 2)
      break;
  } while (x == 1);
}
