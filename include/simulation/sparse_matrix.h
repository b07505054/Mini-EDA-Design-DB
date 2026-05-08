#pragma once

#include <cstddef>
#include <tuple>
#include <vector>

namespace eda {

class SparseMatrix {
public:
    SparseMatrix() = default;
    SparseMatrix(size_t rows, size_t cols);

    size_t rows() const;
    size_t cols() const;

    void add(size_t row, size_t col, double value);
    double get(size_t row, size_t col) const;
    std::vector<std::vector<double>> to_dense() const;

private:
    size_t rows_ = 0;
    size_t cols_ = 0;
    std::vector<std::tuple<size_t, size_t, double>> entries_;
};

}  // namespace eda
