#include "calculations/circuitCalc.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <queue>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "calculations/mnaSolver.h"
#include "components/battery.h"
#include "components/resistors.h"
#include "components/switch.h"
#include "core/circuit.h"
#include "core/components.h"
#include "core/node.h"
#include "ui/menus.h"
#include "utilities/circuitUtilities.h"

using namespace std;

namespace {

void solveAndReport(Circuit& circuit) {
    SolvedCircuit solved = MNASolver::solve(circuit);
    if (solved.valid) {
        cout << "\nCircuit solved successfully! (Reference node: " << solved.referenceNode << " = 0 V)\n\n";
    } else {
        cout << "\nWarning: Could not solve circuit: " << solved.errorMessage << "\n\n";
    }
}

double directedCurrent(const ComponentResult& cr, const string& fromNode) {
    return (cr.node1 == fromNode) ? cr.current : -cr.current;
}

void printComponentDetails(const ComponentResult& cr) {
    cout << "  Component : " << cr.name << " (" << cr.type << ")\n";
    cout << "  Terminals : " << cr.node1 << " -> " << cr.node2 << "\n";
    cout << "  Voltage   : " << cr.voltageDrop << " V  (V(" << cr.node1 << ") - V(" << cr.node2 << "))\n";
    if (cr.current >= 0.0) {
        cout << "  Current   : " << cr.current << " A  (" << cr.node1 << " -> " << cr.node2 << ")\n";
    } else {
        cout << "  Current   : " << -cr.current << " A  (" << cr.node2 << " -> " << cr.node1 << ")\n";
    }
    if (cr.type == "Battery") {
        if (cr.power < 0.0) {
            cout << "  Power     : " << -cr.power << " W (supplied)\n";
        } else {
            cout << "  Power     : " << cr.power << " W (absorbed)\n";
        }
    } else {
        cout << "  Power     : " << cr.power << " W\n";
    }
}

vector<string> findShortestNodePath(const Circuit& circuit, const string& start, const string& end) {
    if (start == end) {
        return {start};
    }

    auto runBFS = [&](bool conductingOnly) -> vector<string> {
        unordered_map<string, string> parent;
        queue<string> q;
        q.push(start);
        parent[start] = "";

        while (!q.empty()) {
            string curr = q.front();
            q.pop();
            if (curr == end) {
                vector<string> path;
                for (string v = end; !v.empty(); v = parent[v]) {
                    path.push_back(v);
                }
                reverse(path.begin(), path.end());
                return path;
            }
            Node* nodePtr = circuit.getNode(curr);
            if (!nodePtr) continue;
            for (const auto& [compName, comp] : nodePtr->getConnections()) {
                if (conductingOnly && comp->getType() == "Switch") {
                    const auto* sw = static_cast<const Switch*>(comp);
                    if (sw->getState() == SwitchState::Open) {
                        continue;
                    }
                }
                Node* other = comp->getOtherNode(nodePtr);
                if (other && !parent.contains(other->getName())) {
                    parent[other->getName()] = curr;
                    q.push(other->getName());
                }
            }
        }
        return {};
    };

    vector<string> path = runBFS(true);
    if (path.empty()) {
        path = runBFS(false);
    }
    return path;
}

vector<Component*> findComponentsBetween(const Circuit& circuit, const string& u, const string& v) {
    vector<Component*> matches;
    Node* nodeU = circuit.getNode(u);
    if (!nodeU) return matches;
    for (const auto& [compName, comp] : nodeU->getConnections()) {
        Node* other = comp->getOtherNode(nodeU);
        if (other && other->getName() == v) {
            matches.push_back(comp);
        }
    }
    return matches;
}

void handleFullSummary(const Circuit& circuit) {
    const SolvedCircuit& solved = circuit.getSolvedData();
    cout << fixed << setprecision(4);
    cout << "--- Circuit Summary: " << circuit.getName() << " ---\n";
    cout << "Reference Node (0 V): " << solved.referenceNode << "\n\n";

    vector<string> nodeNames;
    nodeNames.reserve(solved.nodePotentials.size());
    for (const auto& [name, _] : solved.nodePotentials) {
        nodeNames.push_back(name);
    }
    sort(nodeNames.begin(), nodeNames.end());

    cout << "Node Potentials:\n";
    for (const string& n : nodeNames) {
        cout << "  V(" << n << ") = " << solved.nodePotentials.at(n) << " V\n";
    }

    vector<string> compNames;
    compNames.reserve(solved.componentResults.size());
    for (const auto& [name, _] : solved.componentResults) {
        compNames.push_back(name);
    }
    sort(compNames.begin(), compNames.end());

    cout << "\nComponents:\n";
    for (const string& c : compNames) {
        printComponentDetails(solved.componentResults.at(c));
        cout << "\n";
    }
}

void handleNodePotential(const Circuit& circuit) {
    const SolvedCircuit& solved = circuit.getSolvedData();
    cout << "Enter node name: ";
    string nodeName;
    cin >> nodeName;
    if (!solved.nodePotentials.contains(nodeName)) {
        cout << "\nNode '" << nodeName << "' not found.\n\n";
        return;
    }
    cout << fixed << setprecision(4);
    cout << "\nV(" << nodeName << ") = " << solved.nodePotentials.at(nodeName) << " V\n\n";
}

void handlePotentialDifference(const Circuit& circuit) {
    const SolvedCircuit& solved = circuit.getSolvedData();
    string n1, n2;
    cout << "Enter first node: ";
    cin >> n1;
    cout << "Enter second node: ";
    cin >> n2;
    if (!solved.nodePotentials.contains(n1) || !solved.nodePotentials.contains(n2)) {
        cout << "\nOne or both nodes do not exist.\n\n";
        return;
    }
    double v1 = solved.nodePotentials.at(n1);
    double v2 = solved.nodePotentials.at(n2);
    double diff = v1 - v2;
    cout << fixed << setprecision(4);
    cout << "\nV(" << n1 << ") - V(" << n2 << ") = " << diff << " V\n";
    cout << "|V(" << n1 << ") - V(" << n2 << ")| = " << fabs(diff) << " V\n\n";
}

void handleComponentQuery(const Circuit& circuit) {
    const SolvedCircuit& solved = circuit.getSolvedData();
    cout << "Enter component name: ";
    string compName;
    cin >> compName;
    if (!solved.componentResults.contains(compName)) {
        cout << "\nComponent '" << compName << "' not found.\n\n";
        return;
    }
    cout << fixed << setprecision(4) << "\n";
    printComponentDetails(solved.componentResults.at(compName));
    cout << "\n";
}

void handlePathQuery(const Circuit& circuit) {
    const SolvedCircuit& solved = circuit.getSolvedData();
    cout << "Enter start and end node (or full node sequence separated by spaces): ";
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    string line;
    getline(cin, line);

    istringstream iss(line);
    vector<string> inputNodes;
    string tok;
    while (iss >> tok) {
        inputNodes.push_back(tok);
    }

    if (inputNodes.size() < 2) {
        cout << "\nPlease enter at least 2 node names.\n\n";
        return;
    }

    for (const string& n : inputNodes) {
        if (!solved.nodePotentials.contains(n)) {
            cout << "\nNode '" << n << "' not found.\n\n";
            return;
        }
    }

    vector<string> pathNodes;
    if (inputNodes.size() == 2) {
        pathNodes = findShortestNodePath(circuit, inputNodes[0], inputNodes[1]);
        if (pathNodes.empty()) {
            cout << "\nNo path exists between '" << inputNodes[0] << "' and '" << inputNodes[1] << "'.\n\n";
            return;
        }
    } else {
        pathNodes = inputNodes;
    }

    cout << fixed << setprecision(4);
    cout << "\nPath: ";
    for (size_t i = 0; i < pathNodes.size(); ++i) {
        cout << pathNodes[i] << (i + 1 < pathNodes.size() ? " -> " : "\n");
    }

    bool uniformCurrent = true;
    bool hasFirstCurrent = false;
    double firstCurrent = 0.0;

    for (size_t i = 0; i + 1 < pathNodes.size(); ++i) {
        const string& u = pathNodes[i];
        const string& v = pathNodes[i + 1];
        vector<Component*> comps = findComponentsBetween(circuit, u, v);
        if (comps.empty()) {
            cout << "\nNo direct component connects '" << u << "' and '" << v << "'.\n\n";
            return;
        }

        double stepDV = solved.nodePotentials.at(u) - solved.nodePotentials.at(v);
        double totalBranchCurrent = 0.0;
        for (Component* c : comps) {
            const auto& cr = solved.componentResults.at(c->getName());
            double iuv = directedCurrent(cr, u);
            totalBranchCurrent += iuv;
            cout << "  " << u << " --[" << cr.name << " (" << cr.type << ")]--> " << v
                 << " | dV = " << stepDV << " V, I(" << u << "->" << v << ") = " << iuv << " A\n";
        }

        if (comps.size() > 1) {
            cout << "  (Parallel branch total current " << u << "->" << v << ": " << totalBranchCurrent << " A)\n";
        }

        if (!hasFirstCurrent) {
            firstCurrent = totalBranchCurrent;
            hasFirstCurrent = true;
        } else if (fabs(totalBranchCurrent - firstCurrent) > 1e-6) {
            uniformCurrent = false;
        }
    }

    double totalDV = solved.nodePotentials.at(pathNodes.front()) - solved.nodePotentials.at(pathNodes.back());
    cout << "\nTotal Potential Difference V(" << pathNodes.front() << ") - V(" << pathNodes.back() << ") = " << totalDV << " V\n";
    if (hasFirstCurrent && uniformCurrent) {
        cout << "Uniform Path Current: " << firstCurrent << " A (" << pathNodes.front() << " -> " << pathNodes.back() << ")\n\n";
    } else if (hasFirstCurrent) {
        cout << "Note: Current varies along this path due to parallel branches or junctions.\n\n";
    }
}

}  // namespace

