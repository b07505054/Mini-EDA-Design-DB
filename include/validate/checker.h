#pragma once

#include "db/database.h"
#include <string>
#include <vector>

namespace eda {

class DesignChecker {
public:
    explicit DesignChecker(const DesignDatabase& db);

    std::vector<std::string> run_all_checks() const;

private:
    std::vector<std::string> check_instance_master_exists() const;
    std::vector<std::string> check_connection_references() const;
    std::vector<std::string> check_empty_nets() const;

    const DesignDatabase& db_;
};

}  // namespace eda