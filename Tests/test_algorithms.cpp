#include "CircleFitter.h"
#include "CircleRasterizer.h"
#include "CoordinateMapper.h"
#include "EllipseFitter.h"
#include "GeometryUtils.h"
#include "GridModel.h"

#include <cmath>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{
constexpr double kPi = 3.14159265358979323846;

void check(bool condition, const std::string& msg)
{
    if (!condition) {
        throw std::runtime_error(msg);
    }
}

void checkNear(double actual, double expected, double tol, const std::string& label)
{
    if (!std::isfinite(actual) || std::fabs(actual - expected) > tol) {
        std::ostringstream oss;
        oss << label << ": expected " << expected << ", got " << actual << " (tol=" << tol << ")";
        throw std::runtime_error(oss.str());
    }
}

double angularDifferenceModPi(double a, double b)
{
    double diff = std::fmod(std::fabs(a - b), kPi);
    if (diff > 0.5 * kPi) {
        diff = kPi - diff;
    }
    return diff;
}

void testCoordinateMapper()
{
    CoordinateMapper mapper(20, 20);
    mapper.updateViewport(800, 500);

    const GeometryUtils::Point2D p00 = mapper.gridToCanvas({ 0.0, 0.0 });
    const GeometryUtils::Point2D p10 = mapper.gridToCanvas({ 1.0, 0.0 });
    const GeometryUtils::Point2D p01 = mapper.gridToCanvas({ 0.0, 1.0 });

    const double dx = p10.x - p00.x;
    const double dy = p01.y - p00.y;
    checkNear(dx, dy, 1e-12, "Uniform grid spacing X vs Y");

    const GeometryUtils::Point2D probe = { 7.35, 14.82 };
    const GeometryUtils::Point2D roundTrip = mapper.canvasToGrid(mapper.gridToCanvas(probe));
    checkNear(roundTrip.x, probe.x, 1e-12, "Round-trip X");
    checkNear(roundTrip.y, probe.y, 1e-12, "Round-trip Y");
}

void testGridModel()
{
    GridModel grid;
    check(grid.pointCount() == 400, "Grid must have 400 points");
    check(grid.selectedCount() == 0, "Grid must start with 0 selected points");

    const int idx = grid.findNearestPointIndex({ 5.15, 11.10 }, 0.42);
    check(idx == grid.indexOf(11, 5), "Nearest point must be (row=11, col=5)");

    const int farIdx = grid.findNearestPointIndex({ 5.50, 11.50 }, 0.42);
    check(farIdx == -1, "Click in center of cell must not select any point");

    check(grid.toggleSelectedByIndex(idx) == true, "First toggle selects point");
    check(grid.selectedCount() == 1, "Selected count should be 1");
    check(grid.toggleSelectedByIndex(idx) == false, "Second toggle deselects point");
    check(grid.selectedCount() == 0, "Selected count should return to 0");

    grid.setSelected(2, 3, true);
    grid.setSelected(19, 19, true);
    check(grid.selectedCount() == 2, "Selected count should be 2");
    grid.clearSelection();
    check(grid.selectedCount() == 0, "clearSelection resets count to 0");
}

