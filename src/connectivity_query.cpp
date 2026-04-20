#include "query/connectivity_query.h"

#include <sstream>

namespace eda {

static std::vector<std::string> split_by_char(const std::string& s, char delim) {
    std::vector<std::string> out;
    std::stringstream ss(s);
    std::string token;
    while (std::getline(ss, token, delim)) {
        if (!token.empty()) {
            out.push_back(token);
        }
    }
    return out;
}

ConnectivityQuery::ConnectivityQuery(const DesignDatabase& db) : db_(db) {}

std::vector<std::string> ConnectivityQuery::list_cell_ports(const std::string& cell_name) const {
    std::vector<std::string> result;
    const Cell* cell = db_.get_cell(cell_name);
    if (!cell) {
        return result;
    }

    for (const auto& [name, _] : cell->ports) {
        result.push_back(name);
    }
    return result;
}

std::vector<std::string> ConnectivityQuery::list_instances(const std::string& cell_name) const {
    std::vector<std::string> result;
    const Cell* cell = db_.get_cell(cell_name);
    if (!cell) {
        return result;
    }

    for (const auto& [name, _] : cell->instances) {
        result.push_back(name);
    }
    return result;
}

std::vector<std::string> ConnectivityQuery::list_nets(const std::string& cell_name) const {
    std::vector<std::string> result;
    const Cell* cell = db_.get_cell(cell_name);
    if (!cell) {
        return result;
    }

    for (const auto& [name, _] : cell->nets) {
        result.push_back(name);
    }
    return result;
}

std::vector<std::string> ConnectivityQuery::get_net_connections(const std::string& cell_name, const std::string& net_name) const {
    std::vector<std::string> result;
    const Cell* cell = db_.get_cell(cell_name);
    if (!cell) {
        return result;
    }

    auto it = cell->nets.find(net_name);
    if (it == cell->nets.end()) {
        return result;
    }

    return it->second.connections;
}

bool ConnectivityQuery::resolve_instance_path(const std::string& path, std::string& resolved_cell_type) const {
    auto parts = split_by_char(path, '/');
    if (parts.empty()) {
        return false;
    }

    const Cell* current_cell = db_.get_cell(parts[0]);
    if (!current_cell) {
        return false;
    }

    if (parts.size() == 1) {
        resolved_cell_type = current_cell->name;
        return true;
    }

    for (size_t i = 1; i < parts.size(); ++i) {
        auto inst_it = current_cell->instances.find(parts[i]);
        if (inst_it == current_cell->instances.end()) {
            return false;
        }

        const Cell* master = db_.get_cell(inst_it->second.master_cell_name);
        if (!master) {
            return false;
        }

        current_cell = master;
    }

    resolved_cell_type = current_cell->name;
    return true;
}

bool ConnectivityQuery::resolve_endpoint_path(const std::string& top_cell_name, const std::string& endpoint, std::string& resolved) const {
    const Cell* top = db_.get_cell(top_cell_name);
    if (!top) {
        return false;
    }

    auto dot_pos = endpoint.find('.');
    if (dot_pos == std::string::npos) {
        if (top->ports.count(endpoint)) {
            resolved = top_cell_name + "." + endpoint;
            return true;
        }
        return false;
    }

    std::string inst_name = endpoint.substr(0, dot_pos);
    std::string port_name = endpoint.substr(dot_pos + 1);

    auto inst_it = top->instances.find(inst_name);
    if (inst_it == top->instances.end()) {
        return false;
    }

    const Cell* master = db_.get_cell(inst_it->second.master_cell_name);
    if (!master) {
        return false;
    }

    if (!master->ports.count(port_name)) {
        return false;
    }

    resolved = top_cell_name + "/" + inst_name + "." + port_name + " -> " + master->name;
    return true;
}

void ConnectivityQuery::collect_instance_paths_recursive(
    const std::string& current_cell_name,
    const std::string& current_path,
    std::vector<std::string>& out
) const {
    const Cell* cell = db_.get_cell(current_cell_name);
    if (!cell) {
        return;
    }

    for (const auto& [inst_name, inst] : cell->instances) {
        std::string next_path = current_path + "/" + inst_name;
        out.push_back(next_path);
        collect_instance_paths_recursive(inst.master_cell_name, next_path, out);
    }
}

std::vector<std::string> ConnectivityQuery::list_instance_paths(const std::string& top_cell_name) const {
    std::vector<std::string> result;
    const Cell* top = db_.get_cell(top_cell_name);
    if (!top) {
        return result;
    }

    collect_instance_paths_recursive(top->name, top->name, result);
    return result;
}

}  // namespace eda