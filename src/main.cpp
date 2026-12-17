#include <iostream>
#include "calculations/resistanceCalc.h"
#include "calculations/circuitCalc.h"
#include "ui/menus.h"
#include "calculations/elec_calculation.h"
using namespace std;

void run(){
    int choice;
    while (true){
        choice = mainMenu();
        switch (choice){
        case 1:
            elecCalculation();
            break;
        case 2:
            choice = resistanceMenu();
            resistanceCalculation(choice);
            break;
        case 3:
            runCircuitSolver();
            break;
        case 4:
            return;
        default:
            cout<<"Enter valid option!!"<<endl<<endl;
            break;
        }
    }
}

int main(){
    run();
    return 0;
}