#include "GridMapper.h"
#include "GridModel.h"
#include <algorithm>

namespace {
    //! Free space left around the grid, as a fraction of the shorter window side (each side).
    const double kMarginFraction = 0.10;
    //! Lower bound that keeps the transform invertible for a degenerate (minimised) window.
    const double kMinSpacing = 1e-3;
}

GridMapper::GridMapper()
: _spacing(1.0)
, _originX(0.0)
, _originY(0.0)
{
}

void GridMapper::setCanvasSize(double width, double height)
{
    const double side = std::min(width, height);
    const double usable = side * (1.0 - 2.0 * kMarginFraction);
    const double spans = static_cast<double>(std::max(kGridCols, kGridRows) - 1);
    _spacing = std::max(usable / spans, kMinSpacing);
    // Center the (kGridCols-1) x (kGridRows-1) lattice inside the canvas.
    _originX = (width  - _spacing * (kGridCols - 1)) * 0.5;
    _originY = (height - _spacing * (kGridRows - 1)) * 0.5;
}

geom::Point2D GridMapper::gridToCanvas(const geom::Point2D& g) const
{
    return geom::Point2D(_originX + g.x * _spacing, _originY + g.y * _spacing);
}

geom::Point2D GridMapper::canvasToGrid(const geom::Point2D& c) const
{
    return geom::Point2D((c.x - _originX) / _spacing, (c.y - _originY) / _spacing);
}
