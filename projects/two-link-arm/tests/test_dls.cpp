#include "../damped_least_squares.h"
#include <iostream>
#include <limits>

using namespace two_link_arm;

int main() {
    int total = 0, failed = 0;
    auto check = [&](bool ok, const char* label, double a = 0, double b = 0,
                     double damping = 0) {
        ++total;
        if (!ok) {
            ++failed;
            std::cerr << "FAIL " << label << " pose " << a << "," << b
                      << " lambda " << damping << '\n';
        }
    };
    const auto radial = dampedLeastSquares(0, 0, {1,0}, 0.05).value();
    check(radial.shoulderRadPerSec == 0 && radial.elbowRadPerSec == 0 &&
          radial.residualNorm == 1, "unattainable radial target");
    const auto tangent = dampedLeastSquares(0, 0, {0,1}, 0.05).value();
    check(std::abs(tangent.shoulderRadPerSec - 3/10.0025) < 1e-14 &&
          std::abs(tangent.elbowRadPerSec - 1/10.0025) < 1e-14, "rank one");
    const TipVelocity targets[] = {{1,0}, {0,1}, {0.6,-0.8}, {0,0}};
    for (double a : {0.,37.,90.,179.})
    for (double b : {-180.,-90.,-1.,-0.01,0.,0.001,0.01,0.03,0.1,1.,10.,90.,179.99,180.})
    for (auto v : targets)
    for (double lambda : {0.001,0.01,0.05,0.1,1.,10.}) {
        const auto j = jacobian(a,b).value();
        const auto q = dampedLeastSquares(a,b,v,lambda).value();
        const double x = q.shoulderRadPerSec, y = q.elbowRadPerSec;
        const double dx = j.j11*x + j.j12*y - v.x;
        const double dy = j.j21*x + j.j22*y - v.y;
        const double speed = std::hypot(v.x,v.y);
        check(std::abs(q.achieved.x - v.x - dx) < 1e-12 &&
              std::abs(q.achieved.y - v.y - dy) < 1e-12 &&
              std::abs(q.residualNorm - std::hypot(dx,dy)) < 1e-12,
              "forward residual",a,b,lambda);
        check(std::hypot(x,y) <= speed/(2*lambda) + 1e-10, "gain",a,b,lambda);
        check(q.residualNorm <= speed + 1e-10, "residual bound",a,b,lambda);
        // For positive damping the objective is strictly convex.
        check(std::hypot(j.j11*dx + j.j21*dy + lambda*lambda*x,
                         j.j12*dx + j.j22*dy + lambda*lambda*y) < 1e-10,
              "stationarity",a,b,lambda);
    }
    const double inf = std::numeric_limits<double>::infinity();
    const double nan = std::numeric_limits<double>::quiet_NaN();
    for (double bad : {inf,-inf,nan}) {
        check(!dampedLeastSquares(bad,0,{1,0},1) &&
              !dampedLeastSquares(0,bad,{1,0},1), "invalid pose");
        check(!dampedLeastSquares(0,0,{bad,0},1) &&
              !dampedLeastSquares(0,0,{0,bad},1), "invalid target");
    }
    for (double bad : {0.,-1.,inf,-inf,nan})
        check(!dampedLeastSquares(0,0,{1,0},bad), "invalid damping");
    check(dampedLeastSquares(0,180,{0,1},1e-200).has_value(), "tiny damping");
    check(dampedLeastSquares(0,90,{0,1},1e200).has_value(), "large damping");
    std::cout << total-failed << "/" << total << " DLS checks passed\n";
    return failed ? 1 : 0;
}
