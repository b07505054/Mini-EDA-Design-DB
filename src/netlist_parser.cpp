#include "parser/netlist_parser.h"

#include <fstream>
#include <sstream>

namespace eda {

std::string NetlistParser::trim(const std::string& s) {
    const size_t first = s.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return "";
    }
    const size_t last = s.find_last_not_of(" \t\r\n");
    return s.substr(first, last - first + 1);
}

std::vector<std::string> NetlistParser::split_whitespace(const std::string& s) {
    std::istringstream iss(s);
    std::vector<std::string> tokens;
    std::string token;
    while (iss >> token) {
        tokens.push_back(token);
    }
    return tokens;
}

PortDirection NetlistParser::parse_direction(const std::string& token) {
    if (token == "INPUT") return PortDirection::INPUT;
    if (token == "OUTPUT") return PortDirection::OUTPUT;
    if (token == "INOUT") return PortDirection::INOUT;
    return PortDirection::UNKNOWN;
}

bool NetlistParser::parse_file(const std::string& file_path, DesignDatabase& db, std::string& error_message) {
    std::ifstream fin(file_path);
    if (!fin) {
        error_message = "Failed to open file: " + file_path;
        return false;
    }

    std::string current_cell;
    std::string line;
    int line_no = 0;

    while (std::getline(fin, line)) {
        ++line_no;
        line = trim(line);

        if (line.empty() || line[0] == '#') {
            continue;
        }

        auto tokens = split_whitespace(line);
        if (tokens.empty()) {
            continue;
        }

        if (tokens[0] == "cell") {
            if (tokens.size() != 2) {
                error_message = "Invalid cell declaration at line " + std::to_string(line_no);
                return false;
            }
            current_cell = tokens[1];
            if (!db.add_cell(current_cell)) {
                error_message = "Duplicate cell: " + current_cell + " at line " + std::to_string(line_no);
                return false;
            }
        } else if (tokens[0] == "endcell") {
            current_cell.clear();
        } else {
            if (current_cell.empty()) {
                error_message = "Statement outside of cell block at line " + std::to_string(line_no);
                return false;
            }

            if (tokens[0] == "port") {
                if (tokens.size() != 3) {
                    error_message = "Invalid port declaration at line " + std::to_string(line_no);
                    return false;
                }
                PortDirection dir = parse_direction(tokens[2]);
                if (dir == PortDirection::UNKNOWN || !db.add_port(current_cell, tokens[1], dir)) {
                    error_message = "Invalid or duplicate port at line " + std::to_string(line_no);
                    return false;
                }
            } else if (tokens[0] == "inst") {
                if (tokens.size() != 3) {
                    error_message = "Invalid instance declaration at line " + std::to_string(line_no);
                    return false;
                }
                if (!db.add_instance(current_cell, tokens[1], tokens[2])) {
                    error_message = "Duplicate instance at line " + std::to_string(line_no);
                    return false;
                }
            } else if (tokens[0] == "net") {
                if (tokens.size() != 2) {
                    error_message = "Invalid net declaration at line " + std::to_string(line_no);
                    return false;
                }
                if (!db.add_net(current_cell, tokens[1])) {
                    error_message = "Duplicate net at line " + std::to_string(line_no);
                    return false;
                }
            } else if (tokens[0] == "connect") {
                if (tokens.size() != 3) {
                    error_message = "Invalid connect statement at line " + std::to_string(line_no);
                    return false;
                }
                if (!db.add_connection(current_cell, tokens[1], tokens[2])) {
                    error_message = "Invalid connect statement or unknown net at line " + std::to_string(line_no);
                    return false;
                }
            } else {
                error_message = "Unknown statement at line " + std::to_string(line_no) + ": " + tokens[0];
                return false;
            }
        }
    }

    return true;
}

}  // namespace eda