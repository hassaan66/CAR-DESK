#include <iostream>
#include <string>
#include <iomanip>
using namespace std;

int carCount=0;
struct Car{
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
void addCar();
void mainMenu();
void displayCarsData();
void displayStock();
int main()
{
  mainMenu();
  return 0;
}
void addCar() 
{
  cout<<"Enter the registration number.\n";
  getline(cin,cars[carCount].registration_no);
  cout<<"Enter the company name:\n";
  getline(cin,cars[carCount].company);
  cout<<"Enter the name of car:\n";
  getline(cin,cars[carCount].name);
  cout<<"Enter the model(Year) of the car:\n";
  cin>>cars[carCount].model;
  cin.ignore(); //to ignore some characters in the memory buffer
  cout<<"Enter the colour of the car:\n";
  getline(cin,cars[carCount].colour);
  cout<<"Enter today's date.(Format: DD-MM-YYYY)\n";
  getline(cin,cars[carCount].dateAdded);
  cout<<"Enter the mileage in km(Enter 0 if new car is added):\n";
  cin>>cars[carCount].mileage;
  cout<<"Enter the Purchasing Cost:\n";
  cin>>cars[carCount].purchaseCost;
  cout << "Enter Selling Cost:\n";
  cin>>cars[carCount].sellingPrice;
  cout << "Car Added Successfully!\n";
  carCount++;
  mainMenu();
}
void mainMenu(){
  int choice;
  bool isValidChoice;
  cout<< "=============MAIN MENU=============\n";
  cout <<"1) Add Car\n2) View Stock\n3) View Cars Info\n4) Exit\n";
  cout<< "===================================\n";
  do
  {
  isValidChoice=true;
  cout<<"Enter your Choice(1-4): ";
  cin>>choice;
  cin.ignore(); //to ignore some characters in the memory buffer
  switch (choice)
  {
  case 1:
    addCar();
    break;
  case 2:
    displayStock();
    break;
  case 3:
    displayCarsData();
    break;
  case 4:
    break;
  default:
    cout<< "Wrong Choice! Try Again...\n";
    isValidChoice=false;
  }
  } while (!(isValidChoice));
}
void displayStock(){
  cout << "Cars In Stock: " << carCount << endl;
  mainMenu();
}
void displayCarsData(){
  if(carCount>=1){
      for(int i=0;i<carCount;i++){
      cout << "Car " << i+1 << " Stats:" << endl; 
      cout << "Regitration Number: " << cars[i].registration_no << endl;
      cout << "Company: " <<cars[i].company << endl;
      cout << "Car Name: " << cars[i].name << endl;
      cout << "Model: " << cars[i].model << endl;
      cout << "Color: " << cars[i].colour << endl;  
      cout << "Mileage: " << cars[i].mileage << endl;
      cout << "Purchase Cost: " << cars[i].purchaseCost << endl;
      cout << "Selling Price: " << cars[i].sellingPrice << endl;
      cout << "Date Added: " << cars[i].dateAdded << endl;
      cout << "\n";
    }
  }
  else{
    cout << "Nothing to Show...Please Add Cars!" << endl;
  }
  mainMenu();
}