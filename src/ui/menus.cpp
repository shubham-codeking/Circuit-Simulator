#include "ui/menus.h"
#include <iostream>
#include <limits>
#include <string>
using namespace std;

static int readMenuChoice(int eofValue){
    int choice;
    cout<<"\nEnter your choice: ";
    if(!(cin>>choice)){
        if(cin.eof()){
            cout<<endl;
            return eofValue;
        }
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout<<endl;
        return -1;
    }
    cout<<endl;
    return choice;
}

int mainMenu(){
    cout<<"======= Circuit Simulator ======="<<endl<<endl;
    cout<<"1. Electrical Calculation\n";
    cout<<"2. Combination Of Resistance\n";
    cout<<"3. Circuit Solver\n";
    cout<<"4. Exit\n";
    return readMenuChoice(4);
}

int resistanceMenu(){
    cout<<"======= Circuit Simulator ======="<<endl<<endl;
    cout<<"1. Calculate series resistance"<<endl;
    cout<<"2. Calculate parallel resistance"<<endl;
    cout<<"3. Calculate resistance of a circuit expression"<<endl;
    cout<<"4. Return to main menu"<<endl;
    return readMenuChoice(4);
}

int saveMenu(){
    cout<<"You have a circuit save with the same name\n";
    cout<<"1. Overwrite the file.\n";
    cout<<"2. Rename this circuit.\n";
    cout<<"3. Return to previous menu.\n";
    return readMenuChoice(3);
}

int circuitSolverMenu(const string& circuitName, bool isSolved){
    cout<<"======= Circuit Solver ======="<<endl<<endl;
    if(circuitName.empty()){
        cout<<"Active Circuit: None\n\n";
    }
    else{
        cout<<"Active Circuit: "<<circuitName<<(isSolved ? " [Solved]" : " [Not Solved]")<<"\n\n";
    }
    cout<<"1. Create New Circuit\n";
    cout<<"2. Load Circuit\n";
    cout<<"3. Modify Current Circuit\n";
    cout<<"4. Save Current Circuit\n";
    cout<<"5. Query Solved Data\n";
    cout<<"6. Return to Main Menu\n";
    return readMenuChoice(6);
}

int queryMenu(){
    cout<<"======= Query Solved Circuit ======="<<endl<<endl;
    cout<<"1. Full Circuit Summary\n";
    cout<<"2. Node Potential\n";
    cout<<"3. Potential Difference Between Two Nodes\n";
    cout<<"4. Component Info (Current, Voltage Drop, Power)\n";
    cout<<"5. Path Query (Potential Difference & Current)\n";
    cout<<"6. Return to Circuit Solver\n";
    return readMenuChoice(6);
}