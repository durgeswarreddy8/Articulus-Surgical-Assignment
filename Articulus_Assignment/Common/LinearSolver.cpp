#include "LinearSolver.h"
#include <cmath>
#include <algorithm>
#include <utility>

namespace geom {

bool solveLinearSystem(std::vector<double> a, std::vector<double> b, int n,
                       std::vector<double>& x, double relTol)
{
    if (n <= 0 || a.size() != static_cast<size_t>(n * n) || b.size() != static_cast<size_t>(n)) {
        return false;
    }
    // Largest magnitude entry: makes the singularity test independent of the data scale.
    double scale = 0.0;
    for (size_t i = 0; i < a.size(); ++i) {
        scale = std::max(scale, std::fabs(a[i]));
    }
    if (scale == 0.0) {
        return false;
    }
    const double pivotTol = relTol * scale;

    // Forward elimination with partial (row) pivoting.
    for (int k = 0; k < n; ++k) {
        int pivotRow = k;
        double pivotAbs = std::fabs(a[k * n + k]);
        for (int i = k + 1; i < n; ++i) {
            const double v = std::fabs(a[i * n + k]);
            if (v > pivotAbs) {
                pivotAbs = v;
                pivotRow = i;
            }
        }
        if (pivotAbs <= pivotTol) {
            return false; // singular: e.g. collinear points for the circle fit
        }
        if (pivotRow != k) {
            for (int j = 0; j < n; ++j) {
                std::swap(a[k * n + j], a[pivotRow * n + j]);
            }
            std::swap(b[k], b[pivotRow]);
        }
        for (int i = k + 1; i < n; ++i) {
            const double factor = a[i * n + k] / a[k * n + k];
            a[i * n + k] = 0.0;
            for (int j = k + 1; j < n; ++j) {
                a[i * n + j] -= factor * a[k * n + j];
            }
            b[i] -= factor * b[k];
        }
    }
    // Back substitution.
    std::vector<double> result(n, 0.0);
    for (int i = n - 1; i >= 0; --i) {
        double sum = b[i];
        for (int j = i + 1; j < n; ++j) {
            sum -= a[i * n + j] * result[j];
        }
        result[i] = sum / a[i * n + i];
    }
    x = result;
    return true;
}

} // namespace geom
