#include "visualization/graph_exporter.h"

#include <sstream>

namespace eda {

GraphExporter::GraphExporter(const DesignDatabase& db) : db_(db) {}

std::string GraphExporter::dot_escape(const std::string& text) {
    std::string out;
    for (char ch : text) {
        if (ch == '"' || ch == '\\') {
            out.push_back('\\');
        }
        out.push_back(ch);
    }
    return out;
}

std::string GraphExporter::json_escape(const std::string& text) {
    std::string out;
    for (char ch : text) {
        switch (ch) {
            case '"':
            case '\\':
                out.push_back('\\');
                out.push_back(ch);
                break;
            case '\n':
                out += "\\n";
                break;
            case '\r':
                out += "\\r";
                break;
            case '\t':
                out += "\\t";
                break;
            default:
                out.push_back(ch);
                break;
        }
    }
    return out;
}

std::string GraphExporter::export_dot(const std::string& top_cell_name) const {
    const Cell* cell = db_.get_cell(top_cell_name);
    std::ostringstream out;
    out << "graph \"" << dot_escape(top_cell_name) << "\" {\n";
    out << "  rankdir=LR;\n";

    if (!cell) {
        out << "}\n";
        return out.str();
    }

    for (const auto& [port_name, port] : cell->ports) {
        out << "  \"" << dot_escape(port_name) << "\" [shape=oval,label=\""
            << dot_escape(port_name + ":" + to_string(port.direction)) << "\"];\n";
    }

    for (const auto& [inst_name, inst] : cell->instances) {
        out << "  \"" << dot_escape(inst_name) << "\" [shape=box,label=\""
            << dot_escape(inst_name + "\\n" + inst.master_cell_name) << "\"];\n";
    }

    for (const auto& [net_name, net] : cell->nets) {
        out << "  \"" << dot_escape(net_name) << "\" [shape=point,label=\""
            << dot_escape(net_name) << "\"];\n";
        for (const auto& endpoint : net.connections) {
            const auto dot_pos = endpoint.find('.');
            const std::string node_name = dot_pos == std::string::npos ? endpoint : endpoint.substr(0, dot_pos);
            out << "  \"" << dot_escape(node_name) << "\" -- \"" << dot_escape(net_name)
                << "\" [label=\"" << dot_escape(endpoint) << "\"];\n";
        }
    }

    out << "}\n";
    return out.str();
}

std::string GraphExporter::export_json(const std::string& top_cell_name) const {
    const Cell* cell = db_.get_cell(top_cell_name);
    std::ostringstream out;
    out << "{";
    out << "\"top_cell\":\"" << json_escape(top_cell_name) << "\",";
    out << "\"nodes\":[";

    bool first = true;
    if (cell) {
        for (const auto& [port_name, port] : cell->ports) {
            if (!first) out << ",";
            first = false;
            out << "{\"id\":\"" << json_escape(port_name) << "\",\"type\":\"port\",\"direction\":\""
                << json_escape(to_string(port.direction)) << "\"}";
        }

        for (const auto& [inst_name, inst] : cell->instances) {
            if (!first) out << ",";
            first = false;
            out << "{\"id\":\"" << json_escape(inst_name) << "\",\"type\":\"instance\",\"master\":\""
                << json_escape(inst.master_cell_name) << "\"}";
        }

        for (const auto& [net_name, _] : cell->nets) {
            if (!first) out << ",";
            first = false;
            out << "{\"id\":\"" << json_escape(net_name) << "\",\"type\":\"net\"}";
        }
    }

    out << "],\"edges\":[";
    first = true;
    if (cell) {
        for (const auto& [net_name, net] : cell->nets) {
            for (const auto& endpoint : net.connections) {
                const auto dot_pos = endpoint.find('.');
                const std::string node_name = dot_pos == std::string::npos ? endpoint : endpoint.substr(0, dot_pos);
                if (!first) out << ",";
                first = false;
                out << "{\"source\":\"" << json_escape(node_name) << "\",\"target\":\""
                    << json_escape(net_name) << "\",\"endpoint\":\"" << json_escape(endpoint) << "\"}";
            }
        }
    }

    out << "]}";
    return out.str();
}

}  // namespace eda
