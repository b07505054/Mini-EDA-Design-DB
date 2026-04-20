#pragma once

#include "db/database.h"
#include <string>
#include <vector>

namespace eda {

class ConnectivityQuery {
public:
    explicit ConnectivityQuery(const DesignDatabase& db);

    std::vector<std::string> list_cell_ports(const std::string& cell_name) const;
    std::vector<std::string> list_instances(const std::string& cell_name) const;
    std::vector<std::string> list_nets(const std::string& cell_name) const;
    std::vector<std::string> get_net_connections(const std::string& cell_name, const std::string& net_name) const;

    bool resolve_instance_path(const std::string& path, std::string& resolved_cell_type) const;
    bool resolve_endpoint_path(const std::string& top_cell_name, const std::string& endpoint, std::string& resolved) const;
    std::vector<std::string> list_instance_paths(const std::string& top_cell_name) const;

private:
    void collect_instance_paths_recursive(
        const std::string& current_cell_name,
        const std::string& current_path,
        std::vector<std::string>& out
    ) const;

    const DesignDatabase& db_;
};

}  // namespace eda