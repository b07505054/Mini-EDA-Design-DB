#include "agent/tool_router.h"
#include "parser/netlist_parser.h"
#include "query/connectivity_query.h"
#include "simulation/circuit_simulator.h"
#include "simulation/numerical_methods.h"
#include "validate/checker.h"
#include "io/serializer.h"
#include "update/incremental_update.h"
#include <iostream>

using namespace eda;

static void print_vector(const std::string& title, const std::vector<std::string>& items) {
    std::cout << title << ":\n";
    for (const auto& item : items) {
        std::cout << "  - " << item << "\n";
    }
    if (items.empty()) {
        std::cout << "  (none)\n";
    }
    std::cout << "\n";
}

static void print_structured_output(const StructuredOutput& output) {
    std::cout << "\n=== Tool: " << output.tool_name << " ===\n";
    std::cout << output.summary << "\n";
    for (const auto& section : output.sections) {
        print_vector(section.name, section.items);
    }
}

int main(int argc, char** argv) {
    std::string file_path = "examples/sample_design.net";
    if (argc > 1) {
        file_path = argv[1];
    }

    DesignDatabase db;
    NetlistParser parser;
    std::string error;

    if (!parser.parse_file(file_path, db, error)) {
        std::cerr << "Parse failed: " << error << "\n";
        return 1;
    }

    std::cout << "Successfully parsed design file: " << file_path << "\n\n";

    auto cell_names = db.list_cells();
    print_vector("Cells", cell_names);

    ConnectivityQuery query(db);

    for (const auto& cell_name : cell_names) {
        std::cout << "=== Cell: " << cell_name << " ===\n";
        print_vector("Ports", query.list_cell_ports(cell_name));
        print_vector("Instances", query.list_instances(cell_name));
        print_vector("Nets", query.list_nets(cell_name));

        for (const auto& net_name : query.list_nets(cell_name)) {
            print_vector("Connections for net " + net_name, query.get_net_connections(cell_name, net_name));
        }
    }

    print_vector("Hierarchical instance paths from TOP", query.list_instance_paths("TOP"));

    std::string resolved_type;
    if (query.resolve_instance_path("TOP/u1", resolved_type)) {
        std::cout << "Resolved TOP/u1 -> master cell type: " << resolved_type << "\n";
    }

    if (query.resolve_instance_path("TOP/u2", resolved_type)) {
        std::cout << "Resolved TOP/u2 -> master cell type: " << resolved_type << "\n";
    }

    std::string resolved_endpoint;
    if (query.resolve_endpoint_path("TOP", "u2.Y", resolved_endpoint)) {
        std::cout << "Resolved endpoint u2.Y: " << resolved_endpoint << "\n";
    }

    IncrementalUpdateEngine updater(db);
    std::string update_error;

    std::cout << "\n=== Incremental Update Demo ===\n";

    if (updater.create_net("TOP", "n5", update_error)) {
        std::cout << "Created net n5 in TOP\n";
    } else {
        std::cout << "Create net failed: " << update_error << "\n";
    }

    if (updater.move_connection("TOP", "u1.Y", "n2", "n5", update_error)) {
        std::cout << "Moved connection u1.Y from n2 to n5\n";
    } else {
        std::cout << "Move connection failed: " << update_error << "\n";
    }

    if (updater.move_connection("TOP", "u2.A", "n2", "n5", update_error)) {
        std::cout << "Moved connection u2.A from n2 to n5\n";
    } else {
        std::cout << "Move connection failed: " << update_error << "\n";
    }

    print_vector("Connections for net n2 after incremental update", query.get_net_connections("TOP", "n2"));
    print_vector("Connections for net n5 after incremental update", query.get_net_connections("TOP", "n5"));

    print_vector("Nets after cleanup", query.list_nets("TOP"));
    if (db.remove_net_if_empty("TOP", "n2")) {
        std::cout << "Removed empty net n2 after incremental update\n";
    }

    DesignChecker checker(db);
    auto issues = checker.run_all_checks();

    if (issues.empty()) {
        std::cout << "\nValidation: PASS\n";
    } else {
        std::cout << "\nValidation: FOUND ISSUES\n";
        for (const auto& issue : issues) {
            std::cout << "  - " << issue << "\n";
        }
    }

    DesignSerializer serializer;
    std::string ser_error;
    std::string out_path = "examples/roundtrip_output.net";

    if (serializer.save_to_file(db, out_path, ser_error)) {
        std::cout << "\nSerialized design to: " << out_path << "\n";
    } else {
        std::cout << "\nSerialization failed: " << ser_error << "\n";
    }

    DesignDatabase loaded_db;
    if (serializer.load_from_file(out_path, loaded_db, ser_error)) {
        std::cout << "Deserialization succeeded from: " << out_path << "\n";
    } else {
        std::cout << "Deserialization failed: " << ser_error << "\n";
    }

    std::cout << "\n=== Agent / Tool Router Demo ===\n";
    Planner planner;
    EdaToolRouter router(db);

    print_structured_output(router.run(planner.plan("give me a database summary")));
    print_structured_output(router.run(planner.plan("run connectivity on TOP nets")));
    print_structured_output(router.run(planner.plan("estimate critical timing path")));
    print_structured_output(router.run(planner.plan("search RAG context for u2 NAND2 net")));
    print_structured_output(router.run(planner.plan("export graph visualization for TOP")));

    WorkflowTracer tracer;
    print_structured_output(router.run_traced(planner.plan("run validation checks"), tracer, "demo-request-1"));
    std::cout << "\nWorkflow trace:\n";
    for (const auto& event : tracer.events()) {
        std::cout << "  - " << event.request_id << " "
                  << event.stage << " "
                  << event.tool_name << " "
                  << event.status << " "
                  << event.elapsed_ms << "ms "
                  << event.message << "\n";
    }

    ToolRequest spice_request;
    spice_request.intent = ToolIntent::SpiceLog;
    spice_request.payload =
        "Warning: timestep reduced\n"
        ".measure tran delay = 1.25e-09\n"
        "total power = 2.4e-03\n";
    print_structured_output(router.run(spice_request));

    std::cout << "\n=== Numerical Solver / Circuit Simulation Demo ===\n";
    NumericalMethods methods;
    auto root = methods.newton_raphson(
        [](double x) { return x * x - 2.0; },
        [](double x) { return 2.0 * x; },
        1.0
    );
    if (root.converged) {
        std::cout << "Newton-Raphson sqrt(2) estimate: " << root.root
                  << " in " << root.iterations << " iterations\n";
    }

    CircuitSimulator simulator;
    simulator.add_resistor("R1", "n1", "0", 1000.0);
    simulator.add_current_source("I1", "0", "n1", 0.001);
    auto dc = simulator.solve_dc();
    if (dc.converged) {
        std::cout << "DC operating point n1: " << dc.node_voltages["n1"] << " V\n";
    } else {
        std::cout << "DC simulation failed: " << dc.message << "\n";
    }

    return 0;
}
