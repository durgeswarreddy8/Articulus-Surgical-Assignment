#ifndef EllipseFitter_h
#define EllipseFitter_h

#include <vector>
#include "Geometry.h"
#include "CircleFitter.h"   // FitStatus

struct EllipseFitResult
{
    FitStatus     status;
    geom::Ellipse ellipse;    //!< valid only when status == kFitOk
    EllipseFitResult() : status(kFitTooFewPoints) {}
};

//! Extra credit: best-fit ellipse by the direct least-squares method of Fitzgibbon, Pilu and
//! Fisher, in the numerically stable formulation of Halir and Flusser. The conic
//! A x^2 + B xy + C y^2 + D x + E y + F = 0 is fitted under the constraint 4AC - B^2 = 1, which
//! forces the answer to be an ellipse; the minimiser is the eigenvector of a 3x3 matrix.
//! Needs at least 5 distinct, non-collinear points. Pure math - no OpenGL.
class EllipseFitter
{
public:
    static EllipseFitResult fit(const std::vector<geom::Point2D>& points);
};

#endif // EllipseFitter_h
