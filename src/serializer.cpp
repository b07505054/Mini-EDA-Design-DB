#include "io/serializer.h"
#include "parser/netlist_parser.h"

#include <fstream>

namespace eda {

bool DesignSerializer::save_to_file(const DesignDatabase& db, const std::string& file_path, std::string& error_message) const {
    std::ofstream fout(file_path);
    if (!fout) {
        error_message = "Failed to open file for writing: " + file_path;
        return false;
    }

    for (const auto& [cell_name, cell] : db.cells()) {
        fout << "cell " << cell_name << "\n";

        for (const auto& [port_name, port] : cell.ports) {
            fout << "  port " << port_name << " " << to_string(port.direction) << "\n";
        }

        for (const auto& [inst_name, inst] : cell.instances) {
            fout << "  inst " << inst_name << " " << inst.master_cell_name << "\n";
        }

        for (const auto& [net_name, net] : cell.nets) {
            fout << "  net " << net_name << "\n";
        }

        for (const auto& [net_name, net] : cell.nets) {
            for (const auto& endpoint : net.connections) {
                fout << "  connect " << endpoint << " " << net_name << "\n";
            }
        }

        fout << "endcell\n\n";
    }

    return true;
}

bool DesignSerializer::load_from_file(const std::string& file_path, DesignDatabase& db, std::string& error_message) const {
    db.clear();
    NetlistParser parser;
    return parser.parse_file(file_path, db, error_message);
}

}  // namespace eda