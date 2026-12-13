#ifndef GridModel_h
#define GridModel_h

#include <vector>
#include "Geometry.h"

//! Grid dimensions live in exactly one place. The grid has kGridCols x kGridRows points, spaced
//! exactly 1.0 apart in *grid space* (see GridMapper for the pixel mapping).
const int kGridCols = 20;
const int kGridRows = 20;
const int kGridPointCount = kGridCols * kGridRows;

//! GridModel stores the logical state of the 20x20 grid: which points are selected.
//!
//! It works purely in *grid space*: point (col,row) sits at grid coordinates (col,row), the
//! distance between neighbours is 1.0, and +row points down (same orientation as the canvas).
//! It knows nothing about pixels, so window resizes never touch the model.
class GridModel
{
public:
    GridModel();
    //! Deselect every point (all points become gray).
    void reset();

    //! Linear index of the point at (col,row): row * kGridCols + col.
    static int indexOf(int col, int row);
    static int colOf(int index);
    static int rowOf(int index);
    //! Position of a point in grid space.
    static geom::Point2D position(int index);

    bool isSelected(int index) const;
    void setSelected(int index, bool selected);
    //! Flip a point between gray (unselected) and blue (selected).
    void toggle(int index);

    int selectedCount() const;
    std::vector<int> selectedIndices() const;
    //! Grid-space positions of all selected points (input for the fitting algorithms).
    std::vector<geom::Point2D> selectedPositions() const;

    //! Find the grid point closest to a grid-space location.
    //! Because the grid is regular this is an O(1) rounding operation instead of an O(400) scan.
    //! \param gridPos      Location in grid space.
    //! \param maxDistance  The point is only returned if it lies within this grid-space distance.
    //! \param index        Receives the point index when the function returns true.
    //! \return false if no grid point is close enough (a click "between" or far from points).
    static bool pickNearest(const geom::Point2D& gridPos, double maxDistance, int& index);

private:
    std::vector<char> _selected;   // one flag per point, indexed by indexOf()
};

#endif // GridModel_h
