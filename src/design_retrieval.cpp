#include "retrieval/design_retrieval.h"

#include <algorithm>
#include <sstream>

namespace eda {

namespace {

std::vector<std::string> tokenize(const std::string& text) {
    std::vector<std::string> tokens;
    std::string current;

    for (char ch : text) {
        if ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '_') {
            if (ch >= 'A' && ch <= 'Z') {
                ch = static_cast<char>(ch - 'A' + 'a');
            }
            current.push_back(ch);
        } else if (!current.empty()) {
            tokens.push_back(current);
            current.clear();
        }
    }

    if (!current.empty()) {
        tokens.push_back(current);
    }

    return tokens;
}

int score_document(const std::string& text, const std::vector<std::string>& query_tokens) {
    int score = 0;
    const auto doc_tokens = tokenize(text);
    for (const auto& query_token : query_tokens) {
        for (const auto& doc_token : doc_tokens) {
            if (doc_token == query_token) {
                score += 3;
            } else if (doc_token.find(query_token) != std::string::npos) {
                score += 1;
            }
        }
    }
    return score;
}

}  // namespace

void DesignRetrievalIndex::build_from_database(const DesignDatabase& db) {
    documents_.clear();

    for (const auto& [cell_name, cell] : db.cells()) {
        std::ostringstream cell_doc;
        cell_doc << "Cell " << cell_name << " has " << cell.ports.size() << " ports, "
                 << cell.instances.size() << " instances, and " << cell.nets.size() << " nets.";
        documents_.push_back({"cell:" + cell_name, cell_doc.str(), 0});

        for (const auto& [inst_name, inst] : cell.instances) {
            documents_.push_back({
                "inst:" + cell_name + "/" + inst_name,
                "Instance " + inst_name + " in cell " + cell_name + " uses master cell " + inst.master_cell_name + ".",
                0
            });
        }

        for (const auto& [net_name, net] : cell.nets) {
            std::ostringstream net_doc;
            net_doc << "Net " << net_name << " in cell " << cell_name << " connects";
            for (const auto& endpoint : net.connections) {
                net_doc << " " << endpoint;
            }
            net_doc << ".";
            documents_.push_back({"net:" + cell_name + "/" + net_name, net_doc.str(), 0});
        }
    }
}

std::vector<RetrievalResult> DesignRetrievalIndex::search(const std::string& query, size_t limit) const {
    std::vector<RetrievalResult> results;
    const auto query_tokens = tokenize(query);
    if (query_tokens.empty()) {
        return results;
    }

    for (const auto& doc : documents_) {
        RetrievalResult result = doc;
        result.score = score_document(doc.text, query_tokens);
        if (result.score > 0) {
            results.push_back(result);
        }
    }

    std::sort(results.begin(), results.end(), [](const RetrievalResult& lhs, const RetrievalResult& rhs) {
        if (lhs.score != rhs.score) {
            return lhs.score > rhs.score;
        }
        return lhs.id < rhs.id;
    });

    if (results.size() > limit) {
        results.resize(limit);
    }

    return results;
}

}  // namespace eda
