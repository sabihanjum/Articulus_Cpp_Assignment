#ifndef GeometryUtils_h
#define GeometryUtils_h

#include <array>
#include <vector>

namespace GeometryUtils
{
    //! 2D point with double-precision coordinates.
    struct Point2D
    {
        double x = 0.0;
        double y = 0.0;
    };

    //! Geometric representation of a 2D circle.
    struct Circle2D
    {
        Point2D center;
        double radius = 0.0;
        bool valid = false;
    };

    //! Geometric representation of a 2D rotated ellipse.
    struct Ellipse2D
    {
        Point2D center;
        double semiMajor = 0.0;
        double semiMinor = 0.0;
        double angleRad = 0.0;
        bool valid = false;
    };

    //! Compute squared Euclidean distance between two 2D points.
    double distanceSquared(const Point2D& a, const Point2D& b);

    //! Compute Euclidean distance between two 2D points.
    double distance(const Point2D& a, const Point2D& b);

    //! Remove duplicate points within the given distance tolerance.
    std::vector<Point2D> deduplicatePoints(const std::vector<Point2D>& points, double tolerance = 1e-9);

    //! Solve a dense n x n linear system A * x = b using Gaussian elimination with partial pivoting.
    //! \param matrix     Square n x n coefficient matrix (passed by value so callers retain originals).
    //! \param rhs        Right-hand side vector of length n.
    //! \param solution   Output solution vector of length n.
    //! \param pivotEps   Relative singularity threshold.
    //! \return true if the system is non-singular and solved with finite values.
    bool solveLinearSystem(std::vector<std::vector<double>> matrix,
                           std::vector<double> rhs,
                           std::vector<double>& solution,
                           double pivotEps = 1e-12);

    //! Compute all eigenvalues and orthonormal eigenvectors of a 3x3 real symmetric matrix
    //! using cyclic Jacobi rotations, sorted in ascending order of eigenvalue.
    //! \param matrix       3x3 symmetric matrix.
    //! \param eigenvalues  Output eigenvalues sorted ascending (e[0] <= e[1] <= e[2]).
    //! \param eigenvectors Output 3x3 matrix whose column j is the unit eigenvector for e[j].
    void jacobiEigenSymmetric3x3(const std::array<std::array<double, 3>, 3>& matrix,
                                   std::array<double, 3>& eigenvalues,
                                   std::array<std::array<double, 3>, 3>& eigenvectors);
} // namespace GeometryUtils

#endif // GeometryUtils_h