unique_ptr<Circuit> addCircuit() {
    string circuitName;
    cout << "Enter name of circuit: ";
    cin >> circuitName;
    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    auto circuit = make_unique<Circuit>(circuitName);
    string expression;
    cout << "Enter Nodes and Components (type 'Done' to finish):\n";
    cout << "  Format: Node <name> | Resistor <name> <n1> <n2> <val> | Battery <name> <n1> <n2> <val> | Switch <name> <n1> <n2> ON/OFF\n";
    while (true) {
        if (!getline(cin, expression) || expression == "Done") {
            break;
        }
        vector<string> tokenList = tokenize(expression);
        if (expressionValidator(tokenList, circuit.get(), true)) {
            executeExpression(tokenList, circuit.get());
        }
    }
    solveAndReport(*circuit);
    return circuit;
}

void saveCircuit(Circuit* currentCircuit) {
    if (!currentCircuit) {
        cout << "\nNo active circuit to save.\n\n";
        return;
    }
    filesystem::create_directories("circuits/user");
    string path = "circuits/user/" + currentCircuit->getName() + ".circuit";
    if (filesystem::exists(path)) {
        int choice = saveMenu();
        string rename;
        switch (choice) {
            case 1:
                currentCircuit->save();
                break;
            case 2:
                cout << "\nEnter new name: ";
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                getline(cin, rename);
                currentCircuit->changeName(rename);
                saveCircuit(currentCircuit);
                break;
            case 3:
                break;
            default:
                cout << "\nEnter a valid input!\n\n";
                break;
        }
    } else {
        currentCircuit->save();
    }
}

