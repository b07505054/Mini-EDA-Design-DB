#include "simulation/circuit_simulator.h"

#include "simulation/sparse_matrix.h"
#include <algorithm>
#include <unordered_map>

namespace eda {

namespace {

bool is_ground(const std::string& node) {
    return node == "0" || node == "GND" || node == "gnd";
}

void add_node_if_unknown(std::vector<std::string>& nodes, const std::string& node) {
    if (is_ground(node)) {
        return;
    }
    if (std::find(nodes.begin(), nodes.end(), node) == nodes.end()) {
        nodes.push_back(node);
    }
}

}  // namespace

void CircuitSimulator::add_resistor(
    const std::string& name,
    const std::string& positive_node,
    const std::string& negative_node,
    double resistance_ohms
) {
    resistors_.push_back(Resistor{name, positive_node, negative_node, resistance_ohms});
}

void CircuitSimulator::add_current_source(
    const std::string& name,
    const std::string& positive_node,
    const std::string& negative_node,
    double current_amps
) {
    current_sources_.push_back(CurrentSource{name, positive_node, negative_node, current_amps});
}

std::vector<std::string> CircuitSimulator::collect_unknown_nodes() const {
    std::vector<std::string> nodes;
    for (const auto& resistor : resistors_) {
        add_node_if_unknown(nodes, resistor.positive_node);
        add_node_if_unknown(nodes, resistor.negative_node);
    }
    for (const auto& source : current_sources_) {
        add_node_if_unknown(nodes, source.positive_node);
        add_node_if_unknown(nodes, source.negative_node);
    }
    return nodes;
}

DcSimulationResult CircuitSimulator::solve_dc() const {
    DcSimulationResult result;
    const auto nodes = collect_unknown_nodes();
    if (nodes.empty()) {
        result.converged = true;
        result.message = "No unknown node voltages.";
        return result;
    }

    std::unordered_map<std::string, size_t> node_index;
    for (size_t i = 0; i < nodes.size(); ++i) {
        node_index[nodes[i]] = i;
    }

    SparseMatrix conductance(nodes.size(), nodes.size());
    std::vector<double> rhs(nodes.size(), 0.0);

    for (const auto& resistor : resistors_) {
        if (resistor.resistance_ohms <= 0.0) {
            result.message = "Invalid resistor value: " + resistor.name;
            return result;
        }

        const double g = 1.0 / resistor.resistance_ohms;
        const bool p_ground = is_ground(resistor.positive_node);
        const bool n_ground = is_ground(resistor.negative_node);

        if (!p_ground) {
            const size_t p = node_index[resistor.positive_node];
            conductance.add(p, p, g);
        }
        if (!n_ground) {
            const size_t n = node_index[resistor.negative_node];
            conductance.add(n, n, g);
        }
        if (!p_ground && !n_ground) {
            const size_t p = node_index[resistor.positive_node];
            const size_t n = node_index[resistor.negative_node];
            conductance.add(p, n, -g);
            conductance.add(n, p, -g);
        }
    }

    for (const auto& source : current_sources_) {
        if (!is_ground(source.positive_node)) {
            rhs[node_index[source.positive_node]] -= source.current_amps;
        }
        if (!is_ground(source.negative_node)) {
            rhs[node_index[source.negative_node]] += source.current_amps;
        }
    }

    LinearSolver solver;
    const auto solved = solver.solve_gaussian(conductance, rhs);
    result.converged = solved.converged;
    result.message = solved.message;
    if (!solved.converged) {
        return result;
    }

    for (size_t i = 0; i < nodes.size(); ++i) {
        result.node_voltages[nodes[i]] = solved.solution[i];
    }
    result.node_voltages["0"] = 0.0;
    return result;
}

}  // namespace eda
