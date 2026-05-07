#pragma once

#include "db/database.h"
#include <string>
#include <unordered_map>
#include <vector>

namespace eda {

struct TimingPathSummary {
    bool valid = false;
    std::string endpoint;
    double arrival = 0.0;
    std::vector<std::string> path;
};

class TimingAnalysisEngine {
public:
    explicit TimingAnalysisEngine(const DesignDatabase& db);

    void set_cell_delay(const std::string& cell_name, double delay);
    TimingPathSummary estimate_critical_path(const std::string& top_cell_name) const;

private:
    double delay_for_cell(const std::string& cell_name) const;

    const DesignDatabase& db_;
    std::unordered_map<std::string, double> cell_delays_;
};

}  // namespace eda
