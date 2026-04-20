#include "db/database.h"

namespace eda {

bool DesignDatabase::add_cell(const std::string& cell_name) {
    if (cells_.count(cell_name)) {
        return false;
    }

    Cell cell;
    cell.name = cell_name;
    cells_[cell_name] = std::move(cell);
    return true;
}

bool DesignDatabase::add_port(const std::string& cell_name, const std::string& port_name, PortDirection dir) {
    Cell* cell = get_cell_mutable(cell_name);
    if (!cell || cell->ports.count(port_name)) {
        return false;
    }

    cell->ports[port_name] = Port{port_name, dir};
    return true;
}

bool DesignDatabase::add_instance(const std::string& cell_name, const std::string& inst_name, const std::string& master_cell_name) {
    Cell* cell = get_cell_mutable(cell_name);
    if (!cell || cell->instances.count(inst_name)) {
        return false;
    }

    cell->instances[inst_name] = Instance{inst_name, master_cell_name};
    return true;
}

bool DesignDatabase::add_net(const std::string& cell_name, const std::string& net_name) {
    Cell* cell = get_cell_mutable(cell_name);
    if (!cell || cell->nets.count(net_name)) {
        return false;
    }

    cell->nets[net_name] = Net{net_name, {}};
    return true;
}

bool DesignDatabase::add_connection(const std::string& cell_name, const std::string& endpoint, const std::string& net_name) {
    Cell* cell = get_cell_mutable(cell_name);
    if (!cell) {
        return false;
    }

    auto it = cell->nets.find(net_name);
    if (it == cell->nets.end()) {
        return false;
    }

    it->second.connections.push_back(endpoint);
    return true;
}

const Cell* DesignDatabase::get_cell(const std::string& cell_name) const {
    auto it = cells_.find(cell_name);
    if (it == cells_.end()) {
        return nullptr;
    }
    return &it->second;
}

Cell* DesignDatabase::get_cell_mutable(const std::string& cell_name) {
    auto it = cells_.find(cell_name);
    if (it == cells_.end()) {
        return nullptr;
    }
    return &it->second;
}

const Instance* DesignDatabase::get_instance(const std::string& cell_name, const std::string& inst_name) const {
    const Cell* cell = get_cell(cell_name);
    if (!cell) return nullptr;

    auto it = cell->instances.find(inst_name);
    if (it == cell->instances.end()) {
        return nullptr;
    }
    return &it->second;
}

std::vector<std::string> DesignDatabase::list_cells() const {
    std::vector<std::string> result;
    result.reserve(cells_.size());
    for (const auto& [name, _] : cells_) {
        result.push_back(name);
    }
    return result;
}

bool DesignDatabase::has_cell(const std::string& cell_name) const {
    return cells_.count(cell_name) > 0;
}

void DesignDatabase::clear() {
    cells_.clear();
}

const std::unordered_map<std::string, Cell>& DesignDatabase::cells() const {
    return cells_;
}
bool DesignDatabase::remove_net_if_empty(const std::string& cell_name, const std::string& net_name) {
    Cell* cell = get_cell_mutable(cell_name);
    if (!cell) {
        return false;
    }

    auto it = cell->nets.find(net_name);
    if (it == cell->nets.end()) {
        return false;
    }

    if (!it->second.connections.empty()) {
        return false;
    }

    cell->nets.erase(it);
    return true;
}
}  // namespace eda