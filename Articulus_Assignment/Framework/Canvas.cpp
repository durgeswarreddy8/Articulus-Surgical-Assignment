
#include "Canvas.h"
#include <cmath>

std::unique_ptr<Canvas> Canvas::_instance;

namespace {
    const double kPi = 3.14159265358979323846;
    const int kEllipseSegments = 144;
}

Canvas::Canvas()
: _width(0)
, _height(0)
{
}

Canvas::~Canvas()
{
}

void Canvas::clear()
{
    glClear(GL_COLOR_BUFFER_BIT);
}

void Canvas::swapBuffers()
{
    glutSwapBuffers();
}

void Canvas::drawPoint(GLint cx, GLint cy, GLubyte red, GLubyte green, GLubyte blue)
{
    cy = _height - cy;
    glColor3ub(red, green, blue);
    glBegin(GL_POINTS);
    glVertex2f(cx + 0.5f, cy + 0.5f);
    glEnd();
}

void Canvas::drawCircle(GLint cx, GLint cy, GLuint radius, GLubyte red, GLubyte green, GLubyte blue)
{
    // Portable replacement for the original std::atan2f/cosf/sinf calls (MSVC-only spellings).
    static const int numSlices = 72;
    static const GLfloat deltaAngle = static_cast<GLfloat>(2.0 * kPi / numSlices);
    cy = _height - cy;
    glColor3ub(red, green, blue);
    glBegin(GL_LINE_LOOP);
    GLfloat angle = 0.0f;
    for (int i = 0; i < numSlices; ++i, angle += deltaAngle) {
        glVertex2f(cx + 0.5f + radius * std::cos(angle), cy + 0.5f + radius * std::sin(angle));
    }
    glEnd();
}

void Canvas::drawCircleF(double cx, double cy, double radius, GLubyte red, GLubyte green, GLubyte blue)
{
    drawEllipseF(cx, cy, radius, radius, 0.0, red, green, blue);
}

void Canvas::drawEllipseF(double cx, double cy, double semiMajor, double semiMinor, double angle,
                          GLubyte red, GLubyte green, GLubyte blue)
{
    const double cosA = std::cos(angle);
    const double sinA = std::sin(angle);
    glColor3ub(red, green, blue);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < kEllipseSegments; ++i) {
        const double t = 2.0 * kPi * i / kEllipseSegments;
        const double ex = semiMajor * std::cos(t);
        const double ey = semiMinor * std::sin(t);
        const double x = cx + ex * cosA - ey * sinA;   // rotate in canvas (Y-down) coordinates
        const double y = cy + ex * sinA + ey * cosA;
        // Same convention as drawPoint(): flip Y and add the half-pixel offset.
        glVertex2d(x + 0.5, static_cast<double>(_height) - y + 0.5);
    }
    glEnd();
}

void Canvas::setLineWidth(GLfloat width)
{
    glLineWidth(width);
}

void Canvas::setPointSize(GLfloat size)
{
    glPointSize(size);
}

void Canvas::setWindowTitle(const std::string& title)
{
    glutSetWindowTitle(title.c_str());
}

void Canvas::refresh()
{
    glutPostRedisplay();
}

void Canvas::reshape(GLuint width, GLuint height)
{
    _width = width;
    _height = height;
    glViewport(0, 0, _width, _height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, _width, 0, _height);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void Canvas::onMouseMotion(int, int)
{
    // Default: ignore motion events.
}

Canvas& Canvas::GetInstance()
{
    return *_instance.get();
}

void Canvas::SetInstance(Canvas* instance)
{
    _instance.reset(instance);
}

void DisplayFunc()
{
    Canvas::GetInstance().display();
}

void ReshapeFunc(int width, int height)
{
    Canvas::GetInstance().reshape(width, height);
}

void MouseFunc(int button, int state, int x, int y)
{
    Canvas::GetInstance().onMouseButton(button, state, x, y);
}

//! GLUT forwarding callback for mouse movement while a button is held (the missing piece in the
//! starter: without it click-and-drag cannot update the circle radius).
void MotionFunc(int x, int y)
{
    Canvas::GetInstance().onMouseMotion(x, y);
}

void KeyboardFunc(unsigned char key, int x, int y)
{
    Canvas::GetInstance().onKeyboard(key, x, y);
}

void Canvas::create(GLuint width, GLuint height, const std::string& title)
{
    static const GLfloat pointSize = 10.0f;
    static const GLfloat lineWidth = 1.3f;
    static const GLfloat backColor[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    _width = width;
    _height = height;
    glutInitWindowSize(_width, _height);
    glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE);
    glutCreateWindow(title.c_str());
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glClearColor(backColor[0], backColor[1], backColor[2], backColor[3]);
    glEnable(GL_POINT_SMOOTH);
    glPointSize(pointSize);
    glEnable(GL_LINE_SMOOTH);
    glLineWidth(lineWidth);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glutDisplayFunc(DisplayFunc);
    glutReshapeFunc(ReshapeFunc);
    glutKeyboardFunc(KeyboardFunc);
    glutMouseFunc(MouseFunc);
    glutMotionFunc(MotionFunc);
    Canvas::SetInstance(this);
}
