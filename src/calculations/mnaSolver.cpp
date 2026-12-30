#include "calculations/mnaSolver.h"

#include <algorithm>
#include <cmath>
#include <queue>
#include <unordered_set>

#include "components/battery.h"
#include "components/resistors.h"
#include "components/switch.h"
#include "core/circuit.h"
#include "core/components.h"
#include "core/node.h"

namespace {
constexpr double kPivotEpsilon = 1e-12;
}

MNASystem::MNASystem(int numNodes, int numVoltageSources)
    : numNodes(numNodes),
      numVoltageSources(numVoltageSources),
      A(numNodes + numVoltageSources, std::vector<double>(numNodes + numVoltageSources, 0.0)),
      z(numNodes + numVoltageSources, 0.0) {}

void MNASystem::stampConductance(int n1, int n2, double conductance) {
    if (n1 >= 0) {
        A[n1][n1] += conductance;
    }
    if (n2 >= 0) {
        A[n2][n2] += conductance;
    }
    if (n1 >= 0 && n2 >= 0) {
        A[n1][n2] -= conductance;
        A[n2][n1] -= conductance;
    }
}

void MNASystem::stampVoltageSource(int nPos, int nNeg, int vsIndex, double voltage) {
    int row = numNodes + vsIndex;
    if (nPos >= 0) {
        A[nPos][row] += 1.0;
        A[row][nPos] += 1.0;
    }
    if (nNeg >= 0) {
        A[nNeg][row] -= 1.0;
        A[row][nNeg] -= 1.0;
    }
    z[row] += voltage;
}

void MNASystem::stampCurrentSource(int nFrom, int nTo, double current) {
    if (nFrom >= 0) {
        z[nFrom] -= current;
    }
    if (nTo >= 0) {
        z[nTo] += current;
    }
}

bool MNASystem::solve(std::vector<double>& solution, std::string& errorMessage) const {
    const int n = numNodes + numVoltageSources;
    if (n == 0) {
        solution.clear();
        return true;
    }

    std::vector<std::vector<double>> mat = A;
    std::vector<double> rhs = z;

    // Gaussian elimination with partial pivoting
    for (int col = 0; col < n; ++col) {
        int pivotRow = col;
        double maxVal = std::abs(mat[col][col]);
        for (int row = col + 1; row < n; ++row) {
            double val = std::abs(mat[row][col]);
            if (val > maxVal) {
                maxVal = val;
                pivotRow = row;
            }
        }

        if (maxVal < kPivotEpsilon) {
            errorMessage = "Circuit matrix is singular (possible shorted voltage source, conflicting batteries, or zero-resistance loop).";
            return false;
        }

        if (pivotRow != col) {
            std::swap(mat[col], mat[pivotRow]);
            std::swap(rhs[col], rhs[pivotRow]);
        }

        const double pivot = mat[col][col];
        for (int row = col + 1; row < n; ++row) {
            const double factor = mat[row][col] / pivot;
            if (factor == 0.0) {
                continue;
            }
            for (int k = col; k < n; ++k) {
                mat[row][k] -= factor * mat[col][k];
            }
            rhs[row] -= factor * rhs[col];
        }
    }

    // Back substitution
    solution.assign(n, 0.0);
    for (int row = n - 1; row >= 0; --row) {
        double sum = rhs[row];
        for (int col = row + 1; col < n; ++col) {
            sum -= mat[row][col] * solution[col];
        }
        solution[row] = sum / mat[row][row];
    }

    return true;
}

