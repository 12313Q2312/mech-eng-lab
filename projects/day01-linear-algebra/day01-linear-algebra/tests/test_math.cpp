#include "mat2.h"
#include "vec2.h"

#include <cmath>
#include <iostream>
#include <string>

namespace {

// Small, bounded inputs: absolute tolerance handles values near zero;
// relative tolerance scales with the expected magnitude.
constexpr double abs_tol = 1e-5;
constexpr double rel_tol = 1e-6;
constexpr double sqrt_half = 0.7071067811865475244;

class Checks {
public:
    void near(const std::string& name, double actual, double expected) {
        ++total_;
        if (!std::isfinite(actual) || !std::isfinite(expected) ||
            std::abs(actual - expected) > abs_tol + rel_tol * std::abs(expected)) {
            ++failed_;
            std::cerr << "FAIL [" << name << "]: got " << actual
                      << ", expected " << expected << '\n';
        }
    }

    void vec(const std::string& name, const Vec2& actual, double x, double y) {
        near(name + ".x", actual.x, x);
        near(name + ".y", actual.y, y);
    }

    void mat(const std::string& name, const Mat2& actual,
             double a, double b, double c, double d) {
        near(name + ".a", actual.a, a);
        near(name + ".b", actual.b, b);
        near(name + ".c", actual.c, c);
        near(name + ".d", actual.d, d);
    }

    int finish() const {
        std::cout << total_ - failed_ << "/" << total_ << " scalar checks passed\n";
        return failed_ == 0 ? 0 : 1; // active even with NDEBUG
    }

private:
    int total_ = 0;
    int failed_ = 0;
};

double norm(const Vec2& v) {
    return std::hypot(static_cast<double>(v.x), static_cast<double>(v.y));
}

double determinant(const Mat2& m) {
    return static_cast<double>(m.a) * m.d - static_cast<double>(m.b) * m.c;
}

} // namespace

int main() {
    Checks check;

    // Fixed hand-computed answers; do not use the tested API as its own oracle.
    const Vec2 a(2, 3), b(4, -1);
    check.vec("add", a.add(b), 6, 2);
    check.vec("add.zero", a.add(Vec2()), 2, 3);
    check.near("dot", a.dot(b), 5);
    check.near("dot.orthogonal", Vec2(3, 4).dot(Vec2(-4, 3)), 0);
    check.near("dot.self", a.dot(a), 13);

    const Mat2 A(1, 2, 3, 4), B(2, -1, 0, 3), I;
    check.mat("matrix.identity", I, 1, 0, 0, 1);
    check.vec("matrix.transform", A.transform(Vec2(2, -1)), 0, 2);
    check.mat("matrix.mul.AB", A.mul(B), 2, 5, 6, 9);
    check.mat("matrix.mul.BA", B.mul(A), -1, 0, 9, 12);
    check.mat("matrix.mul.identity", A.mul(I), 1, 2, 3, 4);

    // The sign of +90° is fixed by the counter-clockwise API contract.
    const Vec2 e1(1, 0), e2(0, 1);
    check.vec("ccw.vector.90", e1.rotate(90), 0, 1);
    check.vec("ccw.vector.90.e2", e2.rotate(90), -1, 0);
    check.vec("cw.vector.minus90", e1.rotate(-90), 0, -1);
    check.vec("ccw.vector.180", e1.rotate(180), -1, 0);
    check.vec("ccw.vector.45", e1.rotate(45), sqrt_half, sqrt_half);
    check.mat("ccw.matrix.90", Mat2::rotation(90), 0, -1, 1, 0);
    check.mat("cw.matrix.minus90", Mat2::rotation(-90), 0, 1, -1, 0);
    check.mat("matrix.rotation.0", Mat2::rotation(0), 1, 0, 0, 1);
    check.mat("matrix.rotation.360", Mat2::rotation(360), 1, 0, 0, 1);
    check.mat("matrix.compose.135", Mat2::rotation(90).mul(Mat2::rotation(45)),
              -sqrt_half, -sqrt_half, sqrt_half, -sqrt_half);

    // Independent geometric properties supplement (not replace) known answers.
    const float angles[] = {0, 30, 45, 90, 135, 180, -90, -135, 360};
    const Vec2 vectors[] = {Vec2(3, 4), Vec2(-2, 5), Vec2()};
    for (float angle : angles) {
        const Mat2 R = Mat2::rotation(angle);
        const std::string prefix = "angle." + std::to_string(static_cast<int>(angle));
        check.near(prefix + ".det", determinant(R), 1);
        check.mat(prefix + ".inverse.matrix", Mat2::rotation(-angle).mul(R),
                  1, 0, 0, 1);
        for (int i = 0; i < 3; ++i) {
            const Vec2& v = vectors[i];
            const Vec2 rotated = v.rotate(angle);
            const std::string name = prefix + ".v" + std::to_string(i);
            check.near(name + ".norm", norm(rotated), norm(v));
            check.vec(name + ".inverse", rotated.rotate(-angle), v.x, v.y);
        }
    }

    return check.finish();
}
