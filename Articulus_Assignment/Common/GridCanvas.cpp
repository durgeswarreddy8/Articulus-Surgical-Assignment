#include "GridCanvas.h"

namespace {
    const GLfloat kUnselectedPointSize = 10.0f;
    const GLfloat kSelectedPointSize   = 12.0f;
    //! A click selects a point only if it lands within this many grid units of it.
    //! 0.4 > half the drawn point size, so clicking on the dot always works, while clicks in the
    //! empty middle of a cell (0.5 away) are ignored instead of picking an arbitrary neighbour.
    const double kPickRadius = 0.4;
}

const GLfloat GridCanvas::kThinLine  = 1.3f;   // same width the starter framework uses
const GLfloat GridCanvas::kThickLine = 3.5f;

GridCanvas::GridCanvas()
{
}

GridCanvas::~GridCanvas()
{
}

void GridCanvas::updateLayout()
{
    _mapper.setCanvasSize(_width, _height);
}

void GridCanvas::display()
{
    updateLayout();
    clear();
    drawGridPoints();
    drawOverlay();
    swapBuffers();
}

void GridCanvas::drawGridPoints()
{
    // Pass 1: unselected (gray). Pass 2: selected (blue) so a selected point is never hidden.
    for (int pass = 0; pass < 2; ++pass) {
        const bool selectedPass = (pass == 1);
        setPointSize(selectedPass ? kSelectedPointSize : kUnselectedPointSize);
        for (int i = 0; i < kGridPointCount; ++i) {
            if (_grid.isSelected(i) != selectedPass) {
                continue;
            }
            const geom::Point2D p = _mapper.gridToCanvas(GridModel::position(i));
            const GLint px = static_cast<GLint>(p.x + 0.5);
            const GLint py = static_cast<GLint>(p.y + 0.5);
            if (selectedPass) {
                drawPoint(px, py, 0, 0, 255);       // blue
            } else {
                drawPoint(px, py, 127, 127, 127);   // gray
            }
        }
    }
    setPointSize(kUnselectedPointSize);
}

geom::Point2D GridCanvas::mouseToGrid(int x, int y) const
{
    return _mapper.canvasToGrid(geom::Point2D(x, y));
}

bool GridCanvas::pickPoint(int x, int y, int& index) const
{
    return GridModel::pickNearest(mouseToGrid(x, y), kPickRadius, index);
}

void GridCanvas::drawGridCircle(const geom::Circle& circle, GLubyte r, GLubyte g, GLubyte b, GLfloat lineWidth)
{
    const geom::Point2D c = _mapper.gridToCanvas(circle.center);
    setLineWidth(lineWidth);
    drawCircleF(c.x, c.y, _mapper.gridLengthToCanvas(circle.radius), r, g, b);
    setLineWidth(kThinLine);   // restore the default so later calls are unaffected
}

void GridCanvas::drawGridEllipse(const geom::Ellipse& e, GLubyte r, GLubyte g, GLubyte b, GLfloat lineWidth)
{
    const geom::Point2D c = _mapper.gridToCanvas(e.center);
    setLineWidth(lineWidth);
    // Grid and canvas share the same orientation (both Y down) and the mapping is a uniform
    // scale + translation, so the rotation angle carries over unchanged.
    drawEllipseF(c.x, c.y, _mapper.gridLengthToCanvas(e.semiMajor),
                 _mapper.gridLengthToCanvas(e.semiMinor), e.angle, r, g, b);
    setLineWidth(kThinLine);
}
