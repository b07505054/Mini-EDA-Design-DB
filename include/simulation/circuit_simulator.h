#pragma once

#include "simulation/linear_solver.h"
#include <string>
#include <unordered_map>
#include <vector>

namespace eda {

struct Resistor {
    std::string name;
    std::string positive_node;
    std::string negative_node;
    double resistance_ohms = 0.0;
};

struct CurrentSource {
    std::string name;
    std::string positive_node;
    std::string negative_node;
    double current_amps = 0.0;
};

struct DcSimulationResult {
    bool converged = false;
    std::unordered_map<std::string, double> node_voltages;
    std::string message;
};

class CircuitSimulator {
public:
    void add_resistor(const std::string& name, const std::string& positive_node, const std::string& negative_node, double resistance_ohms);
    void add_current_source(const std::string& name, const std::string& positive_node, const std::string& negative_node, double current_amps);

    DcSimulationResult solve_dc() const;

private:
    std::vector<std::string> collect_unknown_nodes() const;

    std::vector<Resistor> resistors_;
    std::vector<CurrentSource> current_sources_;
};

}  // namespace eda
