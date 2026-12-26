#pragma once

#include <array>
#include <cmath>
#include <cstddef>

namespace two_link_arm {

// Fixed ideal planar links: L1 = 2, L2 = 1.
// Shoulder is absolute, elbow is relative; both are in CCW degrees.
struct JointAngles {
    double shoulderDegrees;
    double elbowRelativeDegrees;
};

enum class IKStatus { invalid_input, unreachable, reachable };

struct IKResult {
    IKStatus status = IKStatus::invalid_input;
    std::size_t count = 0;
    // Only the first count entries are valid.
    std::array<JointAngles, 2> solutions{};
};

// Interior: two solutions, positive relative elbow first.
// At either radial boundary: one distinct configuration modulo 360 degrees.
// Reachability is based on the computed double-precision radius, without
// an additional workspace tolerance.
inline IKResult inverseKinematics(double x, double y) noexcept {
    IKResult result;
    if (!std::isfinite(x) || !std::isfinite(y)) {
        return result;
    }

    const double radius = std::hypot(x, y);
    if (radius < 1.0 || radius > 3.0) {
        result.status = IKStatus::unreachable;
        return result;
    }

    constexpr double degreesPerRadian = 180.0 / 3.14159265358979323846;
    const double direction = std::atan2(y, x);
    result.status = IKStatus::reachable;

    if (radius == 1.0 || radius == 3.0) {
        result.count = 1;
        result.solutions[0] = {direction * degreesPerRadian,
                               radius == 1.0 ? 180.0 : 0.0};
        return result;
    }

    // Half-angle form of the cosine rule. Factoring the radicands
    // avoids cancellation near the folded and fully extended boundaries:
    // sin²(elbow/2) = (9-r²)/8, cos²(elbow/2) = (r²-1)/8.
    const double elbowMagnitude = 2.0 * std::atan2(
        std::sqrt((3.0 - radius) * (3.0 + radius)),
        std::sqrt((radius - 1.0) * (radius + 1.0)));

    result.count = 2;
    for (std::size_t i = 0; i < result.count; ++i) {
        const double elbow = i == 0 ? elbowMagnitude : -elbowMagnitude;
        const double shoulder = direction -
            std::atan2(std::sin(elbow), 2.0 + std::cos(elbow));
        result.solutions[i] = {
            std::remainder(shoulder * degreesPerRadian, 360.0),
            elbow * degreesPerRadian
        };
    }
    return result;
}

}  // namespace two_link_arm
