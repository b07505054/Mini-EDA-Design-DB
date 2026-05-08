#include "agent/tool_router.h"

#include <sstream>

namespace eda {

namespace {

std::string to_lower(std::string text) {
    for (char& ch : text) {
        if (ch >= 'A' && ch <= 'Z') {
            ch = static_cast<char>(ch - 'A' + 'a');
        }
    }
    return text;
}

std::string format_double(double value) {
    std::ostringstream out;
    out.setf(std::ios::fixed);
    out.precision(2);
    out << value;
    return out.str();
}

}  // namespace

ToolRequest Planner::plan(const std::string& user_query) const {
    ToolRequest request;
    request.payload = user_query;

    const std::string lower = to_lower(user_query);
    if (lower.find("graph") != std::string::npos || lower.find("visual") != std::string::npos ||
        lower.find("dot") != std::string::npos) {
        request.intent = ToolIntent::GraphVisualization;
    } else if (lower.find("find") != std::string::npos || lower.find("search") != std::string::npos ||
        lower.find("rag") != std::string::npos || lower.find("explain") != std::string::npos) {
        request.intent = ToolIntent::Retrieval;
    } else if (lower.find("timing") != std::string::npos || lower.find("critical") != std::string::npos) {
        request.intent = ToolIntent::Timing;
    } else if (lower.find("spice") != std::string::npos || lower.find("log") != std::string::npos) {
        request.intent = ToolIntent::SpiceLog;
    } else if (lower.find("validate") != std::string::npos || lower.find("check") != std::string::npos) {
        request.intent = ToolIntent::Validation;
    } else if (lower.find("connect") != std::string::npos || lower.find("net") != std::string::npos) {
        request.intent = ToolIntent::Connectivity;
    } else if (lower.find("summary") != std::string::npos || lower.find("database") != std::string::npos) {
        request.intent = ToolIntent::DatabaseSummary;
    }

    return request;
}

EdaToolRouter::EdaToolRouter(const DesignDatabase& db) : db_(db) {}

StructuredOutput EdaToolRouter::run(const ToolRequest& request) const {
    switch (request.intent) {
        case ToolIntent::Connectivity:
            return run_connectivity(request);
        case ToolIntent::Validation:
            return run_validation();
        case ToolIntent::Timing:
            return run_timing(request);
        case ToolIntent::SpiceLog:
            return run_spice_log(request);
        case ToolIntent::Retrieval:
            return run_retrieval(request);
        case ToolIntent::GraphVisualization:
            return run_graph_visualization(request);
        case ToolIntent::DatabaseSummary:
            return run_database_summary();
        case ToolIntent::Unknown:
        default:
            return StructuredOutput{false, "planner", "No matching EDA tool intent was found.", {}};
    }
}

StructuredOutput EdaToolRouter::run_traced(
    const ToolRequest& request,
    WorkflowTracer& tracer,
    const std::string& request_id
) const {
    ScopedTraceEvent trace(tracer, request_id, "tool_execution", "eda_tool_router");
    auto output = run(request);
    trace.finish(output.ok ? "ok" : "error", output.summary);
    return output;
}

StructuredOutput EdaToolRouter::run_connectivity(const ToolRequest& request) const {
    ConnectivityQuery query(db_);
    StructuredOutput out;
    out.tool_name = "connectivity_query";
    out.summary = "Connectivity query completed for top cell " + request.top_cell + ".";
    out.sections.push_back({"instance_paths", query.list_instance_paths(request.top_cell)});

    const Cell* top = db_.get_cell(request.top_cell);
    if (top) {
        for (const auto& [net_name, _] : top->nets) {
            out.sections.push_back({
                "net:" + net_name,
                query.get_net_connections(request.top_cell, net_name)
            });
        }
    }

    return out;
}

StructuredOutput EdaToolRouter::run_validation() const {
    DesignChecker checker(db_);
    const auto issues = checker.run_all_checks();
    StructuredOutput out;
    out.ok = issues.empty();
    out.tool_name = "rule_validation";
    out.summary = issues.empty() ? "Validation passed." : "Validation found structural issues.";
    out.sections.push_back({"issues", issues});
    return out;
}

StructuredOutput EdaToolRouter::run_timing(const ToolRequest& request) const {
    TimingAnalysisEngine timing(db_);
    const auto critical = timing.estimate_critical_path(request.top_cell);

    StructuredOutput out;
    out.ok = critical.valid;
    out.tool_name = "timing_analysis";
    if (!critical.valid) {
        out.summary = "No timing path could be estimated for top cell " + request.top_cell + ".";
        return out;
    }

    out.summary = "Estimated critical path ends at " + critical.endpoint +
                  " with arrival " + format_double(critical.arrival) + " delay units.";
    out.sections.push_back({"critical_path", critical.path});
    return out;
}

StructuredOutput EdaToolRouter::run_spice_log(const ToolRequest& request) const {
    SpiceLogAnalyzer analyzer;
    const auto summary = analyzer.analyze_text(request.payload);

    StructuredOutput out;
    out.ok = summary.errors == 0;
    out.tool_name = "spice_log_analyzer";
    out.summary = "SPICE log analysis found " + std::to_string(summary.errors) + " errors and " +
                  std::to_string(summary.warnings) + " warnings.";
    out.sections.push_back({"measurements", summary.measurements});
    out.sections.push_back({"notable_lines", summary.notable_lines});
    return out;
}

StructuredOutput EdaToolRouter::run_retrieval(const ToolRequest& request) const {
    DesignRetrievalIndex index;
    index.build_from_database(db_);
    const auto results = index.search(request.payload, 5);

    StructuredOutput out;
    out.ok = !results.empty();
    out.tool_name = "design_retrieval";
    out.summary = results.empty() ? "No relevant design context was found." : "Retrieved relevant design context.";

    std::vector<std::string> items;
    for (const auto& result : results) {
        items.push_back(result.id + " [score=" + std::to_string(result.score) + "] " + result.text);
    }
    out.sections.push_back({"matches", items});
    return out;
}

StructuredOutput EdaToolRouter::run_graph_visualization(const ToolRequest& request) const {
    GraphExporter exporter(db_);
    StructuredOutput out;
    out.tool_name = "graph_visualization";
    out.summary = "Graph visualization exported for top cell " + request.top_cell + ".";
    out.sections.push_back({"dot", {exporter.export_dot(request.top_cell)}});
    out.sections.push_back({"json_graph", {exporter.export_json(request.top_cell)}});
    return out;
}

StructuredOutput EdaToolRouter::run_database_summary() const {
    StructuredOutput out;
    out.tool_name = "design_database";
    out.summary = "Design database summary generated.";

    std::vector<std::string> cells;
    for (const auto& [cell_name, cell] : db_.cells()) {
        cells.push_back(
            cell_name + ": ports=" + std::to_string(cell.ports.size()) +
            ", instances=" + std::to_string(cell.instances.size()) +
            ", nets=" + std::to_string(cell.nets.size())
        );
    }
    out.sections.push_back({"cells", cells});
    return out;
}

}  // namespace eda
