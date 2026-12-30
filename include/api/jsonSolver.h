#ifndef JSON_SOLVER_H
#define JSON_SOLVER_H

#include <string>

// Pure JSON-in / JSON-out entry point for the circuit solver.
// Free of std::cin, std::cout, and filesystem I/O so it can run as a CLI tool,
// be called from Node.js, or be compiled to WebAssembly (Emscripten) later.
std::string solveCircuitJson(const std::string& requestJson);

#endif
