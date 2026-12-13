#include "MyCanvas.h"
#include <iostream>
#include <sstream>
#include <iomanip>
#include <cstdlib>

MyCanvas::MyCanvas()
: _state(kIdle)
{
}

MyCanvas::~MyCanvas()
{
}

void MyCanvas::beginCircle(int x, int y)
{
    // New circle: forget the previous result and turn every point gray again.
    _grid.reset();
    _result = RasterResult();
    _circle.center = mouseToGrid(x, y);   // exact position - deliberately NOT snapped to a grid point
    _circle.radius = 0.0;                 // kept in floating point until the moment of drawing
    _state = kDragging;
    setWindowTitle("Problem 1 - drag to set the radius");
}

void MyCanvas::updateRadius(int x, int y)
{
    _circle.radius = geom::distance(mouseToGrid(x, y), _circle.center);
}

void MyCanvas::finishCircle()
{
    _state = kShowingResult;               // the live preview is replaced by the final drawing
    _result = CircleRasterizer::rasterize(_circle);
    for (size_t i = 0; i < _result.selectedIndices.size(); ++i) {
        _grid.setSelected(_result.selectedIndices[i], true);
    }
    reportResult();
}

void MyCanvas::reportResult()
{
    std::ostringstream msg;
    msg << std::fixed << std::setprecision(2);
    if (_result.hasBounds) {
        msg << "Problem 1 - r=" << _circle.radius << ", selected=" << _result.selectedIndices.size()
            << ", inner r=" << _result.innerRadius << ", outer r=" << _result.outerRadius
            << " (grid units)";
    } else {
        msg << "Problem 1 - no grid point lies close enough to this circle (r=" << _circle.radius << ")";
    }
    setWindowTitle(msg.str());
    std::cout << msg.str() << std::endl;
}

void MyCanvas::onMouseButton(int button, int state, int x, int y)
{
    updateLayout();
    if (button == GLUT_LEFT_BUTTON) {
        if (state == GLUT_DOWN) {
            beginCircle(x, y);
        } else if (state == GLUT_UP && _state == kDragging) {
            updateRadius(x, y);
            finishCircle();
        }
    }
    refresh();
}

void MyCanvas::onMouseMotion(int x, int y)
{
    if (_state == kDragging) {
        updateLayout();
        updateRadius(x, y);
        refresh();
    }
}

void MyCanvas::onKeyboard(unsigned char key, int, int)
{
    if (key == 27) { // ESC
        exit(0);
    }
}

void MyCanvas::drawOverlay()
{
    static const GLubyte kBlue[3] = { 0, 0, 255 };
    static const GLubyte kRed[3]  = { 255, 0, 0 };
    if (_state == kIdle || _circle.radius <= 0.0) {
        return;   // nothing to draw (also covers a click without drag: zero radius)
    }
    // Original circle: blue, thick (live preview while dragging, final drawing afterwards).
    drawGridCircle(_circle, kBlue[0], kBlue[1], kBlue[2], kThickLine);
    if (_state == kShowingResult && _result.hasBounds) {
        // Inner and outer circles share the ORIGINAL center: red, thin.
        drawGridCircle(geom::Circle(_circle.center, _result.innerRadius), kRed[0], kRed[1], kRed[2], kThinLine);
        drawGridCircle(geom::Circle(_circle.center, _result.outerRadius), kRed[0], kRed[1], kRed[2], kThinLine);
    }
}
