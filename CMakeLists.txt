cmake_minimum_required(VERSION 3.20)

project(CircuitSimulator
    VERSION 5.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Pure, I/O-free circuit simulation core and JSON API (WASM-ready)
add_library(circuit_core STATIC
    src/core/circuit.cpp
    src/core/components.cpp
    src/core/node.cpp

    src/components/battery.cpp
    src/components/resistors.cpp
    src/components/switch.cpp

    src/calculations/mnaSolver.cpp

    src/api/jsonSolver.cpp
)

target_include_directories(circuit_core
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
        ${PROJECT_SOURCE_DIR}/third_party
)

# JSON stdin/stdout executable
add_executable(CircuitSimulator
    src/main.cpp
)

target_link_libraries(CircuitSimulator
    PRIVATE
        circuit_core
)
