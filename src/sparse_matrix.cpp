#include "simulation/sparse_matrix.h"

#include <stdexcept>

namespace eda {

SparseMatrix::SparseMatrix(size_t rows, size_t cols) : rows_(rows), cols_(cols) {}

size_t SparseMatrix::rows() const {
    return rows_;
}

size_t SparseMatrix::cols() const {
    return cols_;
}

void SparseMatrix::add(size_t row, size_t col, double value) {
    if (row >= rows_ || col >= cols_) {
        throw std::out_of_range("SparseMatrix index out of range");
    }
    entries_.push_back({row, col, value});
}

double SparseMatrix::get(size_t row, size_t col) const {
    if (row >= rows_ || col >= cols_) {
        throw std::out_of_range("SparseMatrix index out of range");
    }

    double value = 0.0;
    for (const auto& entry : entries_) {
        if (std::get<0>(entry) == row && std::get<1>(entry) == col) {
            value += std::get<2>(entry);
        }
    }
    return value;
}

std::vector<std::vector<double>> SparseMatrix::to_dense() const {
    std::vector<std::vector<double>> dense(rows_, std::vector<double>(cols_, 0.0));
    for (const auto& entry : entries_) {
        dense[std::get<0>(entry)][std::get<1>(entry)] += std::get<2>(entry);
    }
    return dense;
}

}  // namespace eda