unique_ptr<Circuit> loadCircuit() {
    string name;
    cout << "Enter name of circuit to load: ";
    cin >> name;
    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    string path = "circuits/user/" + name + ".circuit";
    if (!filesystem::exists(path)) {
        cout << "\nNo such circuit exists.\n\n";
        return nullptr;
    }

    ifstream file(path);
    if (!file) {
        cout << "\nCircuit could not be loaded.\n\n";
        return nullptr;
    }

    getline(file, name);
    auto newCircuit = make_unique<Circuit>(name);
    string expression;
    while (getline(file, expression)) {
        if (expression == "Done") {
            break;
        }
        vector<string> tokenList = tokenize(expression);
        if (expressionValidator(tokenList, newCircuit.get())) {
            executeExpression(tokenList, newCircuit.get());
        } else {
            cout << "\nCircuit can't be loaded.\nSave file corrupted.\n\n";
            return nullptr;
        }
    }
    cout << "\n" << name << " circuit loaded successfully!\n";
    solveAndReport(*newCircuit);
    return newCircuit;
}

void modifyCircuit(Circuit* currentCircuit) {
    if (!currentCircuit) {
        cout << "\nNo active circuit. Create or load a circuit first.\n\n";
        return;
    }
    cout << "Commands: add <expr> | remove <name> | update <expr> | toggle <switch> | cancel\n";
    cout << "Enter expression: ";
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    string expression;
    getline(cin, expression);

    vector<string> tokenList = tokenize(expression);
    if (tokenList.empty()) {
        cout << "\nPlease enter a valid expression.\n\n";
        return;
    }

    string keyword = tokenList[0];
    tokenList.erase(tokenList.begin());
    bool modified = false;

    if (keyword == "toggle" && tokenList.size() == 1) {
        currentCircuit->toggle(tokenList[0]);
        modified = true;
    } else if (keyword == "add" && tokenList.size() > 1) {
        if (expressionValidator(tokenList, currentCircuit, true)) {
            executeExpression(tokenList, currentCircuit);
            modified = true;
        }
    } else if (keyword == "remove" && tokenList.size() == 1) {
        string name = tokenList[0];
        if (currentCircuit->hasNode(name)) {
            currentCircuit->deleteNode(name);
            modified = true;
        } else if (currentCircuit->hasComponent(name)) {
            currentCircuit->deleteComponent(name);
            modified = true;
        } else {
            cout << "\n" << name << " does not exist!\n\n";
        }
    } else if (keyword == "update" && tokenList.size() == 5) {
        string name = tokenList[1];
        if (!currentCircuit->hasComponent(name)) {
            cout << "\nComponent '" << name << "' does not exist!\n\n";
        } else if (expressionValidator(tokenList, currentCircuit, true, true)) {
            currentCircuit->deleteComponent(name);
            executeExpression(tokenList, currentCircuit);
            modified = true;
        }
    } else if (keyword == "cancel") {
        return;
    } else {
        cout << "\nEnter a valid keyword/syntax.\n\n";
    }

    if (modified) {
        solveAndReport(*currentCircuit);
    }
}

