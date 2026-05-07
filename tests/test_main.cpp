#include "agent/tool_router.h"
#include "analysis/spice_log_analyzer.h"
#include "analysis/timing_analysis.h"
#include "parser/netlist_parser.h"
#include "retrieval/design_retrieval.h"
#include "validate/checker.h"
#include "query/connectivity_query.h"
#include "io/serializer.h"
#include "update/incremental_update.h"
#include <cassert>
#include <fstream>
#include <iostream>

using namespace eda;

static void write_file(const std::string& path, const std::string& content) {
    std::ofstream fout(path);
    fout << content;
}

static void test_parser_success() {
    const std::string path = "test_parser_success.net";
    write_file(path,
R"(cell INV
  port A INPUT
  port Y OUTPUT
endcell
)");

    DesignDatabase db;
    NetlistParser parser;
    std::string err;
    bool ok = parser.parse_file(path, db, err);

    assert(ok);
    assert(db.has_cell("INV"));
    const Cell* inv = db.get_cell("INV");
    assert(inv != nullptr);
    assert(inv->ports.count("A"));
    assert(inv->ports.count("Y"));
}

static void test_missing_master_cell() {
    const std::string path = "test_missing_master.net";
    write_file(path,
R"(cell TOP
  port IN INPUT
  inst u1 MISSING
  net n1
  connect IN n1
endcell
)");

    DesignDatabase db;
    NetlistParser parser;
    std::string err;
    bool ok = parser.parse_file(path, db, err);
    assert(ok);

    DesignChecker checker(db);
    auto issues = checker.run_all_checks();

    bool found = false;
    for (const auto& issue : issues) {
        if (issue.find("missing master cell") != std::string::npos) {
            found = true;
            break;
        }
    }
    assert(found);
}

static void test_invalid_connection() {
    const std::string path = "test_invalid_connection.net";
    write_file(path,
R"(cell INV
  port A INPUT
  port Y OUTPUT
endcell

cell TOP
  port IN INPUT
  inst u1 INV
  net n1
  connect u1.BAD n1
endcell
)");

    DesignDatabase db;
    NetlistParser parser;
    std::string err;
    bool ok = parser.parse_file(path, db, err);
    assert(ok);

    DesignChecker checker(db);
    auto issues = checker.run_all_checks();

    bool found = false;
    for (const auto& issue : issues) {
        if (issue.find("unknown port") != std::string::npos) {
            found = true;
            break;
        }
    }
    assert(found);
}

static void test_empty_net() {
    const std::string path = "test_empty_net.net";
    write_file(path,
R"(cell TOP
  port IN INPUT
  net n1
endcell
)");

    DesignDatabase db;
    NetlistParser parser;
    std::string err;
    bool ok = parser.parse_file(path, db, err);
    assert(ok);

    DesignChecker checker(db);
    auto issues = checker.run_all_checks();

    bool found = false;
    for (const auto& issue : issues) {
        if (issue.find("empty net") != std::string::npos) {
            found = true;
            break;
        }
    }
    assert(found);
}

static void test_hierarchical_query() {
    const std::string path = "test_hier_query.net";
    write_file(path,
R"(cell INV
  port A INPUT
  port Y OUTPUT
endcell

cell TOP
  port IN INPUT
  port OUT OUTPUT
  inst u1 INV
  net n1
  connect IN n1
  connect u1.A n1
endcell
)");

    DesignDatabase db;
    NetlistParser parser;
    std::string err;
    bool ok = parser.parse_file(path, db, err);
    assert(ok);

    ConnectivityQuery query(db);

    std::string resolved_type;
    assert(query.resolve_instance_path("TOP/u1", resolved_type));
    assert(resolved_type == "INV");

    std::string resolved_endpoint;
    assert(query.resolve_endpoint_path("TOP", "u1.A", resolved_endpoint));
}

