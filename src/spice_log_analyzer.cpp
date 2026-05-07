#include "analysis/spice_log_analyzer.h"

#include <fstream>
#include <sstream>

namespace eda {

std::string SpiceLogAnalyzer::to_lower(std::string text) {
    for (char& ch : text) {
        if (ch >= 'A' && ch <= 'Z') {
            ch = static_cast<char>(ch - 'A' + 'a');
        }
    }
    return text;
}

std::string SpiceLogAnalyzer::trim(const std::string& text) {
    const size_t first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return "";
    }
    const size_t last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

SpiceLogSummary SpiceLogAnalyzer::analyze_text(const std::string& log_text) const {
    SpiceLogSummary summary;
    std::istringstream input(log_text);
    std::string line;

    while (std::getline(input, line)) {
        const std::string clean = trim(line);
        if (clean.empty()) {
            continue;
        }

        const std::string lower = to_lower(clean);
        if (lower.find("error") != std::string::npos || lower.find("failed") != std::string::npos) {
            ++summary.errors;
            summary.notable_lines.push_back(clean);
        } else if (lower.find("warning") != std::string::npos) {
            ++summary.warnings;
            summary.notable_lines.push_back(clean);
        }

        if (lower.find(".measure") != std::string::npos ||
            lower.find("measure") != std::string::npos ||
            lower.find("delay") != std::string::npos ||
            lower.find("power") != std::string::npos) {
            summary.measurements.push_back(clean);
        }
    }

    return summary;
}

bool SpiceLogAnalyzer::analyze_file(
    const std::string& file_path,
    SpiceLogSummary& summary,
    std::string& error_message
) const {
    std::ifstream fin(file_path);
    if (!fin) {
        error_message = "Failed to open SPICE log: " + file_path;
        return false;
    }

    std::ostringstream buffer;
    buffer << fin.rdbuf();
    summary = analyze_text(buffer.str());
    return true;
}

}  // namespace eda
