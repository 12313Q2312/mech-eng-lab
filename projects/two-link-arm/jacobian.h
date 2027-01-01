#pragma once

#include <cmath>
#include <optional>

namespace two_link_arm {

struct TipVelocity {
    double x, y;
};

struct Jacobian {
    // Rows: world x and y. Columns: shoulder and relative elbow (radians).
    double j11, j12, j21, j22;

    double determinant() const noexcept { return j11 * j22 - j12 * j21; }
    double manipulability() const noexcept { return std::abs(determinant()); }

    // Numerical rank threshold for the fixed 2+1 arm.
    bool isSingular() const noexcept { return manipulability() <= 1e-12; }
    bool isNearSingular() const noexcept { return manipulability() <= 1e-3; }

    [[nodiscard]] std::optional<TipVelocity> velocity(
        double shoulderRadPerSec, double elbowRadPerSec) const noexcept {
        if (!std::isfinite(shoulderRadPerSec) || !std::isfinite(elbowRadPerSec))
            return std::nullopt;
        TipVelocity v{j11 * shoulderRadPerSec + j12 * elbowRadPerSec,
                      j21 * shoulderRadPerSec + j22 * elbowRadPerSec};
        if (!std::isfinite(v.x) || !std::isfinite(v.y))
            return std::nullopt;
        return v;
    }
};

// Differentiate the tip position of the fixed planar links (2, 1).
[[nodiscard]] inline std::optional<Jacobian> jacobian(
    double shoulderDegrees, double elbowRelativeDegrees) noexcept {
    if (!std::isfinite(shoulderDegrees) || !std::isfinite(elbowRelativeDegrees))
        return std::nullopt;
    constexpr double rad = 3.14159265358979323846 / 180.0;
    const double a = std::remainder(shoulderDegrees, 360.0) * rad;
    const double b = std::remainder(elbowRelativeDegrees, 360.0) * rad;
    const double dx = -std::sin(a + b);
    const double dy = std::cos(a + b);
    return Jacobian{-2.0 * std::sin(a) + dx, dx,
                     2.0 * std::cos(a) + dy, dy};
}

}  // namespace two_link_arm
