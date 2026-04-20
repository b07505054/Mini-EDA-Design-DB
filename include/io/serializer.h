#pragma once

#include "db/database.h"
#include <string>

namespace eda {

class DesignSerializer {
public:
    bool save_to_file(const DesignDatabase& db, const std::string& file_path, std::string& error_message) const;
    bool load_from_file(const std::string& file_path, DesignDatabase& db, std::string& error_message) const;
};

}  // namespace eda