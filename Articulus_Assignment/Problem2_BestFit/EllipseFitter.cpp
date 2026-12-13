#include "EllipseFitter.h"
#include <cmath>
#include <algorithm>

using geom::Point2D;

namespace {

typedef double Mat3[3][3];

const double kTiny = 1e-14;

bool invert3x3(const Mat3 m, Mat3 inv)
{
    const double c00 = m[1][1] * m[2][2] - m[1][2] * m[2][1];
    const double c01 = m[1][2] * m[2][0] - m[1][0] * m[2][2];
    const double c02 = m[1][0] * m[2][1] - m[1][1] * m[2][0];
    const double det = m[0][0] * c00 + m[0][1] * c01 + m[0][2] * c02;
    double maxAbs = 0.0;
    for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) maxAbs = std::max(maxAbs, std::fabs(m[i][j]));
    if (maxAbs == 0.0 || std::fabs(det) <= 1e-12 * maxAbs * maxAbs * maxAbs) {
        return false;
    }
    inv[0][0] = c00 / det;
    inv[0][1] = (m[0][2] * m[2][1] - m[0][1] * m[2][2]) / det;
    inv[0][2] = (m[0][1] * m[1][2] - m[0][2] * m[1][1]) / det;
    inv[1][0] = c01 / det;
    inv[1][1] = (m[0][0] * m[2][2] - m[0][2] * m[2][0]) / det;
    inv[1][2] = (m[0][2] * m[1][0] - m[0][0] * m[1][2]) / det;
    inv[2][0] = c02 / det;
    inv[2][1] = (m[0][1] * m[2][0] - m[0][0] * m[2][1]) / det;
    inv[2][2] = (m[0][0] * m[1][1] - m[0][1] * m[1][0]) / det;
    return true;
}

void multiply(const Mat3 a, const Mat3 b, Mat3 out)
{
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            out[i][j] = a[i][0] * b[0][j] + a[i][1] * b[1][j] + a[i][2] * b[2][j];
        }
    }
}

//! Real roots of the characteristic polynomial of a 3x3 matrix (closed form + Newton polish).
int realEigenvalues(const Mat3 m, double roots[3])
{
    const double trace = m[0][0] + m[1][1] + m[2][2];
    const double minors = (m[0][0] * m[1][1] - m[0][1] * m[1][0]) +
                          (m[0][0] * m[2][2] - m[0][2] * m[2][0]) +
                          (m[1][1] * m[2][2] - m[1][2] * m[2][1]);
    const double det = m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1]) -
                       m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0]) +
                       m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]);
    // lambda^3 + a lambda^2 + b lambda + c = 0
    const double a = -trace, b = minors, c = -det;
    // Depressed cubic t^3 + P t + Q = 0 with lambda = t - a/3.
    const double P = b - a * a / 3.0;
    const double Q = 2.0 * a * a * a / 27.0 - a * b / 3.0 + c;
    const double disc = (Q / 2.0) * (Q / 2.0) + (P / 3.0) * (P / 3.0) * (P / 3.0);
    int count = 0;
    if (disc > 0.0) {
        const double s = std::sqrt(disc);
        roots[count++] = std::cbrt(-Q / 2.0 + s) + std::cbrt(-Q / 2.0 - s) - a / 3.0;
    } else if (P > -kTiny) {
        roots[count++] = std::cbrt(-Q) - a / 3.0;      // P ~ 0: triple root
    } else {
        const double mag = 2.0 * std::sqrt(-P / 3.0);
        double arg = 3.0 * Q / (2.0 * P) * std::sqrt(-3.0 / P);
        arg = std::max(-1.0, std::min(1.0, arg));
        const double phi = std::acos(arg) / 3.0;
        for (int k = 0; k < 3; ++k) {
            roots[count++] = mag * std::cos(phi - 2.0 * geom::kPi * k / 3.0) - a / 3.0;
        }
    }
    for (int i = 0; i < count; ++i) {              // two Newton steps remove cancellation noise
        for (int it = 0; it < 2; ++it) {
            const double l = roots[i];
            const double f  = ((l + a) * l + b) * l + c;
            const double df = (3.0 * l + 2.0 * a) * l + b;
            if (std::fabs(df) > kTiny) roots[i] = l - f / df;
        }
    }
    return count;
}

