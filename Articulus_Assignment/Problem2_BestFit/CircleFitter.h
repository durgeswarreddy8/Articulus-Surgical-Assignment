#ifndef CircleFitter_h
#define CircleFitter_h

#include <vector>
#include "Geometry.h"

//! Outcome of a fit attempt.
enum FitStatus {
    kFitOk,
    kFitTooFewPoints,   //!< not enough distinct points for the requested shape
    kFitCollinear,      //!< points are (nearly) on a line: no unique circle / ellipse
    kFitUnstable,       //!< numerical problem or the result is not a valid shape
    kFitNotEllipse      //!< (ellipse only) best conic is not an ellipse
};

//! Human readable explanation of a status, suitable for a window title / console message.
const char* describeFitStatus(FitStatus status);

struct CircleFitResult
{
    FitStatus   status;
    geom::Circle circle;      //!< valid only when status == kFitOk
    double      rmsError;     //!< root-mean-square geometric distance |dist(p,c) - r| of the input points
    CircleFitResult() : status(kFitTooFewPoints), rmsError(0.0) {}
};

//! Best-fit circle for a set of points (pure math - no OpenGL, no grid knowledge).
//!
//! Two stages (see Documentation/Algorithm_Explanation.md):
//!  1. Algebraic least squares: minimise sum (x^2+y^2+Ax+By+C)^2. This is linear, giving a 3x3
//!     normal-equation system solved by Gaussian elimination with partial pivoting.
//!  2. A few Gauss-Newton iterations that minimise the true geometric error sum (dist - r)^2,
//!     starting from stage 1. (The algebraic fit is biased on short arcs.)
class CircleFitter
{
public:
    static CircleFitResult fit(const std::vector<geom::Point2D>& points);
};

#endif // CircleFitter_h
