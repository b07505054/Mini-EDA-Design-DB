#pragma once

#include <string>
#include <vector>

namespace eda {

struct SpiceLogSummary {
    int errors = 0;
    int warnings = 0;
    std::vector<std::string> measurements;
    std::vector<std::string> notable_lines;
};

class SpiceLogAnalyzer {
public:
    SpiceLogSummary analyze_text(const std::string& log_text) const;
    bool analyze_file(const std::string& file_path, SpiceLogSummary& summary, std::string& error_message) const;

private:
    static std::string to_lower(std::string text);
    static std::string trim(const std::string& text);
};

}  // namespace eda
