#ifndef GridCanvas_h
#define GridCanvas_h

#include "Canvas.h"
#include "GridModel.h"
#include "GridMapper.h"

//! GridCanvas is the application layer shared by Problem 1 and Problem 2. It owns the grid state
//! (GridModel) and the pixel<->grid transform (GridMapper) and implements the common rendering
//! sequence as a template method:
//!     clear -> base grid points (gray) -> selected points (blue) -> drawOverlay() -> swap buffers
//! Subclasses only add input handling and the problem-specific overlay (circles, ellipse).
class GridCanvas : public Canvas
{
public:
    GridCanvas();
    virtual ~GridCanvas();
    //! Final: guarantees the same, consistent drawing order for both programs.
    void display() override;

protected:
    //! Draw problem-specific shapes on top of the grid.
    virtual void drawOverlay() = 0;

    //! Bring the mapper in line with the current window size (call at the start of event handlers).
    void updateLayout();
    //! Mouse pixel position -> grid space (floating point, never snapped).
    geom::Point2D mouseToGrid(int x, int y) const;
    //! Find the grid point under the mouse. False when the click is not close enough to any point.
    bool pickPoint(int x, int y, int& index) const;

    //! Draw shapes given in grid space. The thickness is applied only for this call.
    void drawGridCircle(const geom::Circle& circle, GLubyte r, GLubyte g, GLubyte b, GLfloat lineWidth);
    void drawGridEllipse(const geom::Ellipse& ellipse, GLubyte r, GLubyte g, GLubyte b, GLfloat lineWidth);

    //! Shared appearance constants (kept in one place instead of scattered literals).
    static const GLfloat kThinLine;
    static const GLfloat kThickLine;

    GridModel  _grid;
    GridMapper _mapper;

private:
    void drawGridPoints();
};

#endif // GridCanvas_h
