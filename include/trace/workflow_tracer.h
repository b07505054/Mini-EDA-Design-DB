#pragma once

#include <chrono>
#include <string>
#include <vector>

namespace eda {

struct TraceEvent {
    std::string request_id;
    std::string stage;
    std::string tool_name;
    std::string status;
    long long elapsed_ms = 0;
    std::string message;
};

class WorkflowTracer {
public:
    void record(
        const std::string& request_id,
        const std::string& stage,
        const std::string& tool_name,
        const std::string& status,
        long long elapsed_ms,
        const std::string& message
    );

    const std::vector<TraceEvent>& events() const;
    void clear();

private:
    std::vector<TraceEvent> events_;
};

class ScopedTraceEvent {
public:
    ScopedTraceEvent(
        WorkflowTracer& tracer,
        std::string request_id,
        std::string stage,
        std::string tool_name
    );

    ~ScopedTraceEvent();

    void finish(const std::string& status, const std::string& message);

private:
    WorkflowTracer& tracer_;
    std::string request_id_;
    std::string stage_;
    std::string tool_name_;
    std::string status_ = "ok";
    std::string message_;
    std::chrono::steady_clock::time_point start_;
    bool finished_ = false;
};

}  // namespace eda
