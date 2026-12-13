#ifndef Canvas_h
#define Canvas_h

#include <string>
#include <memory>
#include "glut.h"

//! Canvas represents a 2D window with built-in support for drawing points and circles, as well as
//! receiving and processing window refresh, window resize, mouse input, and keyboard input events.
//! The canvas coordinate system origin is located in the upper left hand corner with the X axis
//! pointing right and the Y axis pointing down.
//!
//! Changes relative to the supplied starter (all additive, existing behaviour is untouched):
//!  - onMouseMotion() virtual + glutMotionFunc registration (needed for click-and-drag).
//!  - setLineWidth(), setPointSize() and setWindowTitle() helpers.
//!  - drawCircle() overload with floating point arguments (the integer version loses sub-pixel
//!    precision) and drawEllipse() for the extra-credit task.
class Canvas
{
public:
    //! Default destructor.
    virtual ~Canvas();
    //! Create a canvas of a specific initial size displaying the given text string in the title bar.
    //! \param width    Initial canvas width in pixels.
    //! \param height   Initial canvas height in pixels.
    //! \param title    Canvas title string.
    void create(GLuint width, GLuint height, const std::string& title);
    //! Receive window resize events.
    //! \param width    New window width in pixels.
    //! \param height   New window height in pixels.
    void reshape(GLuint width, GLuint height);
    //! Receive a window refresh event and redraw the entire canvas.
    virtual void display() = 0;
    //! Receive and process keyboard input events.
    //! \param key      Keyboard character.
    //! \param x        Mouse X coordinate in pixels.
    //! \param y        Mouse Y coordinate in pixels.
    virtual void onKeyboard(unsigned char key, int x, int y) = 0;
    //! Receive and process mouse input events.
    //! \param button   Which mouse button the event is generated for,
    //!                 one of GLUT_LEFT_BUTTON, GLUT_MIDDLE_BUTTON, or GLUT_RIGHT_BUTTON.
    //! \param state    Mouse button state, one of GLUT_UP or GLUT_DOWN.
    //! \param x        Mouse X coordinate in pixels.
    //! \param y        Mouse Y coordinate in pixels.
    virtual void onMouseButton(int button, int state, int x, int y) = 0;
    //! Receive and process mouse motion events while at least one mouse button is held down.
    //! The default implementation ignores the event, so existing subclasses keep working.
    //! \param x        Mouse X coordinate in pixels.
    //! \param y        Mouse Y coordinate in pixels.
    virtual void onMouseMotion(int x, int y);
    //! Access the singleton canvas instance.
    static Canvas& GetInstance();
protected:
    //! Default constructor, protected for singleton object.
    Canvas();
    //! Disable copy constructor for singleton object.
    Canvas(const Canvas&) = delete;
    //! Disable assignment operator for singleton object.
    Canvas& operator=(const Canvas&) = delete;
    //! Trigger a window refresh event to redraw the canvas.
    void refresh();
    //! Clear the canvas to the background color.
    void clear();
    //! Show the canvas on the screen.
    void swapBuffers();
    //! Draw a point on the canvas at the specified location using the given RGB color.
    //! \param cx       Point center X coordinate in pixels.
    //! \param cy       Point center Y coordinate in pixels.
    //! \param red      Red component of the RGB color (0-255).
    //! \param green    Green component of the RGB color (0-255).
    //! \param blue     Blue component of the RGB color (0-255).
    void drawPoint(GLint cx, GLint cy, GLubyte red, GLubyte green, GLubyte blue);
    //! Draw a circle on the canvas at the specified location with the given radius and RGB color.
    //! \param cx       Circle center X coordinate in pixels.
    //! \param cy       Circle center Y coordinate in pixels.
    //! \param radius   Circle radius in pixels.
    //! \param red      Red component of the RGB color (0-255).
    //! \param green    Green component of the RGB color (0-255).
    //! \param blue     Blue component of the RGB color (0-255).
    void drawCircle(GLint cx, GLint cy, GLuint radius, GLubyte red, GLubyte green, GLubyte blue);
    //! Sub-pixel version of drawCircle(): center and radius are floating point pixel values.
    void drawCircleF(double cx, double cy, double radius, GLubyte red, GLubyte green, GLubyte blue);
    //! Draw a (possibly rotated) ellipse outline.
    //! \param cx           Ellipse center X coordinate in pixels.
    //! \param cy           Ellipse center Y coordinate in pixels.
    //! \param semiMajor    Half length of the major axis in pixels.
    //! \param semiMinor    Half length of the minor axis in pixels.
    //! \param angle        Rotation of the major axis in radians, measured in canvas coordinates
    //!                     (positive = clockwise on screen because canvas Y points down).
    void drawEllipseF(double cx, double cy, double semiMajor, double semiMinor, double angle,
                      GLubyte red, GLubyte green, GLubyte blue);
    //! Set the width in pixels used by subsequent line drawing calls.
    void setLineWidth(GLfloat width);
    //! Set the diameter in pixels used by subsequent point drawing calls.
    void setPointSize(GLfloat size);
    //! Replace the text in the window title bar (used to report status messages to the user).
    void setWindowTitle(const std::string& title);
    //! Set the singleton canvas instance.
    static void SetInstance(Canvas* instance);
protected:
    GLuint _width;
    GLuint _height;
    static std::unique_ptr<Canvas> _instance;
};

#endif // Canvas_h
