#include "CircleRasterizer.h"
#include "GridModel.h"
#include <cmath>
#include <algorithm>

namespace {

const double kEpsilon = 1e-9;

//! Radial error of lattice point (col,row) with respect to the circle.
double radialError(const geom::Circle& c, int col, int row)
{
    return std::fabs(geom::distance(geom::Point2D(col, row), c.center) - c.radius);
}

//! Mark the lattice point on a line (a column or a row of the grid) that is closest to `coord`,
//! the position where the circle crosses that line, if it is within the allowed error.
//! \param fixed        Column index (when sweepColumns) or row index (otherwise).
//! \param crossing     Grid-space coordinate along the line where the circle crosses it.
void markNearestOnLine(const geom::Circle& c, bool sweepColumns, int fixed, double crossing,
                       std::vector<char>& marked)
{
    const int limit = sweepColumns ? kGridRows : kGridCols;
    // Only the two lattice neighbours of the crossing can be the nearest point on the line.
    const int lo = static_cast<int>(std::floor(crossing));
    int best = -1;
    double bestError = 0.0;
    for (int candidate = lo; candidate <= lo + 1; ++candidate) {
        if (candidate < 0 || candidate >= limit) {
            continue;
        }
        const double e = sweepColumns ? radialError(c, fixed, candidate)
                                      : radialError(c, candidate, fixed);
        if (best < 0 || e < bestError) {
            best = candidate;
            bestError = e;
        }
    }
    if (best >= 0 && bestError <= CircleRasterizer::maxRadialError() + kEpsilon) {
        const int idx = sweepColumns ? GridModel::indexOf(fixed, best) : GridModel::indexOf(best, fixed);
        marked[idx] = 1;
    }
}

} // namespace

double CircleRasterizer::maxRadialError()
{
    return 0.5;
}

RasterResult CircleRasterizer::rasterize(const geom::Circle& circle)
{
    RasterResult result;
    if (!geom::isFinite(circle.radius) || !geom::isFinite(circle.center.x) ||
        !geom::isFinite(circle.center.y) || circle.radius < kEpsilon) {
        return result;
    }
    const double r  = circle.radius;
    const double cx = circle.center.x;
    const double cy = circle.center.y;
    // The circle is split at +/-45 degrees: where it is "flat" (|dx| <= r/sqrt2) every grid
    // COLUMN crosses it once per half and we take the nearest point in that column; where it is
    // "steep" every grid ROW crosses it and we take the nearest point in that row. Using the
    // fast-axis sweep in each region gives exactly one point per step (a thin, 8-connected
    // digital circle without gaps or double-thick spots).
    const double flatLimit = r / std::sqrt(2.0) + kEpsilon;

    std::vector<char> marked(kGridPointCount, 0);

    for (int col = 0; col < kGridCols; ++col) {
        const double dx = col - cx;
        if (std::fabs(dx) > flatLimit) {
            continue;                                  // steep part: handled by the row sweep
        }
        const double h = std::sqrt(std::max(0.0, r * r - dx * dx));   // |dy| at the crossing
        markNearestOnLine(circle, true, col, cy - h, marked);          // upper crossing
        markNearestOnLine(circle, true, col, cy + h, marked);          // lower crossing
    }
    for (int row = 0; row < kGridRows; ++row) {
        const double dy = row - cy;
        if (std::fabs(dy) > flatLimit) {
            continue;                                  // flat part: handled by the column sweep
        }
        const double w = std::sqrt(std::max(0.0, r * r - dy * dy));
        markNearestOnLine(circle, false, row, cx - w, marked);         // left crossing
        markNearestOnLine(circle, false, row, cx + w, marked);         // right crossing
    }

    // Very small circles (diameter below ~1.4 grid steps) may not be crossed by any grid line
    // inside their 45-degree sectors, so the sweeps find nothing. Fall back to a plain threshold
    // on the radial error for them (cheap: only reached when the sweeps selected nothing).
    if (std::find(marked.begin(), marked.end(), static_cast<char>(1)) == marked.end()) {
        for (int i = 0; i < kGridPointCount; ++i) {
            const geom::Point2D p = GridModel::position(i);
            if (std::fabs(geom::distance(p, circle.center) - r) <= CircleRasterizer::maxRadialError() + kEpsilon) {
                marked[i] = 1;
            }
        }
    }

    // Collect results and the inner/outer radii in one pass.
    double minDist = 0.0, maxDist = 0.0;
    for (int i = 0; i < kGridPointCount; ++i) {
        if (!marked[i]) {
            continue;
        }
        const double d = geom::distance(GridModel::position(i), circle.center);
        if (result.selectedIndices.empty()) {
            minDist = maxDist = d;
        } else {
            minDist = std::min(minDist, d);
            maxDist = std::max(maxDist, d);
        }
        result.selectedIndices.push_back(i);
    }
    if (!result.selectedIndices.empty()) {
        result.hasBounds   = true;
        result.innerRadius = minDist;
        result.outerRadius = maxDist;
    }
    return result;
}
