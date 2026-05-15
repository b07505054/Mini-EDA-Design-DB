# Mini EDA Design DB

A modern C++ EDA infrastructure project that combines a hierarchical design database, connectivity and validation engines, numerical simulation components, and an agent-ready workflow layer.

The project started as a lightweight circuit design database, then evolved into a small **AI-assisted engineering tool platform**. It now models how an LLM agent or API service can route user intent into deterministic EDA tools, execute analysis workflows, trace each step, and return structured results for a CLI, FastAPI adapter, or future frontend.

It is intentionally compact, but it touches several core areas found in production engineering software: parsing, mutable in-memory data models, rule validation, sparse-matrix stamping, numerical solving, simplified circuit simulation, retrieval over design context, workflow tracing, and tool-schema based integration.

---

## Overview

This project is designed as a **systems-oriented EDA and AI workflow infrastructure project**, focusing on:

- hierarchical design object modeling
- netlist parsing and mutable database design
- connectivity query and structural validation
- incremental in-place design updates
- timing, simulation-log, and graph-analysis utilities
- sparse matrix assembly and numerical solving
- simplified DC circuit simulation using nodal analysis
- agent-style planner and tool routing
- JSON tool schemas, structured outputs, and workflow tracing
- FastAPI-based integration for API-facing demos

Instead of treating the system as a one-time parser, it behaves like a small extensible engineering platform: localized edits can be applied without rebuilding the design, analysis tools can be invoked through a router, and results can be consumed by automation layers.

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
- Planner / tool router layer for agent-style workflows
- Structured output objects for CLI/API/frontend integration
- JSON tool schema for LLM/function-call style contracts
- FastAPI adapter for API-facing demos
- Workflow tracing for routed tool execution
- Timing analysis engine with simple critical-path estimation
- SPICE log analyzer for warnings, errors, and measurement extraction
- Sparse matrix assembly and Gaussian linear solver
- Newton-Raphson numerical method utility
- Small DC circuit simulator using nodal analysis
- Retrieval index over design objects for lightweight RAG-style context lookup
- Graph visualization export as DOT and JSON graph data
- Unit testing for correctness
- CMake-based build system

---

## Agent-Ready Architecture

```txt
User
  |
  v
LLM Agent
  |
  v
Planner / Tool Router
  |
  v
EDA Tool Layer
  |-- Netlist Parser
  |-- Connectivity Query Engine
  |-- Rule Validation Engine
  |-- Timing Analysis Engine
  |-- SPICE Log Analyzer
  |-- Sparse Matrix / Linear Solver
  |-- DC Circuit Simulator
  |-- Retrieval System (RAG-style index)
  |-- Graph Visualization Exporter
  `-- Design Database
  |
  v
Structured Output + Workflow Trace
  |
  v
