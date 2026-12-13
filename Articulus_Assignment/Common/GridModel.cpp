#include "GridModel.h"
#include <cmath>

GridModel::GridModel()
: _selected(kGridPointCount, 0)
{
}

void GridModel::reset()
{
    _selected.assign(kGridPointCount, 0);
}

int GridModel::indexOf(int col, int row) { return row * kGridCols + col; }
int GridModel::colOf(int index)          { return index % kGridCols; }
int GridModel::rowOf(int index)          { return index / kGridCols; }

geom::Point2D GridModel::position(int index)
{
    return geom::Point2D(colOf(index), rowOf(index));
}

bool GridModel::isSelected(int index) const
{
    return index >= 0 && index < kGridPointCount && _selected[index] != 0;
}

void GridModel::setSelected(int index, bool selected)
{
    if (index >= 0 && index < kGridPointCount) {
        _selected[index] = selected ? 1 : 0;
    }
}

void GridModel::toggle(int index)
{
    if (index >= 0 && index < kGridPointCount) {
        _selected[index] = _selected[index] ? 0 : 1;
    }
}

int GridModel::selectedCount() const
{
    int count = 0;
    for (size_t i = 0; i < _selected.size(); ++i) {
        count += _selected[i] ? 1 : 0;
    }
    return count;
}

std::vector<int> GridModel::selectedIndices() const
{
    std::vector<int> result;
    for (int i = 0; i < kGridPointCount; ++i) {
        if (_selected[i]) {
            result.push_back(i);
        }
    }
    return result;
}

std::vector<geom::Point2D> GridModel::selectedPositions() const
{
    std::vector<geom::Point2D> result;
    for (int i = 0; i < kGridPointCount; ++i) {
        if (_selected[i]) {
            result.push_back(position(i));
        }
    }
    return result;
}

bool GridModel::pickNearest(const geom::Point2D& gridPos, double maxDistance, int& index)
{
    // Nearest lattice point = round each coordinate independently (the lattice is separable).
    const double colD = std::floor(gridPos.x + 0.5);
    const double rowD = std::floor(gridPos.y + 0.5);
    if (colD < 0.0 || colD > kGridCols - 1 || rowD < 0.0 || rowD > kGridRows - 1) {
        return false; // nearest lattice point would be outside the grid
    }
    const int col = static_cast<int>(colD);
    const int row = static_cast<int>(rowD);
    if (geom::distance(gridPos, geom::Point2D(col, row)) > maxDistance) {
        return false;
    }
    index = indexOf(col, row);
    return true;
}
