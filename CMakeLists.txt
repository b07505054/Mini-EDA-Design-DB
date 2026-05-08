cmake_minimum_required(VERSION 3.16)
project(mini_eda_design_db LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include_directories(include)

set(PROJECT_SOURCES
    src/database.cpp
    src/netlist_parser.cpp
    src/connectivity_query.cpp
    src/checker.cpp
    src/serializer.cpp
    src/incremental_update.cpp
    src/timing_analysis.cpp
    src/spice_log_analyzer.cpp
    src/design_retrieval.cpp
    src/tool_router.cpp
    src/workflow_tracer.cpp
    src/graph_exporter.cpp
    src/sparse_matrix.cpp
    src/linear_solver.cpp
    src/numerical_methods.cpp
    src/circuit_simulator.cpp
)

add_executable(mini_eda_design_db
    src/main.cpp
    ${PROJECT_SOURCES}
)

add_executable(eda_tests
    tests/test_main.cpp
    ${PROJECT_SOURCES}
)
