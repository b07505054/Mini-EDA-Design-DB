#pragma once

#include "db/objects.h"
#include <string>
#include <unordered_map>
#include <vector>

namespace eda {

class DesignDatabase {
public:
    bool remove_net_if_empty(const std::string& cell_name, const std::string& net_name);
    bool add_cell(const std::string& cell_name);
    bool add_port(const std::string& cell_name, const std::string& port_name, PortDirection dir);
    bool add_instance(const std::string& cell_name, const std::string& inst_name, const std::string& master_cell_name);
    bool add_net(const std::string& cell_name, const std::string& net_name);
    bool add_connection(const std::string& cell_name, const std::string& endpoint, const std::string& net_name);

    const Cell* get_cell(const std::string& cell_name) const;
    Cell* get_cell_mutable(const std::string& cell_name);

    const Instance* get_instance(const std::string& cell_name, const std::string& inst_name) const;

    std::vector<std::string> list_cells() const;
    bool has_cell(const std::string& cell_name) const;

    void clear();

    const std::unordered_map<std::string, Cell>& cells() const;

private:
    std::unordered_map<std::string, Cell> cells_;
};

}  // namespace eda