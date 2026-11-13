#include <iostream>
#include <string>
#include <array>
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
void addCar()
{   bool reg;
    do{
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
           else{
            carCount=+1;
           }
        }
      } while(reg==false);

      cout<<"Enter the company name.\n";
      getline(cin,cars[carCount].company);
      cout<<"Enter the name of car.\n";
      getline(cin,cars[carCount].name);
    
} 
int main()
{   int x;
    cout<<"Write 1 to add a car\n";
    cin>>x;
    if(x==1)
    addCar();
}


