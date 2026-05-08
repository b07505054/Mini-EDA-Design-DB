#include "simulation/numerical_methods.h"

#include <cmath>

namespace eda {

RootSolveResult NumericalMethods::newton_raphson(
    const std::function<double(double)>& f,
    const std::function<double(double)>& df,
    double initial_guess,
    int max_iterations,
    double tolerance
) const {
    RootSolveResult result;
    double x = initial_guess;

    for (int iter = 1; iter <= max_iterations; ++iter) {
        const double y = f(x);
        const double dy = df(x);
        if (std::fabs(dy) < 1e-14) {
            result.root = x;
            result.iterations = iter;
            result.message = "Derivative too small.";
            return result;
        }

        const double next = x - y / dy;
        if (std::fabs(next - x) <= tolerance) {
            result.converged = true;
            result.root = next;
            result.iterations = iter;
            result.message = "Newton-Raphson converged.";
            return result;
        }
        x = next;
    }

    result.root = x;
    result.iterations = max_iterations;
    result.message = "Newton-Raphson did not converge within the iteration limit.";
    return result;
}

}  // namespace eda
