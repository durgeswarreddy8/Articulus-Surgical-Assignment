#ifndef CircleRasterizer_h
#define CircleRasterizer_h

#include <vector>
#include "Geometry.h"

//! Result of rasterizing one circle onto the grid.
struct RasterResult
{
    std::vector<int> selectedIndices;   //!< grid points that represent the circle (GridModel indices)
    bool   hasBounds;                   //!< false when nothing was selected (no inner/outer circle)
    double innerRadius;                 //!< min distance from the circle center to a selected point
    double outerRadius;                 //!< max distance from the circle center to a selected point
    RasterResult() : hasBounds(false), innerRadius(0.0), outerRadius(0.0) {}
};

//! Selects the grid points that best represent a user-defined circle.
//!
//! Everything is computed in grid space (neighbouring points are 1.0 apart), so the module has no
//! dependency on pixels, OpenGL or window size. See Documentation/Algorithm_Explanation.md.
class CircleRasterizer
{
public:
    //! Largest allowed radial error |distance(point, center) - radius| of a selected point,
    //! in grid units. Half a grid step is the best any rasterization can guarantee.
    static double maxRadialError();

    //! Rasterize a circle given in grid space.
    //! The circle may be partly or fully outside the grid; radius <= 0 or a non-finite circle
    //! simply yields an empty result.
    static RasterResult rasterize(const geom::Circle& circle);
};

#endif // CircleRasterizer_h
