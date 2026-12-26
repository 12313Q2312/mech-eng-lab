#include "../inverse_kinematics.h"

// Exercise the existing production forward function without changing its CLI.
#define main original_arm_main
#include "../main.cpp"
#undef main

#include <initializer_list>
#include <limits>
#include <string>

using two_link_arm::IKResult;
using two_link_arm::IKStatus;
using two_link_arm::inverseKinematics;

namespace {
constexpr double pi = 3.14159265358979323846;
constexpr double rad = pi / 180.0;
int total = 0;
int failed = 0;

void check(const std::string& name, bool ok) {
    ++total;
    if (!ok) {
        ++failed;
        std::cerr << "FAIL [" << name << "]\n";
    }
}

void close(const std::string& name, double actual, double expected,
           double tolerance) {
    check(name, std::isfinite(actual) &&
                    std::abs(actual - expected) <= tolerance);
}

void angleClose(const std::string& name, double actual, double expected,
                double tolerance) {
    close(name, std::remainder(actual - expected, 360.0), 0.0, tolerance);
}

void checkReachable(const std::string& name, const IKResult& result,
                    double x, double y, std::size_t count) {
    check(name + ".status", result.status == IKStatus::reachable);
    check(name + ".count", result.count == count);
    if (result.status != IKStatus::reachable || result.count != count) {
        return;
    }
    for (std::size_t i = 0; i < count; ++i) {
        const auto q = result.solutions[i];
        const std::string label = name + ".solution" + std::to_string(i);
        check(label + ".shoulder.range", std::isfinite(q.shoulderDegrees) &&
              std::abs(q.shoulderDegrees) <= 180.0);
        check(label + ".elbow.range", std::isfinite(q.elbowRelativeDegrees) &&
              std::abs(q.elbowRelativeDegrees) <= 180.0);
        if (count == 2) {
            check(label + ".elbow.branch",
                  i == 0 ? q.elbowRelativeDegrees > 0.0 &&
                               q.elbowRelativeDegrees < 180.0
                         : q.elbowRelativeDegrees < 0.0 &&
                               q.elbowRelativeDegrees > -180.0);
        }

        // Independent double-precision Cartesian reconstruction.
        const double a = q.shoulderDegrees * rad;
        const double b = q.elbowRelativeDegrees * rad;
        close(label + ".analytic.x", 2.0 * std::cos(a) + std::cos(a + b),
              x, 1e-12);
        close(label + ".analytic.y", 2.0 * std::sin(a) + std::sin(a + b),
              y, 1e-12);

        // Also compose with the unchanged float production implementation.
        const auto pose = forwardKinematics(
            static_cast<float>(q.shoulderDegrees),
            static_cast<float>(q.elbowRelativeDegrees));
        close(label + ".forward.x", pose.tip.x, x, 1e-5);
        close(label + ".forward.y", pose.tip.y, y, 1e-5);
    }
}

void checkRejected(const std::string& name, double x, double y,
                   IKStatus status) {
    const auto result = inverseKinematics(x, y);
    check(name + ".status", result.status == status);
    check(name + ".count", result.count == 0);
}
}  // namespace

