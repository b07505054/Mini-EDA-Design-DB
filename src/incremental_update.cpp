#include "update/incremental_update.h"

#include <algorithm>

namespace eda {

IncrementalUpdateEngine::IncrementalUpdateEngine(DesignDatabase& db) : db_(db) {}

bool IncrementalUpdateEngine::endpoint_exists(
    const std::string& cell_name,
    const std::string& endpoint
) const {
    const Cell* cell = db_.get_cell(cell_name);
    if (!cell) {
        return false;
    }

    auto dot_pos = endpoint.find('.');
    if (dot_pos == std::string::npos) {
        return cell->ports.count(endpoint) > 0;
    }

    std::string inst_name = endpoint.substr(0, dot_pos);
    std::string port_name = endpoint.substr(dot_pos + 1);

    auto inst_it = cell->instances.find(inst_name);
    if (inst_it == cell->instances.end()) {
        return false;
    }

    const Cell* master = db_.get_cell(inst_it->second.master_cell_name);
    if (!master) {
        return false;
    }

    return master->ports.count(port_name) > 0;
}

bool IncrementalUpdateEngine::create_net(
    const std::string& cell_name,
    const std::string& net_name,
    std::string& error_message
) {
    const Cell* cell = db_.get_cell(cell_name);
    if (!cell) {
        error_message = "Cell not found: " + cell_name;
        return false;
    }

    if (cell->nets.count(net_name)) {
        error_message = "Net already exists: " + net_name;
        return false;
    }

    if (!db_.add_net(cell_name, net_name)) {
        error_message = "Failed to create net: " + net_name;
        return false;
    }

    return true;
}

bool IncrementalUpdateEngine::connect(
    const std::string& cell_name,
    const std::string& endpoint,
    const std::string& net_name,
    std::string& error_message
) {
    Cell* cell = db_.get_cell_mutable(cell_name);
    if (!cell) {
        error_message = "Cell not found: " + cell_name;
        return false;
    }

    auto net_it = cell->nets.find(net_name);
    if (net_it == cell->nets.end()) {
        error_message = "Net not found: " + net_name;
        return false;
    }

    if (!endpoint_exists(cell_name, endpoint)) {
        error_message = "Invalid endpoint: " + endpoint;
        return false;
    }

    const auto& connections = net_it->second.connections;
    if (std::find(connections.begin(), connections.end(), endpoint) != connections.end()) {
        error_message = "Endpoint already connected to net: " + endpoint + " -> " + net_name;
        return false;
    }

    net_it->second.connections.push_back(endpoint);
    return true;
}

bool IncrementalUpdateEngine::disconnect(
    const std::string& cell_name,
    const std::string& endpoint,
    const std::string& net_name,
    std::string& error_message
) {
    Cell* cell = db_.get_cell_mutable(cell_name);
    if (!cell) {
        error_message = "Cell not found: " + cell_name;
        return false;
    }

    auto net_it = cell->nets.find(net_name);
    if (net_it == cell->nets.end()) {
        error_message = "Net not found: " + net_name;
        return false;
    }

    auto& connections = net_it->second.connections;
    auto it = std::find(connections.begin(), connections.end(), endpoint);
    if (it == connections.end()) {
        error_message = "Endpoint not connected to net: " + endpoint + " -> " + net_name;
        return false;
    }

    connections.erase(it);
    return true;
}

bool IncrementalUpdateEngine::move_connection(
    const std::string& cell_name,
    const std::string& endpoint,
    const std::string& from_net,
    const std::string& to_net,
    std::string& error_message
) {
    if (from_net == to_net) {
        error_message = "Source and destination net are identical.";
        return false;
    }

    if (!disconnect(cell_name, endpoint, from_net, error_message)) {
        return false;
    }

    std::string connect_error;
    if (!connect(cell_name, endpoint, to_net, connect_error)) {
        std::string rollback_error;
        disconnect(cell_name, endpoint, to_net, rollback_error); // no-op if not added
        db_.add_connection(cell_name, endpoint, from_net);
        error_message = "Move failed: " + connect_error;
        return false;
    }

    return true;
}

}  // namespace eda