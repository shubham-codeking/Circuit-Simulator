#ifndef CIRCUIT_CALC_H
#define CIRCUIT_CALC_H

#include <memory>
#include "core/circuit.h"

std::unique_ptr<Circuit> addCircuit();
void saveCircuit(Circuit* currentCircuit);
std::unique_ptr<Circuit> loadCircuit();
void modifyCircuit(Circuit* currentCircuit);
void queryCircuit(const Circuit& circuit);
void runCircuitSolver();

#endif