//! Unit vector in the null space of (m - lambda I): cross product of the two most independent rows.
bool eigenvectorFor(const Mat3 m, double lambda, double v[3])
{
    double rows[3][3];
    for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) rows[i][j] = m[i][j] - (i == j ? lambda : 0.0);
    double best[3] = { 0, 0, 0 };
    double bestNorm = 0.0;
    for (int i = 0; i < 3; ++i) {
        const int j = (i + 1) % 3;
        const double cx = rows[i][1] * rows[j][2] - rows[i][2] * rows[j][1];
        const double cy = rows[i][2] * rows[j][0] - rows[i][0] * rows[j][2];
        const double cz = rows[i][0] * rows[j][1] - rows[i][1] * rows[j][0];
        const double norm = std::sqrt(cx * cx + cy * cy + cz * cz);
        if (norm > bestNorm) { bestNorm = norm; best[0] = cx; best[1] = cy; best[2] = cz; }
    }
    if (bestNorm < kTiny) return false;
    for (int i = 0; i < 3; ++i) v[i] = best[i] / bestNorm;
    return true;
}

} // namespace

EllipseFitResult EllipseFitter::fit(const std::vector<Point2D>& input)
{
    EllipseFitResult result;

    // Remove duplicates (same rule as the circle fitter).
    std::vector<Point2D> pts;
    for (size_t i = 0; i < input.size(); ++i) {
        bool seen = false;
        for (size_t j = 0; j < pts.size() && !seen; ++j) seen = geom::distance(input[i], pts[j]) <= 1e-12;
        if (!seen) pts.push_back(input[i]);
    }
    if (pts.size() < 5) {
        result.status = kFitTooFewPoints;
        return result;
    }
    const double n = static_cast<double>(pts.size());

    // Normalise: centroid to origin, unit RMS spread (the design matrix holds 4th powers).
    Point2D centroid;
    for (size_t i = 0; i < pts.size(); ++i) { centroid.x += pts[i].x / n; centroid.y += pts[i].y / n; }
    double spread = 0.0;
    for (size_t i = 0; i < pts.size(); ++i) {
        spread += (pts[i].x - centroid.x) * (pts[i].x - centroid.x) + (pts[i].y - centroid.y) * (pts[i].y - centroid.y);
    }
    spread = std::sqrt(spread / n);
    if (!(spread > 1e-12)) { result.status = kFitTooFewPoints; return result; }

    // Scatter matrices of D1 = [x^2, xy, y^2] (quadratic part) and D2 = [x, y, 1] (linear part).
    Mat3 S1 = {{0,0,0},{0,0,0},{0,0,0}}, S2 = {{0,0,0},{0,0,0},{0,0,0}}, S3 = {{0,0,0},{0,0,0},{0,0,0}};
    for (size_t k = 0; k < pts.size(); ++k) {
        const double x = (pts[k].x - centroid.x) / spread, y = (pts[k].y - centroid.y) / spread;
        const double d1[3] = { x * x, x * y, y * y };
        const double d2[3] = { x, y, 1.0 };
        for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) {
            S1[i][j] += d1[i] * d1[j];
            S2[i][j] += d1[i] * d2[j];
            S3[i][j] += d2[i] * d2[j];
        }
    }
    Mat3 S3inv;
    if (!invert3x3(S3, S3inv)) {
        result.status = kFitCollinear;     // S3 = D2^T D2 is singular exactly when points are collinear
        return result;
    }
    // T = -S3^-1 S2^T maps the quadratic coefficients a1 to the linear ones: a2 = T a1.
    Mat3 S2t, T, S2T, M, Mred;
    for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) S2t[i][j] = S2[j][i];
    multiply(S3inv, S2t, T);
    for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) T[i][j] = -T[i][j];
    multiply(S2, T, S2T);
    for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) M[i][j] = S1[i][j] + S2T[i][j];
    // Premultiply by the inverse of the constraint matrix C1 (4AC - B^2 = 1):
    // C1^-1 = [[0,0,.5],[0,-1,0],[.5,0,0]]
    for (int j = 0; j < 3; ++j) {
        Mred[0][j] = 0.5 * M[2][j];
        Mred[1][j] = -M[1][j];
        Mred[2][j] = 0.5 * M[0][j];
    }

    // Among the eigenvectors of Mred exactly one satisfies 4AC - B^2 > 0: that is the ellipse.
    double lambdas[3];
    const int count = realEigenvalues(Mred, lambdas);
    double a1[3] = { 0, 0, 0 };
    double bestCond = 0.0;
    for (int i = 0; i < count; ++i) {
        double v[3];
        if (!eigenvectorFor(Mred, lambdas[i], v)) continue;
        const double cond = 4.0 * v[0] * v[2] - v[1] * v[1];
        if (cond > bestCond) { bestCond = cond; a1[0] = v[0]; a1[1] = v[1]; a1[2] = v[2]; }
    }
    if (!(bestCond > 1e-12)) {
        result.status = kFitNotEllipse;
        return result;
    }
    double a2[3];
    for (int i = 0; i < 3; ++i) a2[i] = T[i][0] * a1[0] + T[i][1] * a1[1] + T[i][2] * a1[2];
    const double A = a1[0], B = a1[1], C = a1[2], D = a2[0], E = a2[1], F = a2[2];

    // --- Conic -> geometric parameters (in normalised coordinates) ----------------------------
    const double det = 4.0 * A * C - B * B;               // > 0 for an ellipse
    const double cx = (B * E - 2.0 * C * D) / det;        // solves [2A B; B 2C][cx cy]^T = [-D -E]^T
    const double cy = (B * D - 2.0 * A * E) / det;
    const double k  = -(F + 0.5 * (D * cx + E * cy));     // Q(x', y') = k at the shifted origin
    const double mean = 0.5 * (A + C);
    const double rad  = std::sqrt(0.25 * (A - C) * (A - C) + 0.25 * B * B);
    const double lamBig = mean + rad, lamSmall = mean - rad;   // eigenvalues of [[A,B/2],[B/2,C]]
    if (!geom::isFinite(k) || !geom::isFinite(det) || lamBig == 0.0 || lamSmall == 0.0 ||
        k / lamBig <= 0.0 || k / lamSmall <= 0.0) {
        result.status = kFitUnstable;                     // imaginary / degenerate ellipse
        return result;
    }
    // theta = 0.5*atan2(B, A-C) is the direction of the eigenvector of the LARGER eigenvalue,
    // i.e. the direction along which the ellipse is shortest.
    double theta = 0.5 * std::atan2(B, A - C);
    const double alongTheta = std::sqrt(k / lamBig);
    const double perpendicular = std::sqrt(k / lamSmall);
    double major = perpendicular, minor = alongTheta, angle = theta + geom::kPi / 2.0;
    if (alongTheta > perpendicular) { major = alongTheta; minor = perpendicular; angle = theta; }
    while (angle < 0.0) angle += geom::kPi;
    while (angle >= geom::kPi) angle -= geom::kPi;

    result.ellipse.center = Point2D(cx * spread + centroid.x, cy * spread + centroid.y);
    result.ellipse.semiMajor = major * spread;
    result.ellipse.semiMinor = minor * spread;
    result.ellipse.angle = angle;
    if (!geom::isFinite(result.ellipse.center.x) || !geom::isFinite(result.ellipse.center.y) ||
        !geom::isFinite(result.ellipse.semiMajor) || !geom::isFinite(result.ellipse.semiMinor) ||
        result.ellipse.semiMinor <= 0.0) {
        result.status = kFitUnstable;
        return result;
    }
    result.status = kFitOk;
    return result;
}
