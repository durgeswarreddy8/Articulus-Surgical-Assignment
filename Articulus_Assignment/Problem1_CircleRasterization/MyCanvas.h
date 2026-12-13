#ifndef MyCanvas_h
#define MyCanvas_h

#include "GridCanvas.h"
#include "CircleRasterizer.h"

//! Problem 1: draw a circle with the mouse; the nearest grid points are highlighted together with
//! the inner and outer circles of the highlighted point set.
class MyCanvas : public GridCanvas
{
public:
    MyCanvas();
    virtual ~MyCanvas();
    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;
    void onMouseMotion(int x, int y) override;

protected:
    void drawOverlay() override;

private:
    enum State {
        kIdle,        //!< nothing drawn yet (or reset)
        kDragging,    //!< left button held: live preview of the circle
        kShowingResult //!< button released: rasterization result on screen
    };

    void beginCircle(int x, int y);
    void updateRadius(int x, int y);
    void finishCircle();
    void reportResult();

    State         _state;
    geom::Circle  _circle;    //!< user circle in GRID space; center is the exact (unsnapped) mouse-down point
    RasterResult  _result;    //!< valid in kShowingResult
};

#endif // MyCanvas_h
