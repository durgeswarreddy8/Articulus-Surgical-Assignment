#ifndef MyCanvas_h
#define MyCanvas_h

#include "GridCanvas.h"
#include "CircleFitter.h"
#include "EllipseFitter.h"

//! Problem 2 (+ extra credit): click grid points to select/deselect them, then
//!   G  - display the best-fit circle        E - display the best-fit ellipse (extra credit)
//!   C  - clear the grid                     ESC - quit
class MyCanvas : public GridCanvas
{
public:
    MyCanvas();
    virtual ~MyCanvas();
    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;

protected:
    void drawOverlay() override;

private:
    enum Shape { kNoShape, kCircleShape, kEllipseShape };

    void generateCircle();
    void generateEllipse();
    void clearGrid();
    //! Show a message in the title bar and on the console.
    void report(const std::string& message);

    Shape         _shape;     //!< which fitted shape (if any) is currently displayed
    geom::Circle  _circle;    //!< fitted circle in grid space
    geom::Ellipse _ellipse;   //!< fitted ellipse in grid space
};

#endif // MyCanvas_h
