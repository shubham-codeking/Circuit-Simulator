#include <iostream>
#include <iterator>
#include <string>

#include "api/jsonSolver.h"

int main() {
    std::string input((std::istreambuf_iterator<char>(std::cin)),
                      std::istreambuf_iterator<char>());
    std::cout << solveCircuitJson(input) << '\n';
    return 0;
}
