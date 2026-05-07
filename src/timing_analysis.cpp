#include "analysis/timing_analysis.h"

#include <algorithm>
#include <limits>
#include <unordered_map>

namespace eda {

namespace {

struct Arrival {
    double time = -std::numeric_limits<double>::infinity();
    std::vector<std::string> path;
};

bool is_known(const Arrival& arrival) {
    return arrival.time > -std::numeric_limits<double>::infinity() / 2.0;
}

}  // namespace

TimingAnalysisEngine::TimingAnalysisEngine(const DesignDatabase& db) : db_(db) {}

void TimingAnalysisEngine::set_cell_delay(const std::string& cell_name, double delay) {
    cell_delays_[cell_name] = delay;
}

double TimingAnalysisEngine::delay_for_cell(const std::string& cell_name) const {
    auto it = cell_delays_.find(cell_name);
    if (it != cell_delays_.end()) {
        return it->second;
    }
    return 1.0;
}

TimingPathSummary TimingAnalysisEngine::estimate_critical_path(const std::string& top_cell_name) const {
    TimingPathSummary summary;
    const Cell* top = db_.get_cell(top_cell_name);
    if (!top) {
        return summary;
    }

    std::unordered_map<std::string, std::string> endpoint_to_net;
    for (const auto& [net_name, net] : top->nets) {
        for (const auto& endpoint : net.connections) {
            endpoint_to_net[endpoint] = net_name;
        }
    }

    std::unordered_map<std::string, Arrival> net_arrivals;
    for (const auto& [port_name, port] : top->ports) {
        if (port.direction == PortDirection::INPUT || port.direction == PortDirection::INOUT) {
            auto net_it = endpoint_to_net.find(port_name);
            if (net_it != endpoint_to_net.end()) {
                net_arrivals[net_it->second] = Arrival{0.0, {top_cell_name + "." + port_name}};
            }
        }
    }

    bool changed = true;
    size_t iterations = 0;
    const size_t max_iterations = top->instances.size() + 1;

    while (changed && iterations < max_iterations) {
        changed = false;
        ++iterations;

        for (const auto& [inst_name, inst] : top->instances) {
            const Cell* master = db_.get_cell(inst.master_cell_name);
            if (!master) {
                continue;
            }

            Arrival best_input;
            bool has_input = false;

            for (const auto& [port_name, port] : master->ports) {
                if (port.direction != PortDirection::INPUT && port.direction != PortDirection::INOUT) {
                    continue;
                }

                auto net_it = endpoint_to_net.find(inst_name + "." + port_name);
                if (net_it == endpoint_to_net.end()) {
                    continue;
                }

                auto arrival_it = net_arrivals.find(net_it->second);
                if (arrival_it == net_arrivals.end() || !is_known(arrival_it->second)) {
                    continue;
                }

                has_input = true;
                if (arrival_it->second.time >= best_input.time) {
                    best_input = arrival_it->second;
                }
            }

            if (!has_input) {
                continue;
            }

            const double output_time = best_input.time + delay_for_cell(master->name);
            for (const auto& [port_name, port] : master->ports) {
                if (port.direction != PortDirection::OUTPUT && port.direction != PortDirection::INOUT) {
                    continue;
                }

                auto net_it = endpoint_to_net.find(inst_name + "." + port_name);
                if (net_it == endpoint_to_net.end()) {
                    continue;
                }

                Arrival next = best_input;
                next.time = output_time;
                next.path.push_back(top_cell_name + "/" + inst_name + "." + port_name);

                auto& current = net_arrivals[net_it->second];
                if (!is_known(current) || next.time > current.time) {
                    current = next;
                    changed = true;
                }
            }
        }
    }

    for (const auto& [port_name, port] : top->ports) {
        if (port.direction != PortDirection::OUTPUT && port.direction != PortDirection::INOUT) {
            continue;
        }

        auto net_it = endpoint_to_net.find(port_name);
        if (net_it == endpoint_to_net.end()) {
            continue;
        }

        auto arrival_it = net_arrivals.find(net_it->second);
        if (arrival_it == net_arrivals.end() || !is_known(arrival_it->second)) {
            continue;
        }

        if (!summary.valid || arrival_it->second.time > summary.arrival) {
            summary.valid = true;
            summary.endpoint = top_cell_name + "." + port_name;
            summary.arrival = arrival_it->second.time;
            summary.path = arrival_it->second.path;
            summary.path.push_back(summary.endpoint);
        }
    }

    return summary;
}

}  // namespace eda
