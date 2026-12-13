#include "CircleFitter.h"
#include "LinearSolver.h"
#include <cmath>
#include <algorithm>

using geom::Point2D;

namespace {

const double kDuplicateTolerance = 1e-12;   // points closer than this count as the same point
const double kMaxRelativeRadius  = 1e6;     // radius / data spread above this => practically a line
const int    kMaxRefineIterations = 25;
const double kRefineStepTolerance = 1e-13;

//! Remove repeated points: duplicates carry no extra geometric information and would let two
//! coincident points + one other point look like "three points".
std::vector<Point2D> removeDuplicates(const std::vector<Point2D>& in)
{
    std::vector<Point2D> out;
    for (size_t i = 0; i < in.size(); ++i) {
        bool seen = false;
        for (size_t j = 0; j < out.size() && !seen; ++j) {
            seen = geom::distance(in[i], out[j]) <= kDuplicateTolerance;
        }
        if (!seen) {
            out.push_back(in[i]);
        }
    }
    return out;
}

double rmsResidual(const std::vector<Point2D>& pts, double a, double b, double r)
{
    double sum = 0.0;
    for (size_t i = 0; i < pts.size(); ++i) {
        const double e = std::sqrt((pts[i].x - a) * (pts[i].x - a) + (pts[i].y - b) * (pts[i].y - b)) - r;
        sum += e * e;
    }
    return std::sqrt(sum / pts.size());
}

//! Gauss-Newton refinement of (a,b,r) on the geometric residuals d_i - r.
void refineGeometric(const std::vector<Point2D>& pts, double& a, double& b, double& r)
{
    double ca = a, cb = b, cr = r;
    const double startRms = rmsResidual(pts, ca, cb, cr);
    for (int iter = 0; iter < kMaxRefineIterations; ++iter) {
        std::vector<double> jtj(9, 0.0), jtr(3, 0.0), step;
        for (size_t i = 0; i < pts.size(); ++i) {
            const double dx = pts[i].x - ca, dy = pts[i].y - cb;
            const double d = std::sqrt(dx * dx + dy * dy);
            if (d < 1e-12) {
                continue;                       // point at the center: gradient undefined, skip
            }
            const double res = d - cr;
            const double j[3] = { -dx / d, -dy / d, -1.0 };   // d(res)/d(a,b,r)
            for (int p = 0; p < 3; ++p) {
                jtr[p] += j[p] * res;
                for (int q = 0; q < 3; ++q) {
                    jtj[p * 3 + q] += j[p] * j[q];
                }
            }
        }
        for (int p = 0; p < 3; ++p) {
            jtr[p] = -jtr[p];
        }
        if (!geom::solveLinearSystem(jtj, jtr, 3, step)) {
            break;
        }
        ca += step[0]; cb += step[1]; cr += step[2];
        if (std::fabs(step[0]) + std::fabs(step[1]) + std::fabs(step[2]) < kRefineStepTolerance) {
            break;
        }
    }
    // Keep the refinement only if it is valid and really better.
    if (geom::isFinite(ca) && geom::isFinite(cb) && geom::isFinite(cr) && cr > 0.0 &&
        rmsResidual(pts, ca, cb, cr) <= startRms) {
        a = ca; b = cb; r = cr;
    }
}

} // namespace

const char* describeFitStatus(FitStatus status)
{
    switch (status) {
    case kFitOk:           return "fit successful";
    case kFitTooFewPoints: return "not enough distinct points selected";
    case kFitCollinear:    return "points are (nearly) collinear - no unique shape";
    case kFitUnstable:     return "numerically unstable - the points do not define a valid shape";
    case kFitNotEllipse:   return "the best-fit conic is not an ellipse";
    }
    return "unknown";
}

CircleFitResult CircleFitter::fit(const std::vector<Point2D>& input)
{
    CircleFitResult result;
    const std::vector<Point2D> pts = removeDuplicates(input);
    if (pts.size() < 3) {
        result.status = kFitTooFewPoints;
        return result;
    }
    const double n = static_cast<double>(pts.size());

    // --- Conditioning: move the centroid to the origin and scale to unit RMS spread. ----------
    // The normal equations contain 4th powers of the coordinates, so working with raw values
    // squares the condition number. Normalising keeps the 3x3 system well scaled.
    Point2D centroid;
    for (size_t i = 0; i < pts.size(); ++i) {
        centroid.x += pts[i].x / n;
        centroid.y += pts[i].y / n;
    }
    double spread = 0.0;
    for (size_t i = 0; i < pts.size(); ++i) {
        spread += (pts[i].x - centroid.x) * (pts[i].x - centroid.x) +
                  (pts[i].y - centroid.y) * (pts[i].y - centroid.y);
    }
    spread = std::sqrt(spread / n);
    if (!(spread > kDuplicateTolerance)) {
        result.status = kFitTooFewPoints;
        return result;
    }
    std::vector<Point2D> q(pts.size());
    for (size_t i = 0; i < pts.size(); ++i) {
        q[i] = Point2D((pts[i].x - centroid.x) / spread, (pts[i].y - centroid.y) / spread);
    }

    // --- Stage 1: algebraic least squares  x^2 + y^2 + A x + B y + C = 0 ----------------------
    double sx = 0, sy = 0, sxx = 0, sxy = 0, syy = 0, sz = 0, sxz = 0, syz = 0;
    for (size_t i = 0; i < q.size(); ++i) {
        const double x = q[i].x, y = q[i].y, z = x * x + y * y;
        sx += x; sy += y; sxx += x * x; sxy += x * y; syy += y * y;
        sz += z; sxz += x * z; syz += y * z;
    }
    std::vector<double> normal(9), rhs(3), sol;
    const double m[9] = { sxx, sxy, sx,
                          sxy, syy, sy,
                          sx,  sy,  n };
    normal.assign(m, m + 9);
    rhs[0] = -sxz; rhs[1] = -syz; rhs[2] = -sz;
    if (!geom::solveLinearSystem(normal, rhs, 3, sol, 1e-10)) {
        result.status = kFitCollinear;     // singular normal matrix <=> points on a line
        return result;
    }
    double a = -sol[0] / 2.0;
    double b = -sol[1] / 2.0;
    const double r2 = a * a + b * b - sol[2];     // = (A^2+B^2)/4 - C
    if (!geom::isFinite(r2) || r2 <= 0.0) {
        result.status = kFitUnstable;
        return result;
    }
    double r = std::sqrt(r2);
    if (!geom::isFinite(r) || r > kMaxRelativeRadius) {
        result.status = kFitCollinear;     // astronomically large circle == a straight line
        return result;
    }

    // --- Stage 2: polish on the geometric error --------------------------------------------
    refineGeometric(q, a, b, r);

    // --- Undo the normalisation -------------------------------------------------------------
    result.circle.center = Point2D(a * spread + centroid.x, b * spread + centroid.y);
    result.circle.radius = r * spread;
    if (!geom::isFinite(result.circle.center.x) || !geom::isFinite(result.circle.center.y) ||
        !geom::isFinite(result.circle.radius) || result.circle.radius <= 0.0) {
        result.status = kFitUnstable;
        return result;
    }
    result.rmsError = rmsResidual(pts, result.circle.center.x, result.circle.center.y, result.circle.radius);
    result.status = kFitOk;
    return result;
}
