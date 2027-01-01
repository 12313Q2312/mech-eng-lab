# 二连杆机械臂运动学

肩关节转 90°，肘关节相对于第一根连杆转 −90°。第二根连杆在世界坐标系里朝哪边，末端会落在哪里？

两根连杆长度分别为 2 和 1，肩关节固定在原点，角度以度表示，逆时针为正。第一根连杆由肩角决定。第二根连杆从肘点出发，其世界朝向是肩角加肘角。源码直接复用[平面坐标变换](../planar-frames/README.md)的 Pose2。

| 肩角 | 相对肘角 | 肘点 | 末端 |
|---:|---:|---|---|
| 0° | 0° | (2,0) | (3,0) |
| 90° | 0° | (0,2) | (0,3) |
| 90° | −90° | (0,2) | (1,2) |
| 90° | 90° | (0,2) | (−1,2) |
| 0° | 180° | (2,0) | (1,0) |

第三组可以揭示把相对角当成世界朝向的错误。肩和肘角抵消后，第二杆水平向右，所以末端应在 (1,2)。

从仓库根目录运行，需支持 C++17 的编译器。

~~~sh
linear=projects/day01-linear-algebra/day01-linear-algebra
g++ -std=c++17 -O2 -Wall -Wextra -pedantic -I"$linear" -Iprojects/planar-frames \
  projects/two-link-arm/main.cpp "$linear/vec2.cpp" "$linear/mat2.cpp" -o /tmp/two-link-arm
/tmp/two-link-arm
/tmp/two-link-arm 90 -90
~~~

无参数时运行五组手算检查，坐标容差为 1e-5。传入两个角度时输出肘点和末端点，角度按一周归约。输入无效时返回退出码 2。Linux GCC 构建与五组检查已通过。实验范围是理想刚体的二维几何位置，连杆长度固定，实际设备的关节限位和误差需另行建模。

## MECH-LA-02 自动化验证

从仓库根目录运行：

~~~sh
cmake -S projects/two-link-arm -B build/arm -DCMAKE_BUILD_TYPE=Release
cmake --build build/arm --config Release
cd build/arm
ctest -C Release --output-on-failure -V
~~~

保留原五组检查；新增 100 组角度组合、独立双精度三角公式、连杆长度、工作空间和周期性检查（共 2702 项标量检查，其中包含肩、肘关节各自独立的 ±360° 周期性验证）。测试直接包含原源码并仅在测试翻译单元重命名入口，不改变正式程序接口。故障副本仅在构建目录生成，遗漏肩角后必须返回 1 且明确报告两个指定坐标错误。CI 覆盖运动学及其坐标变换依赖；实际结果以对应提交的 Actions 为准。

## MECH-LA-03 逆运动学与可达性

给定世界坐标系中的末端目标 `(x, y)`，反求肩关节与相对肘关节的角度。
仍使用原模型的固定连杆长度 2 和 1、肩关节位于原点、逆时针为正的约定。
令 `r = hypot(x, y)`，理想无约束工作空间是闭圆环 `1 <= r <= 3`。

余弦定理给出 `cos(elbow) = (r² - 5) / 4`，内部有正、负两个相对肘角。
肩角为 `atan2(y, x) - atan2(sin(elbow), 2 + cos(elbow))`。
实现使用等价的半角公式改善接近伸直、折叠边界时的数值稳定性，以双精度计算。

接口位于 [inverse_kinematics.h](inverse_kinematics.h)，仅依赖 C++17 标准库。
`two_link_arm::inverseKinematics(double x, double y)` 返回 `IKResult`：

| 状态 | count | 含义 |
|---|---:|---|
| `IKStatus::reachable` | 2 | 圆环内部，正相对肘角的解在前，负相对肘角的解在后 |
| `IKStatus::reachable` | 1 | 计算半径恰为 1 或 3，两个分支在几何上重合 |
| `IKStatus::unreachable` | 0 | 有限坐标但超出工作空间（包括极大坐标） |
| `IKStatus::invalid_input` | 0 | 输入 NaN 或无穷大 |

只读取 `solutions[0..count)` 中的有效解。字段为 `shoulderDegrees` 和
`elbowRelativeDegrees`，角度范围为 [-180°, 180°]（±180° 按周期等价）。

手算预测：

| 末端目标 | 肩角、相对肘角（度） |
|---|---|
| (2, 1) | (0, 90) 或 (53.130102354..., -90) |
| (3, 0) | (0, 0) |
| (1, 0) | (0, 180) |
| (0, 0) | 不可达 |

最小调用示例（将下列代码保存为 `example.cpp`，在仓库根目录编译）：

~~~cpp
#include "inverse_kinematics.h"
#include <iostream>

