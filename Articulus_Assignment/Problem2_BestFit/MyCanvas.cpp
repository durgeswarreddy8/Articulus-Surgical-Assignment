#include "MyCanvas.h"
#include <iostream>
#include <sstream>
#include <iomanip>
#include <cstdlib>

MyCanvas::MyCanvas()
: _shape(kNoShape)
{
}

MyCanvas::~MyCanvas()
{
}

void MyCanvas::report(const std::string& message)
{
    setWindowTitle(message);
    std::cout << message << std::endl;
}

void MyCanvas::generateCircle()
{
    _shape = kNoShape;
    const std::vector<geom::Point2D> pts = _grid.selectedPositions();   // grid space
    const CircleFitResult fit = CircleFitter::fit(pts);
    std::ostringstream msg;
    msg << std::fixed << std::setprecision(3);
    if (fit.status == kFitOk) {
        _circle = fit.circle;
        _shape = kCircleShape;
        msg << "Best-fit circle: center (" << _circle.center.x << ", " << _circle.center.y
            << "), r=" << _circle.radius << ", rms error=" << fit.rmsError << " (grid units)";
    } else {
        msg << "Circle fit failed (" << pts.size() << " points selected): " << describeFitStatus(fit.status);
    }
    report(msg.str());
}

void MyCanvas::generateEllipse()
{
    _shape = kNoShape;
    const std::vector<geom::Point2D> pts = _grid.selectedPositions();
    const EllipseFitResult fit = EllipseFitter::fit(pts);
    std::ostringstream msg;
    msg << std::fixed << std::setprecision(3);
    if (fit.status == kFitOk) {
        _ellipse = fit.ellipse;
        _shape = kEllipseShape;
        msg << "Best-fit ellipse: center (" << _ellipse.center.x << ", " << _ellipse.center.y
            << "), axes " << _ellipse.semiMajor << " x " << _ellipse.semiMinor
            << ", angle " << _ellipse.angle * 180.0 / geom::kPi << " deg";
    } else {
        msg << "Ellipse fit failed (" << pts.size() << " points selected, need 5): " << describeFitStatus(fit.status);
    }
    report(msg.str());
}

void MyCanvas::clearGrid()
{
    _grid.reset();
    _shape = kNoShape;
    report("Problem 2 - click grid points, G = circle, E = ellipse, C = clear");
}

void MyCanvas::onMouseButton(int button, int state, int x, int y)
{
    updateLayout();
    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
        int index = 0;
        if (pickPoint(x, y, index)) {
            _grid.toggle(index);
            // The selection changed, so a previously fitted shape no longer describes it.
            _shape = kNoShape;
        }
    }
    refresh();
}

void MyCanvas::onKeyboard(unsigned char key, int, int)
{
    switch (key) {
    case 'g': case 'G': generateCircle();  break;
    case 'e': case 'E': generateEllipse(); break;
    case 'c': case 'C': clearGrid();       break;
    case 27: exit(0); break; // ESC
    default: break;
    }
    refresh();
}

void MyCanvas::drawOverlay()
{
    // Fitted shape in red; the selected (blue) points are already drawn by GridCanvas.
    if (_shape == kCircleShape) {
        drawGridCircle(_circle, 255, 0, 0, kThickLine);
    } else if (_shape == kEllipseShape) {
        drawGridEllipse(_ellipse, 255, 0, 0, kThickLine);
    }
}
