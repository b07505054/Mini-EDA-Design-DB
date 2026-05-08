#pragma once

#include "agent/structured_output.h"
#include "analysis/spice_log_analyzer.h"
#include "analysis/timing_analysis.h"
#include "db/database.h"
#include "query/connectivity_query.h"
#include "retrieval/design_retrieval.h"
#include "trace/workflow_tracer.h"
#include "validate/checker.h"
#include "visualization/graph_exporter.h"
#include <string>
#include <vector>

namespace eda {

enum class ToolIntent {
    Connectivity,
    Validation,
    Timing,
    SpiceLog,
    Retrieval,
    GraphVisualization,
    DatabaseSummary,
    Unknown
};

struct ToolRequest {
    ToolIntent intent = ToolIntent::Unknown;
    std::string top_cell = "TOP";
    std::string object_name;
    std::string payload;
};

class Planner {
public:
    ToolRequest plan(const std::string& user_query) const;
};

class EdaToolRouter {
public:
    explicit EdaToolRouter(const DesignDatabase& db);

    StructuredOutput run(const ToolRequest& request) const;
    StructuredOutput run_traced(const ToolRequest& request, WorkflowTracer& tracer, const std::string& request_id) const;

private:
    StructuredOutput run_connectivity(const ToolRequest& request) const;
    StructuredOutput run_validation() const;
    StructuredOutput run_timing(const ToolRequest& request) const;
    StructuredOutput run_spice_log(const ToolRequest& request) const;
    StructuredOutput run_retrieval(const ToolRequest& request) const;
    StructuredOutput run_graph_visualization(const ToolRequest& request) const;
    StructuredOutput run_database_summary() const;

    const DesignDatabase& db_;
};

}  // namespace eda
