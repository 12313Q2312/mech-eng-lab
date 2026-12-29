#include "../jacobian.h"
#include <initializer_list>
#include <iostream>
#include <limits>

namespace {
int checks = 0, failures = 0;
constexpr double rad = 3.14159265358979323846 / 180.0;

void check(bool ok, const char* label, double a = 0, double b = 0) {
    ++checks;
    if (!ok) {
        ++failures;
        std::cerr << "FAIL [" << label << "] pose " << a << ", " << b << '\n';
    }
}

bool near(double x, double y, double tol = 1e-12) {
    return std::isfinite(x) && std::abs(x - y) <= tol;
}

struct Point { double x, y; };
Point tip(double a, double b) {
    return {2 * std::cos(a) + std::cos(a + b),
            2 * std::sin(a) + std::sin(a + b)};
}
}

int main() {
    using two_link_arm::jacobian;
    const auto straight = jacobian(0, 0).value();
    check(near(straight.j11, 0) && near(straight.j12, 0) &&
          near(straight.j21, 3) && near(straight.j22, 1), "straight");
    const auto bent = jacobian(0, 90).value();
    const auto v = bent.velocity(1, -1).value();
    check(near(v.x, 0) && near(v.y, 2), "relative cancellation");
    check(near(bent.manipulability(), 2), "maximum");
    check(near(jacobian(90, -90).value().determinant(), -2), "signed det");

    for (double a : {-180., -85., 0., 37., 90., 179., 390.}) {
        for (double b : {-180., -90., -0.01, 0., 0.01, 30., 90., 179., 180., 360.}) {
            const auto j = jacobian(a, b).value();
            const double det = 2 * std::sin(b * rad);
            check(near(j.determinant(), det), "det", a, b);
            check(near(j.manipulability(), std::abs(det)), "area", a, b);
            check(j.isSingular() == (std::remainder(b, 180.) == 0), "rank", a, b);
            check(j.isNearSingular() == (std::abs(det) <= 1e-3), "warning", a, b);
            const auto periodic = jacobian(a + 360, b - 720).value();
            check(near(j.j11, periodic.j11) && near(j.j12, periodic.j12) &&
                  near(j.j21, periodic.j21) && near(j.j22, periodic.j22), "period", a, b);

            // Compare unit columns and a mixed velocity against central differences.
            for (Point q : {Point{1, 0}, Point{0, 1}, Point{-0.75, 1.25}, Point{0, 0}}) {
                constexpr double h = 1e-5;
                const auto plus = tip(a * rad + h * q.x, b * rad + h * q.y);
                const auto minus = tip(a * rad - h * q.x, b * rad - h * q.y);
                const auto speed = j.velocity(q.x, q.y).value();
                check(near(speed.x, (plus.x - minus.x) / (2*h), 1e-9), "fd.x", a, b);
                check(near(speed.y, (plus.y - minus.y) / (2*h), 1e-9), "fd.y", a, b);
            }
        }
    }
    const double inf = std::numeric_limits<double>::infinity();
    const double nan = std::numeric_limits<double>::quiet_NaN();
    for (double bad : {nan, inf, -inf}) {
        check(!jacobian(bad, 0) && !jacobian(0, bad), "invalid pose");
        check(!bent.velocity(bad, 0) && !bent.velocity(0, bad), "invalid rate");
    }
    const double max = std::numeric_limits<double>::max();
    check(!straight.velocity(max, 0), "overflow");
    check(jacobian(max, max).has_value(), "large finite pose");
    std::cout << checks - failures << "/" << checks << " Jacobian checks passed\n";
    return failures ? 1 : 0;
}
