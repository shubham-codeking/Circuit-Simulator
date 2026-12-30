# Circuit Simulator

A C++ project built to learn software engineering, Git/GitHub workflows, and electronics concepts by gradually developing a circuit simulator from scratch.

The long-term goal is to evolve this project from a simple calculator into a full web product with a React frontend, Node.js backend, database, authentication, and a C++ computation engine.

## Current Version

v5.0 – JSON Engine (MNA Solver API)

### Features

#### JSON Computation Engine (`circuit_core` + `CircuitSimulator`)

- Pure, I/O-free `circuit_core` static library exposing `solveCircuitJson(const std::string& requestJson)` (ready for Node.js integration or WebAssembly via Emscripten)
- Versioned JSON request/response envelope (`schemaVersion: "1.0"`) with structured error codes
- Supports `resistor`, `battery`, and `switch` (`ON`/`OFF`) components with SI numeric values
- Solves arbitrary DC circuits (including Wheatstone bridges, multi-battery meshes, and switched branches) using Modified Nodal Analysis (MNA) with partial-pivoting Gaussian elimination
- Supports optional `queries[]`: `summary`, `node_potential`, `potential_difference`, `component`, and `path`
- Designed to scale to future analysis types (`transient` for RC/RL circuits, `ac`) and components (`capacitor`, `inductor`, etc.)

---

## Project Structure

```text
Circuit-Simulator/
├── CMakeLists.txt
├── examples/
│   ├── voltage_divider.json
│   └── wheatstone_bridge.json
├── include/
│   ├── api/
│   │   └── jsonSolver.h
│   ├── calculations/
│   │   └── mnaSolver.h
│   ├── components/
│   │   ├── battery.h
│   │   ├── resistors.h
│   │   └── switch.h
│   └── core/
│       ├── circuit.h
│       ├── components.h
│       └── node.h
├── src/
│   ├── main.cpp
│   ├── api/
│   │   └── jsonSolver.cpp
│   ├── calculations/
│   │   └── mnaSolver.cpp
│   ├── components/
│   │   ├── battery.cpp
│   │   ├── resistors.cpp
│   │   └── switch.cpp
│   └── core/
│       ├── circuit.cpp
│       ├── components.cpp
│       └── node.cpp
└── third_party/
    └── nlohmann/
        └── json.hpp
```

## Concepts Practiced

- Functions
- Header Files
- Multi-file Projects
- Strings
- STL
- Modular Design
- Vectors
- Git
- GitHub
- Version Tags
- OOPs
- Maps
- Unordered_maps
- Stacks
- Exception Handling
- Expression Parsing
- Smart Pointers (`std::unique_ptr`)
- CMake
- Modified Nodal Analysis (MNA)
- Gaussian Elimination
- JSON API Design (`nlohmann/json`)
- Library / Executable Separation (WASM-ready core)

## Building the Project

Configure and build with CMake:
```bash
cmake -S . -B build -G Ninja
cmake --build build
```

Run with a JSON file on `stdin`:
```bash
./build/CircuitSimulator < examples/wheatstone_bridge.json
```

On Windows PowerShell:
```powershell
Get-Content examples\wheatstone_bridge.json -Raw | .\build\CircuitSimulator.exe
```

## JSON API Format

### Request
```json
{
  "schemaVersion": "1.0",
  "analysis": { "type": "dc" },
  "circuit": {
    "name": "voltage_divider_with_switch",
    "referenceNode": "GND",
    "nodes": ["A", "B", "C", "GND"],
    "components": [
      { "type": "battery", "name": "V1", "node1": "A", "node2": "GND", "value": 10 },
      { "type": "resistor", "name": "R1", "node1": "A", "node2": "B", "value": 2000 },
      { "type": "switch", "name": "S1", "node1": "B", "node2": "C", "state": "ON" }
    ]
  },
  "queries": [
    { "type": "node_potential", "node": "B" },
    { "type": "potential_difference", "node1": "A", "node2": "B" },
    { "type": "component", "name": "R1" },
    { "type": "path", "nodes": ["A", "B", "C"] }
  ]
}
```
- All component values are **SI numbers**: `resistor` in ohms (`> 0`), `battery` in volts (`node1` is `+`, `node2` is `-`).
- `switch` uses `"state": "ON"` or `"OFF"`.
- `referenceNode` is optional; if omitted, `GND`/`0` is preferred, then the negative terminal of the first battery.

### Response
```json
{
  "schemaVersion": "1.0",
  "ok": true,
  "analysis": "dc",
  "referenceNode": "GND",
  "solution": {
    "nodePotentials": { "A": 10.0, "B": 5.0, "GND": 0.0 },
    "components": {
      "R1": { "type": "resistor", "node1": "A", "node2": "B", "voltageDrop": 5.0, "current": 0.0025, "power": 0.0125 }
    }
  },
  "queries": [ ... ],
  "error": null
}
```
On error, `"ok"` is `false` and `"error"` contains `{ "code": "...", "message": "..." }`.

## Roadmap

- [x] V1 - Ohm's Law Calculator
- [x] V2 - Circuit Fundamentals Calculator
- [x] V3 - Component-Based Architecture
- [x] V4 - Circuit Builder
    - [x] V4.1 - Circuit Builder 2.0
    - [x] V4.2 - Circuit Builder 3.0
- [x] V5 - JSON Engine (WASM-ready Core & API)
- [ ] V6 - React Frontend & Node.js Backend
- [ ] V7 - RC Circuit Simulation & Plots
- [ ] V8 - Database, Auth & Full Product Deployment

---

## Why I Built This

This project serves as a long-term learning project for:

- C++
- Software Engineering
- Git & GitHub
- Project Architecture

Rather than building many small projects, the goal is to continuously expand a single project and learn how software evolves over time.
