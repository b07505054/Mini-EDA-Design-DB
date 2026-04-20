# Mini EDA Design DB

A lightweight hierarchical design database and connectivity query engine implemented in modern C++.

This project models core infrastructure concepts commonly found in EDA (Electronic Design Automation) platforms, including hierarchical design representation, connectivity management, structural validation, and incremental updates.

---

## Overview

This project is designed as a **systems-oriented C++ infrastructure project**, focusing on:

- hierarchical object modeling
- parsing and database design
- connectivity representation
- validation and correctness
- incremental (in-place) updates

Instead of treating the system as a one-time parser, it was extended into a **mutable in-memory design database**, where localized edits can be applied without rebuilding the entire design.

---

## Features

- Custom netlist parser
- Hierarchical design database
- Support for:
  - cells
  - ports
  - instances
  - nets
- Connectivity query engine
- Hierarchical path resolution (`TOP/u1`)
- Endpoint resolution (`u2.Y`)
- Structural validation checks
- Serialization / deserialization
- Incremental update engine (no full re-parse required)
- Unit testing for correctness
- CMake-based build system

---

## Example Netlist

```txt
cell INV
  port A INPUT
  port Y OUTPUT
endcell

cell NAND2
  port A INPUT
  port B INPUT
  port Y OUTPUT
endcell

cell TOP
  port IN1 INPUT
  port IN2 INPUT
  port OUT OUTPUT

  inst u1 INV
  inst u2 NAND2

  net n1
  net n2
  net n3
  net n4

  connect IN1 n1
  connect u1.A n1

  connect u1.Y n2
  connect u2.A n2

  connect IN2 n3
  connect u2.B n3

  connect u2.Y n4
  connect OUT n4
endcell
```

---

## Build

### Windows

```bash
cmake -S . -B build
cmake --build build --config Release
```

### Linux / macOS

```bash
cmake -S . -B build
cmake --build build
```

---

## Run Demo

### Windows

```bash
.\build\Release\mini_eda_design_db.exe examples\sample_design.net
```

### Linux / macOS

```bash
./build/mini_eda_design_db examples/sample_design.net
```

---

## Run Tests

### Windows

```bash
.\build\Release\eda_tests.exe
```

### Linux / macOS

```bash
./build/eda_tests
```

---

## Example Output

```txt
Successfully parsed design file: examples/sample_design.net

Hierarchical instance paths from TOP:
  - TOP/u1
  - TOP/u2

Resolved TOP/u1 -> master cell type: INV
Resolved TOP/u2 -> master cell type: NAND2
Resolved endpoint u2.Y: TOP/u2.Y -> NAND2

=== Incremental Update Demo ===
Created net n5 in TOP
Moved connection u1.Y from n2 to n5
Moved connection u2.A from n2 to n5

Connections for net n2 after incremental update:
  (none)

Connections for net n5 after incremental update:
  - u1.Y
  - u2.A

Removed empty net n2 after incremental update

Nets after cleanup:
  - n1
  - n3
  - n4
  - n5

Validation: PASS

Serialized design to: examples/roundtrip_output.net
Deserialization succeeded from: examples/roundtrip_output.net
```

---

## Tests

The project includes unit tests covering:

- parser correctness
- missing master cell detection
- invalid instance-port connections
- empty net detection
- hierarchical query resolution
- serialization/deserialization roundtrip
- incremental update behavior

Example:

```txt
All tests passed.
```

---

## System Design

### 1. Hierarchical Object Model

The design database organizes data as:

- Cell
  - Ports
  - Instances
  - Nets

Each cell owns its components, making the system modular and extensible.

---

### 2. Connectivity Representation

Each net stores a list of connected endpoints:

- Top-level ports (e.g. `OUT`)
- Instance ports (e.g. `u2.Y`)

This allows efficient validation and query without requiring a full graph engine in the first iteration.

---

### 3. Hierarchical Path Resolution

The system supports resolving:

- Instance paths: `TOP/u1`
- Endpoint references: `u2.Y`

This enables navigation across hierarchical design structures similar to real EDA tools.

---

### 4. Incremental Update Engine

Instead of rebuilding the database after every change, the system supports **localized updates**:

- create net
- connect endpoint
- disconnect endpoint
- move connection between nets

This allows the database to behave like a **mutable infrastructure system**, rather than a static parser.

---

### 5. Validation Strategy

Structural validation checks detect:

- missing master cell references
- invalid instance-port references
- invalid top-level endpoints
- empty nets

After incremental edits, empty nets may temporarily exist.  
An optional cleanup step removes empty nets before final validation.

---

### 6. Persistence

The system supports saving and reloading the design database via a custom text format, enabling:

- reproducibility
- debugging
- offline inspection

---

## Design Philosophy

This project intentionally focuses on **infrastructure-level concerns** rather than application-level features.

Key ideas:

- explicit data ownership
- separation of parsing, storage, query, and validation
- non-destructive editing (incremental updates)
- correctness-first validation
- extensibility for future features

---

## Future Improvements

- graph-based fan-in / fan-out traversal
- ID-based storage for better memory locality
- performance benchmarking (parse/query/update latency)
- transaction / rollback support
- configurable validation severity levels
- JSON or binary serialization format

---

## Why this project

I built this project to practice **systems-level C++ design** in a setting closer to real infrastructure software.

Instead of focusing on UI or ML workflows, this project emphasizes:

- object modeling
- data structure design
- correctness and validation
- mutable in-memory systems
- extensible architecture

---

## Resume Summary

Built a C++ hierarchical design database to model circuit-style structures including cells, instances, nets, and ports. Implemented parsing, connectivity queries, structural validation, serialization, and an incremental update engine to support localized edits without full re-parsing.