void testCircleRasterizer()
{
    GridModel grid;

    // Non-integer center circle inside grid
    {
        const GeometryUtils::Circle2D c = { { 9.37, 10.61 }, 4.65, true };
        const RasterizationResult res = CircleRasterizer::rasterize(grid, c);
        check(res.hasSelection, "Non-integer circle must select points");
        check(res.selectedIndices.size() >= 20, "Expected sufficient boundary points");

        bool octantSeen[8] = {};
        for (int idx : res.selectedIndices) {
            const GeometryUtils::Point2D gp = grid.logicalPosition(idx);
            const double d = GeometryUtils::distance(gp, c.center);
            check(std::fabs(d - c.radius) <= 0.5 + 1e-12, "Radial error must be <= 0.5");
            check(d >= res.innerCircle.radius - 1e-12, "Inner circle must bound min distance");
            check(d <= res.outerCircle.radius + 1e-12, "Outer circle must bound max distance");

            const double ang = std::atan2(gp.y - c.center.y, gp.x - c.center.x);
            const int oct = static_cast<int>(std::floor(((ang + kPi) / (2.0 * kPi)) * 8.0)) % 8;
            octantSeen[oct] = true;
        }
        for (int o = 0; o < 8; ++o) {
            check(octantSeen[o], "Rasterized circle must cover all 8 octants without gaps");
        }
    }

    // Corner-clipped circle
    {
        const GeometryUtils::Circle2D c = { { 1.2, 1.3 }, 4.0, true };
        const RasterizationResult res = CircleRasterizer::rasterize(grid, c);
        check(res.hasSelection, "Clipped circle must still rasterize visible arc");
        for (int idx : res.selectedIndices) {
            check(idx >= 0 && idx < 400, "Indices must stay in bounds");
        }
    }

    // Zero-radius & outside-grid edge cases
    {
        const RasterizationResult zeroRes = CircleRasterizer::rasterize(grid, { { 10.0, 10.0 }, 0.0, true });
        check(!zeroRes.hasSelection && zeroRes.selectedIndices.empty(), "Zero radius yields empty selection");

        const RasterizationResult outRes = CircleRasterizer::rasterize(grid, { { -10.0, -10.0 }, 2.0, true });
        check(!outRes.hasSelection && outRes.selectedIndices.empty(), "Outside-grid circle yields empty selection");
    }
}

void testCircleFitter()
{
    // Invalid / degenerate inputs
    check(!CircleFitter::fit({}).success, "Empty input rejected");
    check(!CircleFitter::fit({ { 1.0, 2.0 } }).success, "1 point rejected");
    check(!CircleFitter::fit({ { 1.0, 2.0 }, { 3.0, 4.0 } }).success, "2 points rejected");
    check(!CircleFitter::fit({
        { 1.0, 2.0 }, { 1.0, 2.0 }, { 3.0, 4.0 }, { 3.0, 4.0 }
    }).success, "Repeated 2-point input rejected");
    check(!CircleFitter::fit({
        { 2.0, 5.0 }, { 6.0, 5.0 }, { 14.0, 5.0 }
    }).success, "Horizontal collinear points rejected");
    check(!CircleFitter::fit({
        { 1.0, 1.0 }, { 5.0, 5.0 }, { 9.0, 9.0 }, { 15.0, 15.0 }
    }).success, "Diagonal collinear points rejected");

    // Exact circle recovery
    {
        std::vector<GeometryUtils::Point2D> pts;
        const double cx = 9.4;
        const double cy = 10.2;
        const double r = 5.8;
        for (int k = 0; k < 12; ++k) {
            const double ang = 2.0 * kPi * static_cast<double>(k) / 12.0;
            pts.push_back({ cx + r * std::cos(ang), cy + r * std::sin(ang) });
        }
        const CircleFitResult res = CircleFitter::fit(pts);
        check(res.success, "Exact circle fit must succeed");
        checkNear(res.circle.center.x, cx, 1e-8, "Circle center X");
        checkNear(res.circle.center.y, cy, 1e-8, "Circle center Y");
        checkNear(res.circle.radius, r, 1e-8, "Circle radius");
        checkNear(res.rmsError, 0.0, 1e-8, "Circle RMS error");
    }

    // Exact 3 non-collinear points on shallow grid arc
    {
        const CircleFitResult res = CircleFitter::fit({
            { 0.0, 0.0 }, { 9.0, 1.0 }, { 19.0, 0.0 }
        });
        check(res.success, "Shallow 3-point arc must succeed");
        check(res.circle.radius > 10.0 && std::isfinite(res.circle.radius), "Radius must be finite and positive");
        checkNear(res.rmsError, 0.0, 1e-8, "3-point circle should pass through all 3 points");
    }

    // Noisy grid-quantized points around a circle
    {
        std::vector<GeometryUtils::Point2D> gridPts;
        for (int k = 0; k < 16; ++k) {
            const double ang = 2.0 * kPi * static_cast<double>(k) / 16.0;
            gridPts.push_back({
                std::round(9.5 + 6.0 * std::cos(ang)),
                std::round(9.5 + 6.0 * std::sin(ang))
            });
        }
        const CircleFitResult res = CircleFitter::fit(gridPts);
        check(res.success, "Grid-quantized circle points must fit");
        check(res.rmsError < 0.5, "Grid-quantized circle RMS error should be < 0.5");
    }
}

