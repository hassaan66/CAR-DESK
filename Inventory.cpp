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
// Function for adding a car.
void addCar() 
{   bool reg;
    cin.ignore();

    do{
     reg=true;
    cout<<"Enter the registration number.\n";
    getline(cin,cars[carCount].registration_no);
        
      for(int i=0;i<carCount;i++)
        { 
          if (cars[carCount].registration_no==cars[i].registration_no)
           {
             cout<<"Invalid Registration Number!!!\n";
            reg=false;
            break;
           }
    
        }
      } while(reg==false);

      cout<<"Enter the company name:\n";
      getline(cin,cars[carCount].company);
      cout<<"Enter the name of car:\n";
      getline(cin,cars[carCount].name);
      cout<<"Enter the model(Year) of the car:\n";
      cin>>cars[carCount].model;
      cin.ignore();
      cout<<"Enter the colour of the car:\n";
      getline(cin,cars[carCount].colour);
      cout<<"Enter today's date.(Format: DD-MM-YYYY)\n";
      getline(cin,cars[carCount].dateAdded);
      cout<<"Enter the mileage in km(Enter 0 if new car is added):\n";
      cin>>cars[carCount].mileage;
      cout<<"Enter the purchasing cost:\n";
      cin>>cars[carCount].purchaseCost;
      cout<<"Purchase cost is: "<<fixed<<setprecision(0);
      cout<<cars[carCount].purchaseCost<<" Rupees";

      carCount++;
} 
int main()
{   int x;
    cout<<"Write 1 to add a car\n";
    cin>>x;
    if(x==1)
    addCar();
}