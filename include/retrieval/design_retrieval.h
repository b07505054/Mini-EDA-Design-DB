#pragma once

#include "db/database.h"
#include <string>
#include <vector>

namespace eda {

struct RetrievalResult {
    std::string id;
    std::string text;
    int score = 0;
};

class DesignRetrievalIndex {
public:
    void build_from_database(const DesignDatabase& db);
    std::vector<RetrievalResult> search(const std::string& query, size_t limit = 3) const;

private:
    std::vector<RetrievalResult> documents_;
};

}  // namespace eda
