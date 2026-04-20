#pragma once

#include <string>
#include <vector>
#include <unordered_map>

namespace eda {

enum class PortDirection {
    INPUT,
    OUTPUT,
    INOUT,
    UNKNOWN
};

inline std::string to_string(PortDirection dir) {
    switch (dir) {
        case PortDirection::INPUT: return "INPUT";
        case PortDirection::OUTPUT: return "OUTPUT";
        case PortDirection::INOUT: return "INOUT";
        default: return "UNKNOWN";
    }
}

struct Port {
    std::string name;
    PortDirection direction = PortDirection::UNKNOWN;
};

struct Instance {
    std::string name;
    std::string master_cell_name;
};

struct Net {
    std::string name;
    std::vector<std::string> connections;
};

struct Cell {
    std::string name;
    std::unordered_map<std::string, Port> ports;
    std::unordered_map<std::string, Instance> instances;
    std::unordered_map<std::string, Net> nets;
};

}  // namespace eda