int main() {
    const auto result = two_link_arm::inverseKinematics(2.0, 1.0);
    for (std::size_t i = 0; i < result.count; ++i) {
        const auto q = result.solutions[i];
        std::cout << q.shoulderDegrees << ", "
                  << q.elbowRelativeDegrees << '\n';
    }
    return result.status == two_link_arm::IKStatus::reachable ? 0 : 1;
}
~~~

~~~sh
g++ -std=c++17 -Iprojects/two-link-arm example.cpp -o example
./example
~~~

原正运动学命令行参数和示例保持不变；逆运动学通过上述 C++ 接口调用。
使用前一节 CMake/CTest 命令会自动运行新增的 `arm_inverse`，覆盖手算双解、
内外边界及其相邻浮点数、不可达和非有限输入、全象限网格、独立双精度三角公式回代，
以及调用原有单精度正运动学的实测闭环。Release 模式不会关闭测试检查。

边界分类基于 `std::hypot` 算出的双精度半径，不额外放宽工作空间。
极贴近边界的非轴向目标可能因浮点舍入被归为边界或不可达；
实际硬件的关节限位、碰撞、测量误差、分支选择与轨迹连续性不在本实验范围。
CI 结果以实际提交对应的 Actions 运行记录为准。

## MECH-LA-04-I 雅可比矩阵与末端速度

[独立 C++17 接口](jacobian.h)沿用杆长 2、1。姿态为肩角和相对肘角（度），
速度输入为 rad/s，输出为世界坐标系长度单位/s。若关节速度为度/s，先乘 π/180。

~~~cpp
#include "jacobian.h"

int main() {
    const auto j = two_link_arm::jacobian(0, 90);
    if (!j) return 1;
    const auto v = j->velocity(1, -1);  // 末端速度约为 (0, 2)
    return v ? 0 : 1;
}
~~~

对末端位置按弧度求导。记肩角为 a、相对肘角为 b，矩阵两列分别为
`(-2 sin a - sin(a+b), 2 cos a + cos(a+b))` 和 `(-sin(a+b), cos(a+b))`。
`determinant()` 为 2 sin b，`manipulability()` 为其绝对值，范围 0 到 2。
肘角为 180° 的整数倍时两列共线，末端瞬时速度只能沿一个方向。
`isSingular()` 用可操作度 ≤ 1e-12 判断数值奇异，
`isNearSingular()` 用 ≤ 1e-3 提示近奇异（包含奇异）。
阈值针对本实验固定尺寸，不是硬件安全限值。奇异时仍可计算正向速度。
非有限姿态、非有限速度或非有限速度结果返回空 optional。逆速度求解见下一节。

按上文重新配置并构建后，在构建目录运行
`ctest -C Release -R arm_jacobian --output-on-failure -V`。
[测试](tests/test_jacobian.cpp)用独立双精度位置公式做中心差分，步长 1e-5 秒，
各速度分量绝对容差 1e-9，同时核对手算值、行列式、奇异性和异常输入。

## MECH-LA-05-I 固定阻尼逆速度求解

[独立 C++17 头文件](damped_least_squares.h)复用现有雅可比接口，姿态为度，
末端目标为世界坐标长度单位/s，关节速度为 rad/s。调用者显式给定有限正阻尼 λ。

~~~cpp
#include "damped_least_squares.h"
#include <iostream>
int main() {
    auto q = two_link_arm::dampedLeastSquares(0, 1, {1, 0}, 0.05);
    if (!q) return 1;
    std::cout << q->shoulderRadPerSec << ' ' << q->elbowRadPerSec
              << ' ' << q->achieved.x << ' ' << q->achieved.y
              << ' ' << q->residualNorm << '\n';
}
~~~

最小化 ‖Jq̇−v‖² + λ²‖q̇‖²。梯度为零给出 (JᵀJ+λ²I)q̇=Jᵀv。
在第二杆径向和切向基底中 J 的两行为 (2 sin b, 0)、(1+2 cos b, 1)，
b 是相对肘角。用缩放后的二阶解析式求解，再以原 J 回代。
奇异值 σ 的增益 σ/(σ²+λ²) ≤ 1/(2λ)。这是范数界，不能代替关节限速。

肩角 0°、目标 (1,0)、λ=0.05 的离线示例：

| 肘角 | 关节速度范数 | 末端残差范数 |
|---|---:|---:|
| 90° | 0.996885 | 0.002786 |
| 1° | 4.210017 | 0.953504 |
| 0° | 0 | 1 |

有解不代表目标可实现。非有限输入、非正阻尼或非有限结果返回空 optional。
极小阻尼在近奇异处会放大舍入误差，极大阻尼可能导致下溢。无自适应阻尼或硬件控制。
按上文重新配置构建后，在构建目录运行
`ctest -C Release -R arm_dls --output-on-failure -V`。
[测试](tests/test_dls.cpp)检查解析样例、回代、增益界、最优性条件和异常输入。
