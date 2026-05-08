#include "trace/workflow_tracer.h"

#include <utility>

namespace eda {

void WorkflowTracer::record(
    const std::string& request_id,
    const std::string& stage,
    const std::string& tool_name,
    const std::string& status,
    long long elapsed_ms,
    const std::string& message
) {
    events_.push_back(TraceEvent{
        request_id,
        stage,
        tool_name,
        status,
        elapsed_ms,
        message
    });
}

const std::vector<TraceEvent>& WorkflowTracer::events() const {
    return events_;
}

void WorkflowTracer::clear() {
    events_.clear();
}

ScopedTraceEvent::ScopedTraceEvent(
    WorkflowTracer& tracer,
    std::string request_id,
    std::string stage,
    std::string tool_name
) :
    tracer_(tracer),
    request_id_(std::move(request_id)),
    stage_(std::move(stage)),
    tool_name_(std::move(tool_name)),
    start_(std::chrono::steady_clock::now()) {}

ScopedTraceEvent::~ScopedTraceEvent() {
    if (!finished_) {
        finish(status_, message_);
    }
}

void ScopedTraceEvent::finish(const std::string& status, const std::string& message) {
    if (finished_) {
        return;
    }

    const auto end = std::chrono::steady_clock::now();
    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(end - start_).count();
    tracer_.record(request_id_, stage_, tool_name_, status, elapsed, message);
    finished_ = true;
}

}  // namespace eda