namespace {

bool isConductingComponent(const Component* comp) {
    if (comp->getType() == "Switch") {
        const auto* sw = static_cast<const Switch*>(comp);
        return sw->getState() == SwitchState::Closed;
    }
    return true;
}

std::string choosePrimaryReferenceNode(const Circuit& circuit) {
    if (circuit.getNode("GND") != nullptr) {
        return "GND";
    }
    if (circuit.getNode("0") != nullptr) {
        return "0";
    }
    // Prefer negative terminal (node2) of the first Battery
    for (const auto& [name, comp] : circuit.getComponents()) {
        if (comp->getType() == "Battery" && comp->getNode2() != nullptr) {
            return comp->getNode2()->getName();
        }
    }
    return circuit.getNodes().begin()->first;
}

std::unordered_set<std::string> markGroundNodesPerIsland(
    const Circuit& circuit,
    const std::string& primaryRef) {

    std::unordered_map<std::string, std::vector<std::string>> adj;
    for (const auto& [nodeName, nodePtr] : circuit.getNodes()) {
        adj[nodeName] = {};
    }
    for (const auto& [compName, compPtr] : circuit.getComponents()) {
        if (!compPtr->isConnected() || !isConductingComponent(compPtr.get())) {
            continue;
        }
        std::string n1 = compPtr->getNode1()->getName();
        std::string n2 = compPtr->getNode2()->getName();
        adj[n1].push_back(n2);
        adj[n2].push_back(n1);
    }

    std::unordered_set<std::string> visited;
    std::unordered_set<std::string> groundedNodes;

    auto bfsMark = [&](const std::string& startNode) {
        groundedNodes.insert(startNode);
        std::queue<std::string> q;
        q.push(startNode);
        visited.insert(startNode);
        while (!q.empty()) {
            std::string curr = q.front();
            q.pop();
            for (const std::string& nxt : adj[curr]) {
                if (!visited.contains(nxt)) {
                    visited.insert(nxt);
                    q.push(nxt);
                }
            }
        }
    };

    bfsMark(primaryRef);

    // Ground one reference node for any disconnected conducting island (e.g. behind an open switch)
    for (const auto& [nodeName, nodePtr] : circuit.getNodes()) {
        if (!visited.contains(nodeName)) {
            bfsMark(nodeName);
        }
    }

    return groundedNodes;
}

}  // namespace

