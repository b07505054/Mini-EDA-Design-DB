#pragma once

#include "db/database.h"
#include <string>

namespace eda {

class NetlistParser {
public:
    bool parse_file(const std::string& file_path, DesignDatabase& db, std::string& error_message);

private:
    static std::string trim(const std::string& s);
    static std::vector<std::string> split_whitespace(const std::string& s);
    static PortDirection parse_direction(const std::string& token);
};

}  // namespace eda