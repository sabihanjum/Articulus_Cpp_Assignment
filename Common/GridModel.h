#ifndef GridModel_h
#define GridModel_h

#include "GeometryUtils.h"
#include <vector>

//! Logical representation of a single grid point in (row, col) space.
struct GridPoint
{
    int row = 0;
    int col = 0;
    bool selected = false;
};

//! Manages the 20x20 grid of logical points and their selection state.
//! All coordinates exposed by GridModel are in logical grid units
//! (x = col in [0, cols-1], y = row in [0, rows-1]).
class GridModel
{
public:
    static constexpr int kDefaultRows = 20;
    static constexpr int kDefaultCols = 20;

    //! Construct a grid with the given dimensions (all points initially unselected).
    GridModel(int rows = kDefaultRows, int cols = kDefaultCols);

    int rows() const { return _rows; }
    int cols() const { return _cols; }
    int pointCount() const { return static_cast<int>(_points.size()); }

    //! Access all grid points in row-major order.
    const std::vector<GridPoint>& points() const { return _points; }

    //! Convert (row, col) to linear index, or -1 if out of bounds.
    int indexOf(int row, int col) const;

    //! Return logical coordinates (col, row) of the point at linear index.
    GeometryUtils::Point2D logicalPosition(int index) const;

    //! Set selection state by linear index (no-op if out of bounds).
    void setSelectedByIndex(int index, bool selected);

    //! Set selection state by (row, col) (no-op if out of bounds).
    void setSelected(int row, int col, bool selected);

    //! Toggle selection state by linear index. Returns the new state, or false if out of bounds.
    bool toggleSelectedByIndex(int index);

    //! Reset all grid points to unselected.
    void clearSelection();

    //! Count how many grid points are currently selected.
    int selectedCount() const;

    //! Return logical coordinates of all currently selected points.
    std::vector<GeometryUtils::Point2D> selectedGridPoints() const;

    //! Find the linear index of the nearest grid point to gridPos within maxGridDist.
    //! \return Point index in [0, pointCount()-1], or -1 if no point is within maxGridDist.
    int findNearestPointIndex(const GeometryUtils::Point2D& gridPos, double maxGridDist) const;

private:
    int _rows;
    int _cols;
    std::vector<GridPoint> _points;
};

#endif // GridModel_h
