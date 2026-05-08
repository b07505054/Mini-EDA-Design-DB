#pragma once

#include "simulation/sparse_matrix.h"
#include <string>
#include <vector>

namespace eda {

struct LinearSolveResult {
    bool converged = false;
    std::vector<double> solution;
    std::string message;
};

class LinearSolver {
public:
    LinearSolveResult solve_gaussian(const SparseMatrix& matrix, const std::vector<double>& rhs) const;
};

}  // namespace eda
