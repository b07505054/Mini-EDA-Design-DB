#pragma once

#include <string>
#include <vector>

namespace eda {

struct OutputSection {
    std::string name;
    std::vector<std::string> items;
};

struct StructuredOutput {
    bool ok = true;
    std::string tool_name;
    std::string summary;
    std::vector<OutputSection> sections;
};

}  // namespace eda
