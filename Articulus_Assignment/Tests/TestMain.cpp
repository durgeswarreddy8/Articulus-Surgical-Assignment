// Dependency-free unit tests for the math modules (no OpenGL needed).
// Build & run:  make check     (or build Tests/TestMain.cpp together with the algorithm sources)
#include <cstdio>
#include <cmath>
#include <cstdlib>
#include <vector>
#include <algorithm>
#include "Geometry.h"
#include "LinearSolver.h"
#include "GridModel.h"
#include "GridMapper.h"
#include "CircleRasterizer.h"
#include "CircleFitter.h"
#include "EllipseFitter.h"

using namespace geom;

static int g_checks = 0, g_failed = 0;
#define CHECK(cond) do { ++g_checks; if (!(cond)) { ++g_failed; \
    std::printf("  FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); } } while (0)
#define NEAR(a, b, tol) CHECK(std::fabs((a) - (b)) <= (tol))

// Small deterministic generator so the tests are reproducible on every platform.
static unsigned g_seed = 12345u;
static double rnd() { g_seed = g_seed * 1664525u + 1013904223u; return ((g_seed >> 8) & 0xFFFFFF) / 16777216.0; }

static void testSolver()
{
    std::printf("solver\n");
    std::vector<double> x;
    // Needs a row swap: first pivot is zero.
    double a[9] = { 0, 2, 1,   1, 1, 1,   2, 1, 0 };
    double b[3] = { 7, 6, 4 };                      // solution (1, 2, 3)
    CHECK(solveLinearSystem(std::vector<double>(a, a + 9), std::vector<double>(b, b + 3), 3, x));
    NEAR(x[0], 1.0, 1e-12); NEAR(x[1], 2.0, 1e-12); NEAR(x[2], 3.0, 1e-12);
    double s[9] = { 1, 2, 3,  2, 4, 6,  1, 0, 1 };  // row 2 = 2 * row 1 -> singular
    CHECK(!solveLinearSystem(std::vector<double>(s, s + 9), std::vector<double>(b, b + 3), 3, x));
}

static void testGrid()
{
    std::printf("grid model / mapper\n");
    GridModel g;
    CHECK(kGridPointCount == 400 && g.selectedCount() == 0);
    g.toggle(GridModel::indexOf(3, 4));
    CHECK(g.isSelected(GridModel::indexOf(3, 4)) && g.selectedCount() == 1);
    g.toggle(GridModel::indexOf(3, 4));
    CHECK(g.selectedCount() == 0);
    g.setSelected(7, true); g.setSelected(-1, true); g.setSelected(400, true);   // out of range ignored
    CHECK(g.selectedCount() == 1);
    g.reset();
    CHECK(g.selectedCount() == 0);
    int idx = -1;
    CHECK(GridModel::pickNearest(Point2D(5.1, 7.2), 0.4, idx) && idx == GridModel::indexOf(5, 7));
    CHECK(!GridModel::pickNearest(Point2D(5.5, 7.5), 0.4, idx));      // between points
    CHECK(!GridModel::pickNearest(Point2D(-0.7, 3.0), 0.4, idx));     // outside the grid
    CHECK(!GridModel::pickNearest(Point2D(19.6, 3.0), 0.4, idx));

    GridMapper m;
    for (int size = 150; size <= 1000; size += 175) {
        m.setCanvasSize(size, size * 0.8);
        const Point2D p(3.7, 11.2);
        const Point2D back = m.canvasToGrid(m.gridToCanvas(p));
        NEAR(back.x, p.x, 1e-9); NEAR(back.y, p.y, 1e-9);
        // Grid must be centered with a margin on every side.
        const Point2D tl = m.gridToCanvas(Point2D(0, 0)), br = m.gridToCanvas(Point2D(19, 19));
        CHECK(tl.x > 0 && tl.y > 0 && br.x < size && br.y < size * 0.8);
        NEAR(tl.x, size - br.x, 1e-9); NEAR(tl.y, size * 0.8 - br.y, 1e-9);
    }
    m.setCanvasSize(0, 0);                                            // minimised window: no crash
    CHECK(m.spacing() > 0.0);
}

// ---- circle fitting ---------------------------------------------------------------------------
static std::vector<Point2D> arcPoints(double cx, double cy, double r, double a0, double a1, int n)
{
    std::vector<Point2D> p;
    for (int i = 0; i < n; ++i) {
        const double t = a0 + (a1 - a0) * i / (n > 1 ? n - 1 : 1);
        p.push_back(Point2D(cx + r * std::cos(t), cy + r * std::sin(t)));
    }
    return p;
}

static void testCircleFit()
{
    std::printf("circle fit\n");
    std::vector<Point2D> pts;
    CHECK(CircleFitter::fit(pts).status == kFitTooFewPoints);                        // none
    pts.push_back(Point2D(1, 1));
    CHECK(CircleFitter::fit(pts).status == kFitTooFewPoints);                        // one
    pts.push_back(Point2D(4, 2));
    CHECK(CircleFitter::fit(pts).status == kFitTooFewPoints);                        // two
    pts.push_back(Point2D(4, 2));
    pts.push_back(Point2D(1, 1));
    CHECK(CircleFitter::fit(pts).status == kFitTooFewPoints);                        // repeats: still 2 distinct
    pts.push_back(Point2D(7, 3));                                                    // (1,1),(4,2),(7,3) collinear
    CHECK(CircleFitter::fit(pts).status == kFitCollinear);
    std::vector<Point2D> row;                                                        // horizontal line of 10 pts
    for (int i = 0; i < 10; ++i) row.push_back(Point2D(i, 5));
    CHECK(CircleFitter::fit(row).status == kFitCollinear);
    std::vector<Point2D> near;                                                       // nearly collinear
    for (int i = 0; i < 6; ++i) near.push_back(Point2D(i * 3, 1e-9 * (i % 2)));
    CircleFitResult nr = CircleFitter::fit(near);
    CHECK(nr.status != kFitOk || nr.circle.radius > 1e6 * 0.0);                      // must not crash / NaN
    CHECK(nr.status != kFitOk || geom::isFinite(nr.circle.radius));

    // Exact circle, full and partial arcs, off-grid center and tiny / large scale.
    const double cases[][3] = { {9.5, 9.5, 6.0}, {3.3, 12.7, 2.0}, {-40, 25, 90}, {10, 10, 0.05} };
    for (size_t c = 0; c < sizeof(cases) / sizeof(cases[0]); ++c) {
        for (int arc = 0; arc < 2; ++arc) {
            const std::vector<Point2D> p = arcPoints(cases[c][0], cases[c][1], cases[c][2],
                                                     0.3, arc ? 1.4 : 0.3 + 2 * kPi - 0.2, 12);
            const CircleFitResult f = CircleFitter::fit(p);
            CHECK(f.status == kFitOk);
            NEAR(f.circle.center.x, cases[c][0], 1e-6 * std::max(1.0, cases[c][2]));
            NEAR(f.circle.center.y, cases[c][1], 1e-6 * std::max(1.0, cases[c][2]));
            NEAR(f.circle.radius,   cases[c][2], 1e-6 * std::max(1.0, cases[c][2]));
        }
    }
    // Exactly three points define the circle through them: (0,0),(2,0),(0,2) -> center (1,1), r=sqrt2.
    std::vector<Point2D> three;
    three.push_back(Point2D(0, 0)); three.push_back(Point2D(2, 0)); three.push_back(Point2D(0, 2));
    CircleFitResult t = CircleFitter::fit(three);
    CHECK(t.status == kFitOk);
    NEAR(t.circle.center.x, 1.0, 1e-9); NEAR(t.circle.center.y, 1.0, 1e-9); NEAR(t.circle.radius, std::sqrt(2.0), 1e-9);

    // Noisy data: fit must beat (or equal) the true circle on RMS error and stay close to it.
    std::vector<Point2D> noisy = arcPoints(10, 8, 5, 0.0, 2 * kPi - 0.1, 30);
    for (size_t i = 0; i < noisy.size(); ++i) { noisy[i].x += (rnd() - 0.5) * 0.4; noisy[i].y += (rnd() - 0.5) * 0.4; }
    const CircleFitResult nf = CircleFitter::fit(noisy);
    CHECK(nf.status == kFitOk);
    NEAR(nf.circle.radius, 5.0, 0.3);
    double trueRms = 0;
    for (size_t i = 0; i < noisy.size(); ++i) { const double e = distance(noisy[i], Point2D(10, 8)) - 5; trueRms += e * e; }
    CHECK(nf.rmsError <= std::sqrt(trueRms / noisy.size()) + 1e-12);
    // Permutation invariance.
    std::vector<Point2D> shuffled(noisy.rbegin(), noisy.rend());
    NEAR(CircleFitter::fit(shuffled).circle.radius, nf.circle.radius, 1e-9);
}

// ---- ellipse fitting --------------------------------------------------------------------------
static std::vector<Point2D> ellipsePoints(double cx, double cy, double a, double b, double ang, double t0, double t1, int n)
{
    std::vector<Point2D> p;
    for (int i = 0; i < n; ++i) {
        const double t = t0 + (t1 - t0) * i / n;
        const double ex = a * std::cos(t), ey = b * std::sin(t);
        p.push_back(Point2D(cx + ex * std::cos(ang) - ey * std::sin(ang), cy + ex * std::sin(ang) + ey * std::cos(ang)));
    }
    return p;
}

static void testEllipseFit()
{
    std::printf("ellipse fit\n");
    std::vector<Point2D> p;
    CHECK(EllipseFitter::fit(p).status == kFitTooFewPoints);
    p = ellipsePoints(9, 9, 6, 3, 0.4, 0, 2 * kPi, 4);
    CHECK(EllipseFitter::fit(p).status == kFitTooFewPoints);                         // 4 points
    std::vector<Point2D> line;
    for (int i = 0; i < 8; ++i) line.push_back(Point2D(i, 2 * i + 1));
    CHECK(EllipseFitter::fit(line).status == kFitCollinear);

    // { cx, cy, a, b, angle }: horizontal, vertical, rotated, nearly circular, large/offset.
    const double cases[][5] = { {9.5, 9.5, 7, 3, 0.0}, {9.5, 9.5, 7, 3, kPi / 2}, {10, 8, 8, 4, 0.6},
                                {9, 9, 5, 4.9, 1.1}, {-30, 50, 120, 40, 2.4}, {5, 5, 4, 2, 3.0} };
    for (size_t c = 0; c < sizeof(cases) / sizeof(cases[0]); ++c) {
        const double* e = cases[c];
        const EllipseFitResult f = EllipseFitter::fit(ellipsePoints(e[0], e[1], e[2], e[3], e[4], 0.2, 2 * kPi + 0.2, 14));
        CHECK(f.status == kFitOk);
        if (f.status != kFitOk) continue;
        const double tol = 1e-6 * std::max(1.0, e[2]);
        NEAR(f.ellipse.center.x, e[0], tol); NEAR(f.ellipse.center.y, e[1], tol);
        NEAR(f.ellipse.semiMajor, e[2], tol); NEAR(f.ellipse.semiMinor, e[3], tol);
        if (e[2] - e[3] > 1.0) {                                                      // angle is meaningless for a circle
            double d = std::fabs(f.ellipse.angle - std::fmod(e[4] + 10 * kPi, kPi));
            d = std::min(d, kPi - d);
            CHECK(d < 1e-6);
        }
    }
    // Exactly 5 points on an ellipse reproduce it; a partial arc still works.
    const EllipseFitResult five = EllipseFitter::fit(ellipsePoints(10, 8, 8, 4, 0.6, 0, 2 * kPi, 5));
    CHECK(five.status == kFitOk);
    const EllipseFitResult arc = EllipseFitter::fit(ellipsePoints(10, 8, 8, 4, 0.6, 0.0, 2.2, 10));
    CHECK(arc.status == kFitOk);
    // Points on a circle must give a circle-like ellipse.
    const EllipseFitResult circ = EllipseFitter::fit(arcPoints(9, 9, 5, 0, 2 * kPi - 0.3, 12));
    CHECK(circ.status == kFitOk);
    NEAR(circ.ellipse.semiMajor, 5.0, 1e-6); NEAR(circ.ellipse.semiMinor, 5.0, 1e-6);
    // Points on a hyperbola-like / random layout must never give NaN or an invalid ellipse.
    for (int trial = 0; trial < 500; ++trial) {
        std::vector<Point2D> r;
        const int n = 5 + trial % 12;
        for (int i = 0; i < n; ++i) r.push_back(Point2D(std::floor(rnd() * 20), std::floor(rnd() * 20)));
        const EllipseFitResult f = EllipseFitter::fit(r);
        if (f.status == kFitOk) {
            CHECK(geom::isFinite(f.ellipse.center.x) && geom::isFinite(f.ellipse.center.y));
            CHECK(f.ellipse.semiMajor >= f.ellipse.semiMinor && f.ellipse.semiMinor > 0);
        }
    }
}

// ---- rasterization ------------------------------------------------------------------------------
static bool eightConnected(const std::vector<int>& sel)
{
    // Every selected point has at least one 8-neighbour in the set (no isolated dots), unless alone.
    if (sel.size() < 2) return true;
    std::vector<char> in(kGridPointCount, 0);
    for (size_t i = 0; i < sel.size(); ++i) in[sel[i]] = 1;
    for (size_t i = 0; i < sel.size(); ++i) {
        const int c = GridModel::colOf(sel[i]), r = GridModel::rowOf(sel[i]);
        bool has = false;
        for (int dr = -1; dr <= 1; ++dr) for (int dc = -1; dc <= 1; ++dc) {
            if ((dr || dc) && c + dc >= 0 && c + dc < kGridCols && r + dr >= 0 && r + dr < kGridRows
                && in[GridModel::indexOf(c + dc, r + dr)]) has = true;
        }
        if (!has) return false;
    }
    return true;
}

static void testRasterizer()
{
    std::printf("rasterizer\n");
    CHECK(CircleRasterizer::rasterize(Circle(Point2D(5, 5), 0.0)).selectedIndices.empty());
    CHECK(!CircleRasterizer::rasterize(Circle(Point2D(5, 5), 0.0)).hasBounds);
    CHECK(CircleRasterizer::rasterize(Circle(Point2D(5, 5), -3.0)).selectedIndices.empty());
    CHECK(CircleRasterizer::rasterize(Circle(Point2D(5, 5), 1e-12)).selectedIndices.empty());
    CHECK(CircleRasterizer::rasterize(Circle(Point2D(5, 5), std::nan(""))).selectedIndices.empty());
    CHECK(CircleRasterizer::rasterize(Circle(Point2D(1e300, 5), 1e300)).selectedIndices.empty());
    CHECK(CircleRasterizer::rasterize(Circle(Point2D(-500, -500), 10)).selectedIndices.empty());   // far away
    CHECK(CircleRasterizer::rasterize(Circle(Point2D(9.5, 9.5), 500)).selectedIndices.empty());   // encloses grid

    // Integer circle: center on a grid point, r = 5 -> the 12 lattice points of the Pythagorean
    // triples (+-3,+-4),(+-4,+-3),(0,+-5),(+-5,0) are exactly on it and must all be selected.
    RasterResult r5 = CircleRasterizer::rasterize(Circle(Point2D(10, 10), 5.0));
    CHECK(r5.hasBounds);
    NEAR(r5.innerRadius, 5.0 - 0.0, 0.0 + 0.5);
    std::vector<char> in(kGridPointCount, 0);
    for (size_t i = 0; i < r5.selectedIndices.size(); ++i) in[r5.selectedIndices[i]] = 1;
    const int exact[12][2] = { {15,10},{5,10},{10,15},{10,5},{13,14},{13,6},{7,14},{7,6},{14,13},{14,7},{6,13},{6,7} };
    for (int i = 0; i < 12; ++i) CHECK(in[GridModel::indexOf(exact[i][0], exact[i][1])]);
    CHECK(eightConnected(r5.selectedIndices));

    // Property test over many random circles (center NOT on the lattice, partly outside allowed):
    //  1. every selected point is within the radial tolerance
    //  2. inner/outer radii are the true min/max and bracket the selected distances
    //  3. result is 8-connected when the circle lies completely inside the grid
    //  4. no gaps: every sampled point on the circle has a selected point within 1.5 grid units (measured worst case over 300k circles: 1.43)
    //  5. no spurious points: the total is O(circumference), never "all points inside the circle"
    int gapFailures = 0, connFailures = 0;
    for (int trial = 0; trial < 5000; ++trial) {
        const double cx = 2 + rnd() * 15, cy = 2 + rnd() * 15;
        const double maxR = std::min(std::min(cx, 19 - cx), std::min(cy, 19 - cy));
        const double r = 0.6 + rnd() * std::max(0.01, maxR - 0.6);
        const Circle c(Point2D(cx, cy), r);
        const RasterResult res = CircleRasterizer::rasterize(c);
        double mn = 1e9, mx = -1e9;
        for (size_t i = 0; i < res.selectedIndices.size(); ++i) {
            const double d = distance(GridModel::position(res.selectedIndices[i]), c.center);
            CHECK(std::fabs(d - r) <= 0.5 + 1e-9);
            mn = std::min(mn, d); mx = std::max(mx, d);
        }
        if (res.hasBounds) { NEAR(res.innerRadius, mn, 1e-12); NEAR(res.outerRadius, mx, 1e-12); CHECK(res.innerRadius <= res.outerRadius); }
        CHECK(res.selectedIndices.size() <= static_cast<size_t>(8.0 * r + 8));
        if (!eightConnected(res.selectedIndices)) ++connFailures;
        for (int s = 0; s < 180; ++s) {
            const double t = 2 * kPi * s / 180;
            const Point2D p(cx + r * std::cos(t), cy + r * std::sin(t));
            double best = 1e9;
            for (size_t i = 0; i < res.selectedIndices.size(); ++i)
                best = std::min(best, distance(GridModel::position(res.selectedIndices[i]), p));
            if (best > 1.5) { ++gapFailures; break; }
        }
    }
    CHECK(gapFailures == 0);
    CHECK(connFailures == 0);

    // Partly outside the grid: must not crash and must stay inside the grid.
    for (int trial = 0; trial < 2000; ++trial) {
        const Circle c(Point2D(-10 + rnd() * 40, -10 + rnd() * 40), rnd() * 30);
        const RasterResult res = CircleRasterizer::rasterize(c);
        for (size_t i = 0; i < res.selectedIndices.size(); ++i)
            CHECK(res.selectedIndices[i] >= 0 && res.selectedIndices[i] < kGridPointCount);
    }
}

int main()
{
    testSolver();
    testGrid();
    testCircleFit();
    testEllipseFit();
    testRasterizer();
    std::printf("\n%d checks, %d failed\n", g_checks, g_failed);
    return g_failed == 0 ? 0 : 1;
}
