#ifndef LinearSolver_h
#define LinearSolver_h

#include <vector>

namespace geom {

//! Solve the dense n x n linear system A x = b by Gaussian elimination with partial pivoting.
//!
//! \param a        Coefficient matrix in row-major order (n*n values). Passed by value because the
//!                 elimination destroys it; n is tiny (3) in this project so the copy is free.
//! \param b        Right-hand side (n values). Passed by value for the same reason.
//! \param n        System size.
//! \param x        Receives the solution when the function returns true.
//! \param relTol   A pivot smaller than relTol * max|a_ij| is treated as zero (singular system).
//! \return false if the matrix is (numerically) singular, in which case x is left unchanged.
bool solveLinearSystem(std::vector<double> a, std::vector<double> b, int n,
                       std::vector<double>& x, double relTol = 1e-12);

} // namespace geom

#endif // LinearSolver_h