void queryCircuit(const Circuit& circuit) {
    if (!circuit.isSolved()) {
        cout << "\nCircuit is not solved: " << circuit.getSolvedData().errorMessage << "\n\n";
        return;
    }

    while (true) {
        int choice = queryMenu();
        switch (choice) {
            case 1:
                handleFullSummary(circuit);
                break;
            case 2:
                handleNodePotential(circuit);
                break;
            case 3:
                handlePotentialDifference(circuit);
                break;
            case 4:
                handleComponentQuery(circuit);
                break;
            case 5:
                handlePathQuery(circuit);
                break;
            case 6:
                return;
            default:
                cout << "Enter valid option!!\n\n";
                break;
        }
    }
}

void runCircuitSolver() {
    unique_ptr<Circuit> currentCircuit;
    while (true) {
        string name = currentCircuit ? currentCircuit->getName() : "";
        bool solved = currentCircuit ? currentCircuit->isSolved() : false;
        int choice = circuitSolverMenu(name, solved);
        switch (choice) {
            case 1:
                currentCircuit = addCircuit();
                break;
            case 2: {
                auto loaded = loadCircuit();
                if (loaded) {
                    currentCircuit = std::move(loaded);
                }
                break;
            }
            case 3:
                modifyCircuit(currentCircuit.get());
                break;
            case 4:
                saveCircuit(currentCircuit.get());
                break;
            case 5:
                if (!currentCircuit) {
                    cout << "\nNo active circuit. Create or load a circuit first.\n\n";
                } else {
                    queryCircuit(*currentCircuit);
                }
                break;
            case 6:
                return;
            default:
                cout << "Enter valid option!!\n\n";
                break;
        }
    }
}