SolvedCircuit MNASolver::solve(Circuit& circuit, const std::string& requestedReferenceNode) {
    SolvedCircuit result;

    if (circuit.getNodes().empty()) {
        result.valid = false;
        result.errorMessage = "Circuit has no nodes to solve.";
        circuit.setSolvedData(result);
        return result;
    }

    if (!requestedReferenceNode.empty()) {
        if (circuit.getNode(requestedReferenceNode) == nullptr) {
            result.valid = false;
            result.errorMessage = "Requested referenceNode '" + requestedReferenceNode + "' does not exist in the circuit.";
            circuit.setSolvedData(result);
            return result;
        }
        result.referenceNode = requestedReferenceNode;
    } else {
        result.referenceNode = choosePrimaryReferenceNode(circuit);
    }
    std::unordered_set<std::string> groundedNodes = markGroundNodesPerIsland(circuit, result.referenceNode);

    // Assign MNA matrix indices to non-ground nodes
    std::unordered_map<std::string, int> nodeIndex;
    int nextNodeIdx = 0;
    for (const auto& [name, nodePtr] : circuit.getNodes()) {
        if (groundedNodes.contains(name)) {
            nodeIndex[name] = -1;
        } else {
            nodeIndex[name] = nextNodeIdx++;
        }
    }

    // Collect voltage-source branches (Batteries and Closed Switches)
    struct VSBranch {
        const Component* comp;
        int vsIndex;
        double voltage;
    };
    std::vector<VSBranch> vsBranches;
    std::unordered_map<std::string, int> compToVsIndex;

    for (const auto& [name, compPtr] : circuit.getComponents()) {
        const Component* comp = compPtr.get();
        if (!comp->isConnected()) {
            continue;
        }
        if (comp->getType() == "Resistor") {
            const auto* res = static_cast<const Resistor*>(comp);
            if (res->getResistance() <= 0.0) {
                result.valid = false;
                result.errorMessage = "Resistor '" + name + "' has non-positive resistance.";
                circuit.setSolvedData(result);
                return result;
            }
        } else if (comp->getType() == "Battery") {
            const auto* bat = static_cast<const Battery*>(comp);
            int idx = static_cast<int>(vsBranches.size());
            vsBranches.push_back({comp, idx, bat->getEMF()});
            compToVsIndex[name] = idx;
        } else if (comp->getType() == "Switch") {
            const auto* sw = static_cast<const Switch*>(comp);
            if (sw->getState() == SwitchState::Closed) {
                int idx = static_cast<int>(vsBranches.size());
                vsBranches.push_back({comp, idx, 0.0});
                compToVsIndex[name] = idx;
            }
        }
    }

    MNASystem sys(nextNodeIdx, static_cast<int>(vsBranches.size()));

    // Stamp all conducting components
    for (const auto& [name, compPtr] : circuit.getComponents()) {
        const Component* comp = compPtr.get();
        if (!comp->isConnected()) {
            continue;
        }
        int n1 = nodeIndex.at(comp->getNode1()->getName());
        int n2 = nodeIndex.at(comp->getNode2()->getName());

        if (comp->getType() == "Resistor") {
            const auto* res = static_cast<const Resistor*>(comp);
            sys.stampConductance(n1, n2, 1.0 / res->getResistance());
        } else if (compToVsIndex.contains(name)) {
            int vsIdx = compToVsIndex.at(name);
            sys.stampVoltageSource(n1, n2, vsIdx, vsBranches[vsIdx].voltage);
        }
    }

    std::vector<double> solution;
    std::string err;
    if (!sys.solve(solution, err)) {
        result.valid = false;
        result.errorMessage = err;
        circuit.setSolvedData(result);
        return result;
    }

    // Store node potentials
    for (const auto& [name, nodePtr] : circuit.getNodes()) {
        int idx = nodeIndex.at(name);
        double potential = (idx >= 0) ? solution[idx] : 0.0;
        if (std::abs(potential) < 1e-12) {
            potential = 0.0;
        }
        nodePtr->setPotential(potential);
        result.nodePotentials[name] = potential;
    }

    // Compute and store component currents, voltage drops, and powers
    for (const auto& [name, compPtr] : circuit.getComponents()) {
        const Component* comp = compPtr.get();
        if (!comp->isConnected()) {
            continue;
        }
        ComponentResult cr;
        cr.name = name;
        cr.type = comp->getType();
        cr.node1 = comp->getNode1()->getName();
        cr.node2 = comp->getNode2()->getName();

        double v1 = result.nodePotentials.at(cr.node1);
        double v2 = result.nodePotentials.at(cr.node2);
        cr.voltageDrop = v1 - v2;

        if (cr.type == "Resistor") {
            const auto* res = static_cast<const Resistor*>(comp);
            cr.current = cr.voltageDrop / res->getResistance();
            cr.power = cr.voltageDrop * cr.current;
        } else if (cr.type == "Battery") {
            int vsIdx = compToVsIndex.at(name);
            cr.current = solution[nextNodeIdx + vsIdx];
            cr.power = cr.voltageDrop * cr.current;
        } else if (cr.type == "Switch") {
            const auto* sw = static_cast<const Switch*>(comp);
            if (sw->getState() == SwitchState::Closed) {
                int vsIdx = compToVsIndex.at(name);
                cr.current = solution[nextNodeIdx + vsIdx];
            } else {
                cr.current = 0.0;
            }
            cr.power = 0.0;
        }

        if (std::abs(cr.current) < 1e-12) cr.current = 0.0;
        if (std::abs(cr.voltageDrop) < 1e-12) cr.voltageDrop = 0.0;
        if (std::abs(cr.power) < 1e-12) cr.power = 0.0;

        result.componentResults[name] = cr;
    }

    result.valid = true;
    circuit.setSolvedData(result);
    return result;
}
