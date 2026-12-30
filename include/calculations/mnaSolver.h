#ifndef MNA_SOLVER_H
#define MNA_SOLVER_H

#include <string>
#include <unordered_map>
#include <vector>

class Circuit;

struct ComponentResult {
    std::string name;
    std::string type;
    std::string node1;
    std::string node2;
    double current = 0.0;      // Current from node1 -> node2 (Amperes, passive sign convention)
    double voltageDrop = 0.0;  // V(node1) - V(node2) (Volts)
    double power = 0.0;        // voltageDrop * current (Watts; >0 absorbed, <0 supplied)
};

struct SolvedCircuit {
    bool valid = false;
    std::string errorMessage;
    std::string referenceNode;
    std::unordered_map<std::string, double> nodePotentials;
    std::unordered_map<std::string, ComponentResult> componentResults;
};

class MNASystem {
private:
    int numNodes;
    int numVoltageSources;
    std::vector<std::vector<double>> A;
    std::vector<double> z;

public:
    MNASystem(int numNodes, int numVoltageSources);

    void stampConductance(int n1, int n2, double conductance);
    void stampVoltageSource(int nPos, int nNeg, int vsIndex, double voltage);
    void stampCurrentSource(int nFrom, int nTo, double current);

    bool solve(std::vector<double>& solution, std::string& errorMessage) const;
};

class MNASolver {
public:
    static SolvedCircuit solve(Circuit& circuit, const std::string& requestedReferenceNode = "");
};

#endif
