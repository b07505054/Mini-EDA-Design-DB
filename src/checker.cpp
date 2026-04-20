#include "validate/checker.h"

namespace eda {

DesignChecker::DesignChecker(const DesignDatabase& db) : db_(db) {}

std::vector<std::string> DesignChecker::run_all_checks() const {
    std::vector<std::string> issues;

    auto a = check_instance_master_exists();
    auto b = check_connection_references();
    auto c = check_empty_nets();

    issues.insert(issues.end(), a.begin(), a.end());
    issues.insert(issues.end(), b.begin(), b.end());
    issues.insert(issues.end(), c.begin(), c.end());

    return issues;
}

std::vector<std::string> DesignChecker::check_instance_master_exists() const {
    std::vector<std::string> issues;

    for (const auto& cell_name : db_.list_cells()) {
        const Cell* cell = db_.get_cell(cell_name);
        if (!cell) continue;

        for (const auto& [inst_name, inst] : cell->instances) {
            if (!db_.has_cell(inst.master_cell_name)) {
                issues.push_back(
                    "Cell '" + cell_name + "' instance '" + inst_name +
                    "' references missing master cell '" + inst.master_cell_name + "'."
                );
            }
        }
    }

    return issues;
}

std::vector<std::string> DesignChecker::check_connection_references() const {
    std::vector<std::string> issues;

    for (const auto& cell_name : db_.list_cells()) {
        const Cell* cell = db_.get_cell(cell_name);
        if (!cell) continue;

        for (const auto& [net_name, net] : cell->nets) {
            for (const auto& endpoint : net.connections) {
                auto dot_pos = endpoint.find('.');
                if (dot_pos == std::string::npos) {
                    if (!cell->ports.count(endpoint) && !cell->nets.count(endpoint)) {
                        issues.push_back(
                            "Cell '" + cell_name + "', net '" + net_name +
                            "' references unknown top-level endpoint '" + endpoint + "'."
                        );
                    }
                } else {
                    std::string inst_name = endpoint.substr(0, dot_pos);
                    std::string port_name = endpoint.substr(dot_pos + 1);

                    auto inst_it = cell->instances.find(inst_name);
                    if (inst_it == cell->instances.end()) {
                        issues.push_back(
                            "Cell '" + cell_name + "', net '" + net_name +
                            "' references unknown instance '" + inst_name + "'."
                        );
                        continue;
                    }

                    const Cell* master = db_.get_cell(inst_it->second.master_cell_name);
                    if (!master) {
                        continue;
                    }

                    if (!master->ports.count(port_name)) {
                        issues.push_back(
                            "Cell '" + cell_name + "', net '" + net_name +
                            "' references unknown port '" + port_name +
                            "' on instance '" + inst_name + "'."
                        );
                    }
                }
            }
        }
    }

    return issues;
}

std::vector<std::string> DesignChecker::check_empty_nets() const {
    std::vector<std::string> issues;

    for (const auto& cell_name : db_.list_cells()) {
        const Cell* cell = db_.get_cell(cell_name);
        if (!cell) continue;

        for (const auto& [net_name, net] : cell->nets) {
            if (net.connections.empty()) {
                issues.push_back(
                    "Cell '" + cell_name + "' has empty net '" + net_name + "'."
                );
            }
        }
    }

    return issues;
}

}  // namespace eda