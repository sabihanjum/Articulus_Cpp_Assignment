#include "GeometryUtils.h"
#include <algorithm>
#include <cmath>

namespace GeometryUtils
{
    double distanceSquared(const Point2D& a, const Point2D& b)
    {
        const double dx = a.x - b.x;
        const double dy = a.y - b.y;
        return dx * dx + dy * dy;
    }

    double distance(const Point2D& a, const Point2D& b)
    {
        return std::sqrt(distanceSquared(a, b));
    }

    std::vector<Point2D> deduplicatePoints(const std::vector<Point2D>& points, double tolerance)
    {
        const double tolSq = tolerance * tolerance;
        std::vector<Point2D> uniquePoints;
        uniquePoints.reserve(points.size());
        for (const Point2D& p : points) {
            bool isDuplicate = false;
            for (const Point2D& existing : uniquePoints) {
                if (distanceSquared(p, existing) <= tolSq) {
                    isDuplicate = true;
                    break;
                }
            }
            if (!isDuplicate) {
                uniquePoints.push_back(p);
            }
        }
        return uniquePoints;
    }

    bool solveLinearSystem(std::vector<std::vector<double>> matrix,
                           std::vector<double> rhs,
                           std::vector<double>& solution,
                           double pivotEps)
    {
        const std::size_t n = rhs.size();
        if (n == 0 || matrix.size() != n) {
            return false;
        }
        double maxNorm = 0.0;
        for (std::size_t r = 0; r < n; ++r) {
            if (matrix[r].size() != n) {
                return false;
            }
            for (std::size_t c = 0; c < n; ++c) {
                const double val = std::fabs(matrix[r][c]);
                if (!std::isfinite(val)) {
                    return false;
                }
                maxNorm = std::max(maxNorm, val);
            }
        }
        if (maxNorm == 0.0) {
            return false;
        }
        const double absEps = maxNorm * pivotEps;

        // Forward elimination with partial pivoting.
        for (std::size_t col = 0; col < n; ++col) {
            std::size_t pivotRow = col;
            double bestPivot = std::fabs(matrix[col][col]);
            for (std::size_t row = col + 1; row < n; ++row) {
                const double candidate = std::fabs(matrix[row][col]);
                if (candidate > bestPivot) {
                    bestPivot = candidate;
                    pivotRow = row;
                }
            }
            if (bestPivot <= absEps) {
                return false;
            }
            if (pivotRow != col) {
                std::swap(matrix[col], matrix[pivotRow]);
                std::swap(rhs[col], rhs[pivotRow]);
            }

            const double invPivot = 1.0 / matrix[col][col];
            for (std::size_t row = col + 1; row < n; ++row) {
                const double factor = matrix[row][col] * invPivot;
                if (factor == 0.0) {
                    continue;
                }
                matrix[row][col] = 0.0;
                for (std::size_t k = col + 1; k < n; ++k) {
                    matrix[row][k] -= factor * matrix[col][k];
                }
                rhs[row] -= factor * rhs[col];
            }
        }

        // Back substitution.
        solution.assign(n, 0.0);
        for (std::size_t idx = n; idx-- > 0;) {
            double sum = rhs[idx];
            for (std::size_t k = idx + 1; k < n; ++k) {
                sum -= matrix[idx][k] * solution[k];
            }
            const double val = sum / matrix[idx][idx];
            if (!std::isfinite(val)) {
                return false;
            }
            solution[idx] = val;
        }
        return true;
    }

    void jacobiEigenSymmetric3x3(const std::array<std::array<double, 3>, 3>& matrix,
                                   std::array<double, 3>& eigenvalues,
                                   std::array<std::array<double, 3>, 3>& eigenvectors)
    {
        std::array<std::array<double, 3>, 3> A = matrix;
        // Symmetrize input defensively against tiny floating-point asymmetries.
        A[0][1] = A[1][0] = 0.5 * (A[0][1] + A[1][0]);
        A[0][2] = A[2][0] = 0.5 * (A[0][2] + A[2][0]);
        A[1][2] = A[2][1] = 0.5 * (A[1][2] + A[2][1]);

        eigenvectors = { {
            { { 1.0, 0.0, 0.0 } },
            { { 0.0, 1.0, 0.0 } },
            { { 0.0, 0.0, 1.0 } }
        } };

        const double diagScale = std::fabs(A[0][0]) + std::fabs(A[1][1]) + std::fabs(A[2][2]);
        const double tol = 1e-15 * std::max(diagScale, 1.0);

        for (int sweep = 0; sweep < 50; ++sweep) {
            // Find largest off-diagonal element among (0,1), (0,2), (1,2).
            int p = 0;
            int q = 1;
            double maxOff = std::fabs(A[0][1]);
            if (std::fabs(A[0][2]) > maxOff) {
                p = 0;
                q = 2;
                maxOff = std::fabs(A[0][2]);
            }
            if (std::fabs(A[1][2]) > maxOff) {
                p = 1;
                q = 2;
                maxOff = std::fabs(A[1][2]);
            }
            if (maxOff <= tol) {
                break;
            }

            const double app = A[p][p];
            const double aqq = A[q][q];
            const double apq = A[p][q];
            const double tau = (aqq - app) / (2.0 * apq);
            const double t = (tau >= 0.0)
                ? (1.0 / (tau + std::sqrt(1.0 + tau * tau)))
                : (-1.0 / (-tau + std::sqrt(1.0 + tau * tau)));
            const double c = 1.0 / std::sqrt(1.0 + t * t);
            const double s = t * c;

            A[p][p] = app - t * apq;
            A[q][q] = aqq + t * apq;
            A[p][q] = 0.0;
            A[q][p] = 0.0;

            for (int r = 0; r < 3; ++r) {
                if (r != p && r != q) {
                    const double arp = A[r][p];
                    const double arq = A[r][q];
                    A[r][p] = A[p][r] = c * arp - s * arq;
                    A[r][q] = A[q][r] = s * arp + c * arq;
                }
                const double vrp = eigenvectors[r][p];
                const double vrq = eigenvectors[r][q];
                eigenvectors[r][p] = c * vrp - s * vrq;
                eigenvectors[r][q] = s * vrp + c * vrq;
            }
        }

        eigenvalues = { A[0][0], A[1][1], A[2][2] };

        // Sort eigenvalues and corresponding eigenvector columns in ascending order.
        for (int i = 0; i < 2; ++i) {
            int minIdx = i;
            for (int j = i + 1; j < 3; ++j) {
                if (eigenvalues[j] < eigenvalues[minIdx]) {
                    minIdx = j;
                }
            }
            if (minIdx != i) {
                std::swap(eigenvalues[i], eigenvalues[minIdx]);
                for (int r = 0; r < 3; ++r) {
                    std::swap(eigenvectors[r][i], eigenvectors[r][minIdx]);
                }
            }
        }
    }
} // namespace GeometryUtils