int main() {
    const auto hand = inverseKinematics(2.0, 1.0);
    checkReachable("hand", hand, 2.0, 1.0, 2);
    if (hand.status == IKStatus::reachable && hand.count == 2) {
        angleClose("hand.positive.shoulder", hand.solutions[0].shoulderDegrees,
                   0.0, 1e-10);
        angleClose("hand.positive.elbow", hand.solutions[0].elbowRelativeDegrees,
                   90.0, 1e-10);
        angleClose("hand.negative.shoulder", hand.solutions[1].shoulderDegrees,
                   53.13010235415598, 1e-10);
        angleClose("hand.negative.elbow", hand.solutions[1].elbowRelativeDegrees,
                   -90.0, 1e-10);
    }

    // Exact inner/outer boundary points in every axis direction.
    const double directions[][3] = {
        {1, 0, 0}, {0, 1, 90}, {-1, 0, 180}, {0, -1, -90}
    };
    for (double radius : {1.0, 3.0}) {
        for (std::size_t i = 0; i < 4; ++i) {
            const auto& d = directions[i];
            double x = radius * d[0], y = radius * d[1];
            const auto result = inverseKinematics(x, y);
            const std::string name = "boundary." + std::to_string(radius) +
                                     "." + std::to_string(i);
            checkReachable(name, result, x, y, 1);
            if (result.status == IKStatus::reachable && result.count == 1) {
                angleClose(name + ".shoulder", result.solutions[0].shoulderDegrees,
                           d[2], 1e-10);
                angleClose(name + ".elbow", result.solutions[0].elbowRelativeDegrees,
                           radius == 1.0 ? 180.0 : 0.0, 1e-10);
            }
        }
    }

    // Adjacent representable radii on both sides of the workspace boundaries.
    const double innerInside = std::nextafter(1.0, 3.0);
    const double outerInside = std::nextafter(3.0, 1.0);
    checkReachable("inner.adjacent.inside", inverseKinematics(innerInside, 0),
                   innerInside, 0, 2);
    checkReachable("outer.adjacent.inside", inverseKinematics(outerInside, 0),
                   outerInside, 0, 2);
    checkRejected("inner.adjacent.outside", std::nextafter(1.0, 0.0), 0,
                  IKStatus::unreachable);
    checkRejected("outer.adjacent.outside", std::nextafter(3.0, 4.0), 0,
                  IKStatus::unreachable);

    checkRejected("origin", 0, 0, IKStatus::unreachable);
    checkRejected("inner.hole", 0.3, -0.4, IKStatus::unreachable);
    checkRejected("outside", -3, 3, IKStatus::unreachable);
    const double max = std::numeric_limits<double>::max();
    checkRejected("huge.finite", max, max, IKStatus::unreachable);
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    checkRejected("nan.x", nan, 1, IKStatus::invalid_input);
    checkRejected("nan.y", 1, nan, IKStatus::invalid_input);
    checkRejected("inf.x", inf, 1, IKStatus::invalid_input);
    checkRejected("inf.y", 1, -inf, IKStatus::invalid_input);

    // Fixed Cartesian grid across all quadrants and radii, including near edges.
    for (double radius : {1.000001, 1.01, 1.5, 2.0, 2.5, 2.99, 2.999999}) {
        for (int angle = -180; angle < 180; angle += 15) {
            const double x = radius * std::cos(angle * rad);
            const double y = radius * std::sin(angle * rad);
            const std::string name = "grid." + std::to_string(radius) +
                                     "." + std::to_string(angle);
            checkReachable(name, inverseKinematics(x, y), x, y, 2);
        }
    }

    // Real forward -> inverse -> forward, recovering the original branch.
    const float shoulders[] = {-180, -135, -90, -45, 0, 30, 90, 135, 180};
    const float elbows[] = {-150, -90, -30, 30, 90, 150};
    for (float a : shoulders) {
        for (float b : elbows) {
            const auto pose = forwardKinematics(a, b);
            const auto result = inverseKinematics(pose.tip.x, pose.tip.y);
            const std::string name = "roundtrip." + std::to_string(a) +
                                     "." + std::to_string(b);
            checkReachable(name, result, pose.tip.x, pose.tip.y, 2);
            if (result.status == IKStatus::reachable && result.count == 2) {
                const auto q = result.solutions[b > 0 ? 0 : 1];
                // Existing FK uses float, so angle recovery has float error.
                angleClose(name + ".original.shoulder", q.shoulderDegrees, a, 1e-3);
                angleClose(name + ".original.elbow", q.elbowRelativeDegrees, b, 1e-3);
            }
        }
    }

    std::cout << total - failed << "/" << total << " IK checks passed\n";
    return failed ? 1 : 0;
}