void testEllipseFitter()
{
    // Invalid / degenerate inputs
    check(!EllipseFitter::fit({}).success, "Empty ellipse input rejected");
    check(!EllipseFitter::fit({
        { 0, 0 }, { 2, 0 }, { 2, 2 }, { 0, 2 }
    }).success, "4 points rejected for ellipse");
    check(!EllipseFitter::fit({
        { 1, 1 }, { 2, 2 }, { 3, 3 }, { 4, 4 }, { 5, 5 }
    }).success, "Collinear ellipse points rejected");
    check(!EllipseFitter::fit({
        { 5, 5 }, { 6, 5 }, { 7, 5 }, { 5, 6 }, { 6, 6 }, { 7, 6 }
    }).success, "Parallel lines degenerate ellipse input rejected");

    // Helper lambda to sample an exact rotated ellipse
    auto testExactEllipse = [](double cx, double cy, double a, double b, double angDeg, const std::string& name) {
        const double ang = angDeg * kPi / 180.0;
        const double cosPhi = std::cos(ang);
        const double sinPhi = std::sin(ang);
        std::vector<GeometryUtils::Point2D> pts;
        for (int k = 0; k < 14; ++k) {
            const double t = 2.0 * kPi * static_cast<double>(k) / 14.0;
            const double lx = a * std::cos(t);
            const double ly = b * std::sin(t);
            pts.push_back({
                cx + lx * cosPhi - ly * sinPhi,
                cy + lx * sinPhi + ly * cosPhi
            });
        }
        const EllipseFitResult res = EllipseFitter::fit(pts);
        check(res.success, name + ": fit must succeed");
        checkNear(res.ellipse.center.x, cx, 1e-6, name + " center X");
        checkNear(res.ellipse.center.y, cy, 1e-6, name + " center Y");
        checkNear(res.ellipse.semiMajor, a, 1e-6, name + " semi-major");
        checkNear(res.ellipse.semiMinor, b, 1e-6, name + " semi-minor");
        if (std::fabs(a - b) > 1e-3) {
            check(angularDifferenceModPi(res.ellipse.angleRad, ang) < 1e-6,
                  name + " rotation angle mismatch");
        }
        checkNear(res.rmsError, 0.0, 1e-6, name + " RMS error");
    };

    testExactEllipse(9.5, 9.5, 7.0, 3.0, 0.0, "Horizontal ellipse");
    testExactEllipse(9.5, 9.5, 7.0, 3.0, 90.0, "Vertical ellipse");
    testExactEllipse(8.7, 10.4, 6.5, 2.8, 35.0, "Rotated +35 deg ellipse");
    testExactEllipse(10.2, 8.9, 6.0, 2.5, -48.0, "Rotated -48 deg ellipse");
    testExactEllipse(9.5, 9.5, 5.0, 5.0, 0.0, "Circular ellipse");

    // Noisy grid-quantized rotated ellipse
    {
        const double ang = 30.0 * kPi / 180.0;
        std::vector<GeometryUtils::Point2D> gridPts;
        for (int k = 0; k < 18; ++k) {
            const double t = 2.0 * kPi * static_cast<double>(k) / 18.0;
            const double lx = 7.0 * std::cos(t);
            const double ly = 3.5 * std::sin(t);
            gridPts.push_back({
                std::round(9.5 + lx * std::cos(ang) - ly * std::sin(ang)),
                std::round(9.5 + lx * std::sin(ang) + ly * std::cos(ang))
            });
        }
        const EllipseFitResult res = EllipseFitter::fit(gridPts);
        check(res.success, "Grid-quantized ellipse fit must succeed");
        check(res.rmsError < 0.5, "Grid-quantized ellipse RMS error should be < 0.5");
    }
}
} // namespace

int main()
{
    try {
        testCoordinateMapper();
        std::cout << "[PASS] CoordinateMapper" << std::endl;
        testGridModel();
        std::cout << "[PASS] GridModel" << std::endl;
        testCircleRasterizer();
        std::cout << "[PASS] CircleRasterizer" << std::endl;
        testCircleFitter();
        std::cout << "[PASS] CircleFitter" << std::endl;
        testEllipseFitter();
        std::cout << "[PASS] EllipseFitter" << std::endl;
        std::cout << "All algorithm unit tests passed!" << std::endl;
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "[FAIL] " << ex.what() << std::endl;
        return 1;
    }
}
