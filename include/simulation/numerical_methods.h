#pragma once

#include <functional>
#include <string>

namespace eda {

struct RootSolveResult {
    bool converged = false;
    double root = 0.0;
    int iterations = 0;
    std::string message;
};

class NumericalMethods {
public:
    RootSolveResult newton_raphson(
        const std::function<double(double)>& f,
        const std::function<double(double)>& df,
        double initial_guess,
        int max_iterations = 50,
        double tolerance = 1e-9
    ) const;
};

}  // namespace eda
