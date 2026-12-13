#include "GridModel.h"
#include <limits>

GridModel::GridModel(int rows, int cols)
: _rows(rows > 0 ? rows : kDefaultRows)
, _cols(cols > 0 ? cols : kDefaultCols)
{
    _points.reserve(static_cast<std::size_t>(_rows) * static_cast<std::size_t>(_cols));
    for (int r = 0; r < _rows; ++r) {
        for (int c = 0; c < _cols; ++c) {
            _points.push_back({ r, c, false });
        }
    }
}

int GridModel::indexOf(int row, int col) const
{
    if (row < 0 || row >= _rows || col < 0 || col >= _cols) {
        return -1;
    }
    return row * _cols + col;
}

GeometryUtils::Point2D GridModel::logicalPosition(int index) const
{
    const GridPoint& pt = _points.at(static_cast<std::size_t>(index));
    return { static_cast<double>(pt.col), static_cast<double>(pt.row) };
}

void GridModel::setSelectedByIndex(int index, bool selected)
{
    if (index < 0 || index >= pointCount()) {
        return;
    }
    _points[static_cast<std::size_t>(index)].selected = selected;
}

void GridModel::setSelected(int row, int col, bool selected)
{
    setSelectedByIndex(indexOf(row, col), selected);
}

bool GridModel::toggleSelectedByIndex(int index)
{
    if (index < 0 || index >= pointCount()) {
        return false;
    }
    bool& state = _points[static_cast<std::size_t>(index)].selected;
    state = !state;
    return state;
}

void GridModel::clearSelection()
{
    for (GridPoint& pt : _points) {
        pt.selected = false;
    }
}

int GridModel::selectedCount() const
{
    int count = 0;
    for (const GridPoint& pt : _points) {
        if (pt.selected) {
            ++count;
        }
    }
    return count;
}

std::vector<GeometryUtils::Point2D> GridModel::selectedGridPoints() const
{
    std::vector<GeometryUtils::Point2D> result;
    for (const GridPoint& pt : _points) {
        if (pt.selected) {
            result.push_back({ static_cast<double>(pt.col), static_cast<double>(pt.row) });
        }
    }
    return result;
}

int GridModel::findNearestPointIndex(const GeometryUtils::Point2D& gridPos, double maxGridDist) const
{
    const double maxDistSq = maxGridDist * maxGridDist;
    double bestDistSq = std::numeric_limits<double>::infinity();
    int bestIndex = -1;

    for (int i = 0; i < pointCount(); ++i) {
        const GridPoint& pt = _points[static_cast<std::size_t>(i)];
        const GeometryUtils::Point2D ptPos = { static_cast<double>(pt.col), static_cast<double>(pt.row) };
        const double dSq = GeometryUtils::distanceSquared(gridPos, ptPos);
        if (dSq < bestDistSq) {
            bestDistSq = dSq;
            bestIndex = i;
        }
    }

    return (bestIndex >= 0 && bestDistSq <= maxDistSq) ? bestIndex : -1;
}
