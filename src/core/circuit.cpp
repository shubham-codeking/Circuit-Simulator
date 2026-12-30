#include <unordered_map>
#include <string>
#include <vector>
#include <algorithm>
#include <memory>
#include <set>
#include "core/circuit.h"
#include "core/components.h"
#include "components/battery.h"
#include "components/resistors.h"
#include "components/switch.h"
#include "core/node.h"
using namespace std;

static bool isPossibleDFS(Node* current, Node* target, set<Node*> &visited){
    if(current==target){
        return true;
    }
    visited.insert(current);
    for(auto& it: current->getConnections()){
        Component* comp = it.second;
        Node* next = comp->getOtherNode(current);
        if(!visited.contains(next)){
            if(isPossibleDFS(next, target, visited)){
                return true;
            }
        }
    }
    return false;
}

bool Circuit::hasPath(Node* start, Node* end){
    set<Node*> visited;
    return isPossibleDFS(start, end, visited);
}

Circuit::Circuit(const string &name):name(name){}

bool Circuit::hasComponent(const string &name){return components.contains(name);}

bool Circuit::hasNode(const string &name){return nodes.contains(name);}

Node* Circuit::getNode(const string &name) const{
    auto it = nodes.find(name);
    return it != nodes.end() ? it->second.get() : nullptr;
}

Component* Circuit::getComponent(const string &name) const{
    auto it = components.find(name);
    return it != components.end() ? it->second.get() : nullptr;
}

const unordered_map<string, unique_ptr<Node>>& Circuit::getNodes() const{
    return nodes;
}

const unordered_map<string, unique_ptr<Component>>& Circuit::getComponents() const{
    return components;
}

void Circuit::setSolvedData(const SolvedCircuit &data){
    solvedData = data;
}

void Circuit::invalidateSolution(){
    solvedData = SolvedCircuit{};
}

bool Circuit::isSolved() const{
    return solvedData.valid;
}

const SolvedCircuit& Circuit::getSolvedData() const{
    return solvedData;
}

void Circuit::addNode(const string &name){
    if(!hasNode(name)){
        nodes.insert({name, make_unique<Node>(name)});
        invalidateSolution();
    }
}

void Circuit::addComponent(const string &type, const string &name, const string &node1, const string &node2, const string &value){
    addNode(node1);
    addNode(node2);
    if(type=="Resistor"){
        double SIValue = stod(value);
        components.insert({name, make_unique<Resistor>(name, SIValue)});
        components.at(name)->connect(nodes.at(node1).get(), nodes.at(node2).get());
    }
    else if(type=="Battery"){
        double SIValue = stod(value);
        components.insert({name, make_unique<Battery>(name, SIValue)});
        components.at(name)->connect(nodes.at(node1).get(), nodes.at(node2).get());
    }
    else if(type=="Switch"){
        if(value=="ON"){components.insert({name, make_unique<Switch>(name, SwitchState::Closed)});}
        else{components.insert({name, make_unique<Switch>(name, SwitchState::Open)});}
        components.at(name)->connect(nodes.at(node1).get(), nodes.at(node2).get());
    }
    invalidateSolution();
}

bool Circuit::deleteComponent(const string &name){
    auto it = components.find(name);
    if(it == components.end()){
        return false;
    }
    it->second->disconnect();
    components.erase(it);
    invalidateSolution();
    return true;
}

bool Circuit::deleteNode(const string &name){
    auto it = nodes.find(name);
    if(it == nodes.end()){
        return false;
    }
    vector<Component*> toDelete = it->second->disconnectNode();
    for(auto* comp: toDelete){
        deleteComponent(comp->getName());
    }
    nodes.erase(name);
    invalidateSolution();
    return true;
}

string Circuit::getName() const{
    return name;
}

void Circuit::changeName(const string &rename){
    name = rename;
}

bool Circuit::toggle(const string &name){
    auto it = components.find(name);
    if(it == components.end()){
        return false;
    }
    Component* comp = it->second.get();
    if(comp->getType() != "Switch"){
        return false;
    }
    static_cast<Switch*>(comp)->toggleSwitch();
    invalidateSolution();
    return true;
}