Frontend / CLI / FastAPI
```

The current implementation keeps the agent boundary deterministic and testable. The `Planner` maps natural-language-like requests into tool intents, `EdaToolRouter` invokes the correct domain engine, and each tool returns a `StructuredOutput` object instead of printing ad hoc text.

### Upgrade Checklist

Phase 1:

- Tool routing: implemented in `Planner` and `EdaToolRouter`
- JSON tool schema: implemented under `schemas/`
- Validation engine: implemented in `DesignChecker` and routed as `rule_validation`
- RAG: implemented as a lightweight keyword retrieval index over design objects
- FastAPI: implemented as an API adapter in `api/server.py`
- Workflow tracing: implemented in `WorkflowTracer` and `run_traced()`

Phase 2:

- Timing analysis: implemented in `TimingAnalysisEngine`
- SPICE log analysis: implemented in `SpiceLogAnalyzer`
- Graph visualization: implemented in `GraphExporter` with DOT and JSON exports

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
- timing path estimation
- SPICE log summary extraction
- retrieval index search
- planner and tool router dispatch
- workflow tracing
- DOT / JSON graph export
- sparse matrix accumulation
- Gaussian linear solver
- Newton-Raphson root solving
- DC circuit simulation

Example:

```txt
All tests passed.
```

---

## System Design

### 0. Planner, Tool Router, and Structured Output

The agent-facing layer is intentionally small and deterministic:

- `Planner` classifies user queries into tool intents
- `EdaToolRouter` dispatches those intents to EDA engines
- `StructuredOutput` carries status, summary, and named result sections
- `WorkflowTracer` records request id, stage, tool name, status, elapsed time, and summary message

This makes the project easy to connect to a future LLM agent while keeping core EDA logic testable without network calls or model dependencies.

### API and Tool Schema

The repository includes JSON schema files for tool requests and structured outputs:

- `schemas/tool_schema.json`
- `schemas/structured_output.schema.json`

The FastAPI adapter in `api/server.py` exposes:

- `GET /health`
- `GET /schemas/tool`
- `POST /tools/run`

The API layer is intentionally thin: it keeps the C++ engine as the source of truth and provides a clean integration point for frontend, CLI automation, or LLM tool-calling demos.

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

## Added Analysis and Retrieval Engines

### Numerical Methods, Sparse Solver, and Circuit Simulation

The simulation layer adds a small numerical core that mirrors the foundation of circuit simulation tools:

- `SparseMatrix` stores matrix entries in triplet form and supports accumulated stamping
- `LinearSolver` solves sparse-stamped systems through dense Gaussian elimination with partial pivoting
- `NumericalMethods` provides Newton-Raphson root solving for nonlinear analysis workflows
- `CircuitSimulator` performs a simplified DC operating-point solve using nodal analysis

This is intentionally compact, but it demonstrates the key workflow used in SPICE-like tools: stamp devices into a conductance matrix, solve the linear system, and report node voltages.

### Timing Analysis Engine

The timing engine estimates a critical path through the top-level connectivity graph using simple per-cell delay models. It is not a replacement for a production STA engine, but it demonstrates the architecture needed for timing-oriented EDA workflows:

- top-level input arrival initialization
- instance input/output propagation
- critical endpoint reporting
- structured path output

### SPICE Log Analyzer

The SPICE analyzer scans simulator logs and extracts:

- errors
- warnings
- measurement lines
- notable diagnostic lines

This models the post-simulation analysis layer often needed in circuit design automation flows.

### Retrieval System

The retrieval index converts cells, instances, and nets into searchable text records. This gives a future LLM/RAG layer a deterministic way to retrieve relevant design context before answering questions or selecting tools.

### Graph Visualization

The graph exporter emits both:

- DOT text for Graphviz-style visualization
- JSON graph data for frontend rendering

This allows connectivity data to be reused by a browser UI, CLI graph export, or downstream visualization pipeline.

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
- richer STA data model with clocks, constraints, slew, and load
- nonlinear device models for diode/MOS transistor simulation
- transient simulation using backward Euler or trapezoidal integration
- vector embedding backend for retrieval at larger scale
- ID-based storage for better memory locality
- performance benchmarking (parse/query/update latency)
- transaction / rollback support
- configurable validation severity levels
- binary serialization format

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

Built a C++ hierarchical EDA design database and agent-ready tool platform for circuit-style structures including cells, instances, nets, and ports. Implemented netlist parsing, connectivity queries, structural validation, incremental updates, serialization, timing-path estimation, SPICE log analysis, retrieval indexing, planner/tool routing, and structured outputs suitable for CLI/API/frontend integration.

## JD Alignment

This project demonstrates experience relevant to EDA infrastructure and AI-assisted engineering tools:

- modern C++ systems design with explicit ownership and modular boundaries
- parser, in-memory database, query engine, and validation engine implementation
- incremental update flow for mutable design state
- deterministic tool-routing architecture that can sit behind an LLM agent
- structured outputs suitable for automation, APIs, and UI consumption
- timing, simulation-log, and retrieval components that mirror real EDA workflow stages
