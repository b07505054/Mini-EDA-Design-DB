#pragma once

#include "db/database.h"
#include <string>

namespace eda {

class IncrementalUpdateEngine {
public:
    explicit IncrementalUpdateEngine(DesignDatabase& db);

    bool create_net(
        const std::string& cell_name,
        const std::string& net_name,
        std::string& error_message
    );

    bool connect(
        const std::string& cell_name,
        const std::string& endpoint,
        const std::string& net_name,
        std::string& error_message
    );

    bool disconnect(
        const std::string& cell_name,
        const std::string& endpoint,
        const std::string& net_name,
        std::string& error_message
    );

    bool move_connection(
        const std::string& cell_name,
        const std::string& endpoint,
        const std::string& from_net,
        const std::string& to_net,
        std::string& error_message
    );

private:
    bool endpoint_exists(
        const std::string& cell_name,
        const std::string& endpoint
    ) const;

    DesignDatabase& db_;
};

}  // namespace eda