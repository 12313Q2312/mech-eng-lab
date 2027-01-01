#pragma once

#include "jacobian.h"
#include <algorithm>

namespace two_link_arm {

struct DlsResult {
    double shoulderRadPerSec;
    double elbowRadPerSec;
    TipVelocity achieved;
    double residualNorm;
};

// Minimize ||J qdot - target||^2 + lambda^2 ||qdot||^2 for links 2 and 1.
[[nodiscard]] inline std::optional<DlsResult> dampedLeastSquares(
    double shoulderDegrees, double elbowRelativeDegrees,
    TipVelocity target, double lambda) noexcept {
    const auto j = jacobian(shoulderDegrees, elbowRelativeDegrees);
    if (!j || !std::isfinite(lambda) || lambda <= 0 ||
        !std::isfinite(target.x) || !std::isfinite(target.y))
        return std::nullopt;

    // In link 2's radial/tangential frame J = [[d,0],[c,1]].
    // Use the exact folded/extended geometry even for tiny damping.
    const double b = std::remainder(elbowRelativeDegrees, 360.0);
    const double rad = b * (3.14159265358979323846 / 180.0);
    const double d = std::abs(b) == 180.0 ? 0.0 : 2.0 * std::sin(rad);
    const double c = 1.0 + 2.0 * std::cos(rad);
    const double radial = j->j22 * target.x - j->j12 * target.y;
    const double tangent = j->j12 * target.x + j->j22 * target.y;

    // Scale the normal-equation determinant d^2 + lambda^2 *
    // (d^2 + c^2 + 1 + lambda^2) to avoid cancellation and overflow.
    const double scale = std::max(std::abs(d), lambda);
    const double u = d / scale, w = lambda / scale;
    const double k = std::max(1.0, lambda);
    const double inv = 1.0 / k, l = lambda / k;
    const double h = inv * inv + l * l;
    const double den = u*u*h + w*w*((c*inv)*(c*inv) + h);
    const double r = (u * radial) / scale;
    const double t = tangent * inv * inv;
    const double shoulder = (h*r + c*w*w*t) / den;
    const double elbow = ((u*u + w*w)*t - c*r*inv*inv) / den;
    const auto achieved = j->velocity(shoulder, elbow);
    if (!achieved) return std::nullopt;
    const double error = std::hypot(achieved->x - target.x, achieved->y - target.y);
    if (!std::isfinite(error)) return std::nullopt;
    return DlsResult{shoulder, elbow, *achieved, error};
}

}  // namespace two_link_arm
