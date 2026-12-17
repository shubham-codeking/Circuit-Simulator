# Circuit Simulator

A C++ project built to learn software engineering, Git/GitHub workflows, and electronics concepts by gradually developing a circuit simulator from scratch.

The long-term goal is to evolve this project from a simple calculator into a more advanced circuit analysis and simulation tool.

## Current Version

v4.2 – Circuit Builder 3.0

### Features

#### Electrical Calculations

- Calculate Resistance, Voltage, Power, Current from any combination of two or more known quantities
- SI units (ohm, V, W, A) are now supported
- prefixes k(kilo) and m(milli) are now supported

#### Resistance Networks

- Series Resistance
- Parallel Resistance
- Build arbitrary series/parallel resistor networks using expressions such as: R1+R2||R3
- "+" is series and "||" is parallel

#### Circuit Solver (MNA)

- Build, modify (`add`, `remove`, `update`, `toggle`), save, and load circuits using `Node`, `Resistor`, `Battery`, and `Switch` components
- Solve arbitrary DC circuits (including Wheatstone bridges, multi-battery meshes, and switched branches) using Modified Nodal Analysis (MNA) with partial-pivoting Gaussian elimination
- Query solved circuit data: full circuit summary, node potentials, potential differences between any two nodes, component currents/voltages/powers, and path queries

---

## Project Structure

```text
Circuit-Simulator/
├── CMakeLists.txt
├── include/
│   ├── calculations/
│   │   ├── circuitCalc.h
│   │   ├── elec_calculation.h
│   │   ├── mnaSolver.h
│   │   └── resistanceCalc.h
│   ├── components/
│   │   ├── battery.h
│   │   ├── resistors.h
│   │   └── switch.h
│   ├── core/
│   │   ├── circuit.h
│   │   ├── components.h
│   │   ├── elec_quantity.h
│   │   └── node.h
│   ├── ui/
│   │   └── menus.h
│   └── utilities/
│       ├── circuitUtilities.h
│       └── utilities.h
└── src/
    ├── main.cpp
    ├── calculations/
    │   ├── circuitCalc.cpp
    │   ├── elec_calculation.cpp
    │   ├── mnaSolver.cpp
    │   └── resistanceCalc.cpp
    ├── components/
    │   ├── battery.cpp
    │   ├── resistors.cpp
    │   └── switch.cpp
    ├── core/
    │   ├── circuit.cpp
    │   ├── components.cpp
    │   ├── elec_quantity.cpp
    │   └── node.cpp
    ├── ui/
    │   └── menus.cpp
    └── utilities/
        ├── circuitUtilities.cpp
        └── utilities.cpp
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
- File I/O

## Building the Project

Configure and build with CMake:
```bash
cmake -S . -B build -G Ninja
cmake --build build
```

Run:
```bash
./build/CircuitSimulator
```

## How to Use

1. **Electrical Calculation (Option 1)**:
   - Enter at least two known quantities (`Resistance`, `Power`, `Current`, `Voltage`) using SI units and optional `k` (kilo) or `m` (milli) prefixes (e.g., `10ohm`, `2kohm`, `500mA`, `12V`).
   - Leave unknown values blank or enter `?`.

2. **Combination Of Resistance (Option 2)**:
   - Choose Series, Parallel, or Expression mode.
   - In Expression mode, enter the resistors (`R1`, `R2`, ...) and then an expression like `R1+(R2||R3)`.

3. **Circuit Solver (Option 3)**:
   - **Create New Circuit**: Name your circuit and enter nodes/components line by line, ending with `Done`:
     - `Node <name>`
     - `Resistor <name> <node1> <node2> <value>` (e.g. `Resistor R1 A B 1kohm`)
     - `Battery <name> <node1> <node2> <value>` (`node1` is `+`, `node2` is `-`, e.g. `Battery V1 A GND 10V`)
     - `Switch <name> <node1> <node2> <ON|OFF>` (e.g. `Switch S1 B C ON`)
     - Note: `GND` or `0` is used as the `0 V` reference node if present; otherwise the negative terminal of the first battery is used.
   - **Modify Current Circuit**: Use `add <expr>`, `remove <name>`, `update <expr>`, `toggle <switchName>`, or `cancel`. The circuit is automatically re-solved after each modification.
   - **Save / Load Circuit**: Save circuits to `circuits/user/<name>.circuit` and load them later.
   - **Query Solved Data**: Inspect the **Full Circuit Summary**, **Node Potential**, **Potential Difference** between two nodes, **Component Info** (current, voltage drop, power), or **Path Query** (enter `start end` or a full space-separated node sequence like `A B C GND`).

## Roadmap

- [x] V1 - Ohm's Law Calculator
- [x] V2 - Circuit Fundamentals Calculator
- [x] V3 - Component-Based Architecture
- [x] V4 - Circuit Builder
    - [x] V4.1 - Circuit Builder 2.0
    - [x] V4.2 - Circuit Builder 3.0
- [ ] V5 - RC Circuit Simulation
- [ ] V6 - GUI Interface
- [ ] V7 - Mini-SPICE Style Simulator

---

## Why I Built This

This project serves as a long-term learning project for:

- C++
- Software Engineering
- Git & GitHub
- Project Architecture

Rather than building many small projects, the goal is to continuously expand a single project and learn how software evolves over time.