static void test_serialization_roundtrip() {
    const std::string in_path = "test_roundtrip_input.net";
    const std::string out_path = "test_roundtrip_output.net";

    write_file(in_path,
R"(cell INV
  port A INPUT
  port Y OUTPUT
endcell

cell TOP
  port IN INPUT
  port OUT OUTPUT
  inst u1 INV
  net n1
  net n2
  connect IN n1
  connect u1.A n1
  connect u1.Y n2
  connect OUT n2
endcell
)");

    DesignDatabase db;
    NetlistParser parser;
    std::string err;
    assert(parser.parse_file(in_path, db, err));

    DesignSerializer serializer;
    assert(serializer.save_to_file(db, out_path, err));

    DesignDatabase loaded;
    assert(serializer.load_from_file(out_path, loaded, err));

    assert(loaded.has_cell("TOP"));
    const Cell* top = loaded.get_cell("TOP");
    assert(top != nullptr);
    assert(top->instances.count("u1"));
    assert(top->nets.count("n1"));
    assert(top->nets.count("n2"));
}
static void test_incremental_move_connection() {
    const std::string path = "test_incremental_update.net";
    write_file(path,
R"(cell INV
  port A INPUT
  port Y OUTPUT
endcell

cell NAND2
  port A INPUT
  port B INPUT
  port Y OUTPUT
endcell

cell TOP
  port IN1 INPUT
  port IN2 INPUT
  port OUT OUTPUT
  inst u1 INV
  inst u2 NAND2
  net n1
  net n2
  net n3
  net n4
  connect IN1 n1
  connect u1.A n1
  connect u1.Y n2
  connect u2.A n2
  connect IN2 n3
  connect u2.B n3
  connect u2.Y n4
  connect OUT n4
endcell
)");

    DesignDatabase db;
    NetlistParser parser;
    std::string err;
    assert(parser.parse_file(path, db, err));

    IncrementalUpdateEngine updater(db);

    assert(updater.create_net("TOP", "n5", err));
    assert(updater.move_connection("TOP", "u1.Y", "n2", "n5", err));
    assert(updater.move_connection("TOP", "u2.A", "n2", "n5", err));

    ConnectivityQuery query(db);
    auto n2_conns = query.get_net_connections("TOP", "n2");
    auto n5_conns = query.get_net_connections("TOP", "n5");

    assert(n2_conns.empty());
    assert(n5_conns.size() == 2);
}

static DesignDatabase build_sample_db() {
    const std::string path = "test_agent_architecture.net";
    write_file(path,
R"(cell INV
  port A INPUT
  port Y OUTPUT
endcell

cell NAND2
  port A INPUT
  port B INPUT
  port Y OUTPUT
endcell

cell TOP
  port IN1 INPUT
  port IN2 INPUT
  port OUT OUTPUT
  inst u1 INV
  inst u2 NAND2
  net n1
  net n2
  net n3
  net n4
  connect IN1 n1
  connect u1.A n1
  connect u1.Y n2
  connect u2.A n2
  connect IN2 n3
  connect u2.B n3
  connect u2.Y n4
  connect OUT n4
endcell
)");

    DesignDatabase db;
    NetlistParser parser;
    std::string err;
    assert(parser.parse_file(path, db, err));
    return db;
}

static void test_timing_analysis_engine() {
    DesignDatabase db = build_sample_db();
    TimingAnalysisEngine timing(db);
    timing.set_cell_delay("INV", 0.5);
    timing.set_cell_delay("NAND2", 1.5);

    auto critical = timing.estimate_critical_path("TOP");
    assert(critical.valid);
    assert(critical.endpoint == "TOP.OUT");
    assert(critical.arrival >= 1.5);
    assert(!critical.path.empty());
}

static void test_spice_log_analyzer() {
    SpiceLogAnalyzer analyzer;
    auto summary = analyzer.analyze_text(
        "Warning: timestep reduced\n"
        ".measure tran delay = 2.0e-09\n"
        "Error: singular matrix\n"
    );

    assert(summary.errors == 1);
    assert(summary.warnings == 1);
    assert(summary.measurements.size() == 1);
}

static void test_retrieval_index() {
    DesignDatabase db = build_sample_db();
    DesignRetrievalIndex index;
    index.build_from_database(db);

    auto results = index.search("u2 NAND2 net");
    assert(!results.empty());
    assert(results[0].score > 0);
}

static void test_planner_and_tool_router() {
    DesignDatabase db = build_sample_db();
    Planner planner;
    EdaToolRouter router(db);

    auto timing_request = planner.plan("please estimate critical timing");
    assert(timing_request.intent == ToolIntent::Timing);

    auto retrieval_request = planner.plan("search RAG context for u2 NAND2 net");
    assert(retrieval_request.intent == ToolIntent::Retrieval);

    auto timing_output = router.run(timing_request);
    assert(timing_output.ok);
    assert(timing_output.tool_name == "timing_analysis");

    auto validation_output = router.run(planner.plan("run validation checks"));
    assert(validation_output.ok);
    assert(validation_output.tool_name == "rule_validation");

    ToolRequest spice_request;
    spice_request.intent = ToolIntent::SpiceLog;
    spice_request.payload = ".measure tran delay = 1e-9\nWarning: convergence issue\n";
    auto spice_output = router.run(spice_request);
    assert(spice_output.ok);
    assert(spice_output.tool_name == "spice_log_analyzer");
}

int main() {
    test_parser_success();
    test_missing_master_cell();
    test_invalid_connection();
    test_empty_net();
    test_hierarchical_query();
    test_serialization_roundtrip();
    test_incremental_move_connection();
    test_timing_analysis_engine();
    test_spice_log_analyzer();
    test_retrieval_index();
    test_planner_and_tool_router();
    std::cout << "All tests passed.\n";
    return 0;
}
