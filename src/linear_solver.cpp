#include "simulation/linear_solver.h"

#include <algorithm>
#include <cmath>

namespace eda {

LinearSolveResult LinearSolver::solve_gaussian(const SparseMatrix& matrix, const std::vector<double>& rhs) const {
    LinearSolveResult result;

    if (matrix.rows() != matrix.cols()) {
        result.message = "Matrix must be square.";
        return result;
    }
    if (rhs.size() != matrix.rows()) {
        result.message = "RHS size does not match matrix dimension.";
        return result;
    }

    auto a = matrix.to_dense();
    std::vector<double> b = rhs;
    const size_t n = matrix.rows();
    constexpr double pivot_tolerance = 1e-12;

    for (size_t col = 0; col < n; ++col) {
        size_t pivot = col;
        for (size_t row = col + 1; row < n; ++row) {
            if (std::fabs(a[row][col]) > std::fabs(a[pivot][col])) {
                pivot = row;
            }
        }

        if (std::fabs(a[pivot][col]) < pivot_tolerance) {
            result.message = "Matrix is singular or ill-conditioned.";
            return result;
        }

        if (pivot != col) {
            std::swap(a[pivot], a[col]);
            std::swap(b[pivot], b[col]);
        }

        for (size_t row = col + 1; row < n; ++row) {
            const double factor = a[row][col] / a[col][col];
            a[row][col] = 0.0;
            for (size_t k = col + 1; k < n; ++k) {
                a[row][k] -= factor * a[col][k];
            }
            b[row] -= factor * b[col];
        }
    }

    std::vector<double> x(n, 0.0);
    for (size_t rev = 0; rev < n; ++rev) {
        const size_t row = n - 1 - rev;
        double sum = b[row];
        for (size_t col = row + 1; col < n; ++col) {
            sum -= a[row][col] * x[col];
        }
        x[row] = sum / a[row][row];
    }

    result.converged = true;
    result.solution = x;
    result.message = "Linear solve converged.";
    return result;
}

}  // namespace eda
