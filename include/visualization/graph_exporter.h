#pragma once

#include "db/database.h"
#include <string>

namespace eda {

class GraphExporter {
public:
    explicit GraphExporter(const DesignDatabase& db);

    std::string export_dot(const std::string& top_cell_name) const;
    std::string export_json(const std::string& top_cell_name) const;

private:
    static std::string json_escape(const std::string& text);
    static std::string dot_escape(const std::string& text);

    const DesignDatabase& db_;
};

}  // namespace eda
