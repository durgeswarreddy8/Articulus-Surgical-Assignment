#ifndef Geometry_h
#define Geometry_h

#include <cmath>

//! Small, dependency-free geometry value types shared by every module.
//! None of these types knows anything about OpenGL, pixels or the grid; the meaning of the
//! coordinates (canvas pixels vs. grid units) is decided by the code that uses them.
namespace geom {

const double kPi = 3.14159265358979323846;

//! A point (or vector) in the plane.
struct Point2D
{
    double x;
    double y;
    Point2D() : x(0.0), y(0.0) {}
    Point2D(double px, double py) : x(px), y(py) {}
};

//! A circle given by center and radius.
struct Circle
{
    Point2D center;
    double  radius;
    Circle() : radius(0.0) {}
    Circle(const Point2D& c, double r) : center(c), radius(r) {}
};

//! A rotated ellipse: center, semi-axis lengths (semiMajor >= semiMinor) and the angle in
//! radians (range [0, pi)) between the +X axis and the major axis.
struct Ellipse
{
    Point2D center;
    double  semiMajor;
    double  semiMinor;
    double  angle;
    Ellipse() : semiMajor(0.0), semiMinor(0.0), angle(0.0) {}
};

//! Euclidean distance between two points.
inline double distance(const Point2D& a, const Point2D& b)
{
    return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y));
}

//! True if the value is neither NaN nor +/- infinity.
inline bool isFinite(double v)
{
    return v - v == 0.0;   // NaN and inf give NaN here; works on every compiler / fast-math off
}

} // namespace geom

#endif // Geometry_h
