#ifndef GridMapper_h
#define GridMapper_h

#include "Geometry.h"

//! GridMapper converts between the two logical spaces of the application:
//!   - canvas space: pixels, origin top-left, Y down (what the mouse and the Canvas class use)
//!   - grid space:   the 20x20 lattice, neighbouring points exactly 1.0 apart
//!
//! All geometry (circle drawn by the user, rasterization, fitting) is computed in grid space, so
//! results do not depend on window size. The mapper recomputes its layout whenever the canvas size
//! changes and always keeps the grid centered with a margin around it.
class GridMapper
{
public:
    GridMapper();
    //! Recompute the layout for a canvas of the given size in pixels.
    void setCanvasSize(double width, double height);
    //! Distance in pixels between two neighbouring grid points.
    double spacing() const { return _spacing; }
    geom::Point2D gridToCanvas(const geom::Point2D& grid) const;
    geom::Point2D canvasToGrid(const geom::Point2D& canvas) const;
    double gridLengthToCanvas(double gridLength) const { return gridLength * _spacing; }
    double canvasLengthToGrid(double canvasLength) const { return canvasLength / _spacing; }

private:
    double _spacing;   // pixels per grid unit
    double _originX;   // canvas X of grid point (0,0)
    double _originY;   // canvas Y of grid point (0,0)
};

#endif // GridMapper_h
