#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace linalg {

inline bool solve3x3(std::array<std::array<double, 3>, 3> A,
                     std::array<double, 3> b,
                     std::array<double, 3>& xOut) {
    for (int col = 0; col < 3; ++col) {
        int pivotRow = col;
        for (int row = col + 1; row < 3; ++row) {
            if (std::abs(A[row][col]) > std::abs(A[pivotRow][col])) {
                pivotRow = row;
            }
        }
        if (std::abs(A[pivotRow][col]) < 1e-12) {
            return false;
        }
        std::swap(A[col], A[pivotRow]);
        std::swap(b[col], b[pivotRow]);

        for (int row = col + 1; row < 3; ++row) {
            const double factor = A[row][col] / A[col][col];
            for (int k = col; k < 3; ++k) {
                A[row][k] -= factor * A[col][k];
            }
            b[row] -= factor * b[col];
        }
    }

    for (int row = 2; row >= 0; --row) {
        double sum = b[row];
        for (int col = row + 1; col < 3; ++col) {
            sum -= A[row][col] * xOut[col];
        }
        xOut[row] = sum / A[row][row];
    }
    return true;
}

} // namespace linalg