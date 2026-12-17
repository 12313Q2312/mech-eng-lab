# Mechanical Engineering Lab

**把数学推导、C++ 实现与实验结果放在同一份可继续推进的工程档案里。**

本仓库记录机械工程相关的计算与编程实验：从最小构建环境，到二维向量、矩阵和旋转，再到物理推导与实验复盘。每个实验保留实现和原始资料，便于复现、比较与后续扩展。

## 选一个实验复现

| 实验 | 跑完可以核对什么 |
|---|---|
| [平面坐标变换](projects/planar-frames/README.md) | 调换旋转和平移的次序，端点从 `(2,2)` 变到 `(-1,3)` |
| [二连杆正运动学](projects/two-link-arm/README.md) | 用肩角和肘角计算肘点与末端位置，并和五个手算样例对照 |
| [单摆能量漂移](projects/pendulum/README.md) | 在同一模型中比较 20 ms 和 5 ms 步长的显式欧拉误差 |
| [抽题策略对照](projects/question-sampling/README.md) | 用 30 个固定种子比较覆盖率、相邻卷重复和曝光极差 |

[工程作品索引](docs/portfolio/README.md)还收录了单片机、机器人关节、CAD 和机器学习项目的运行入口与验证记录。[可复用项目卡](docs/portfolio/PROJECT-CARD.md)用于记录自己的预测、实现和结果。

## 实验地图

| 实验 / 资料 | 要解决的问题 | 入口与已有证据 |
|---|---|---|
| 二维线性代数 | 用 `Vec2`、`Mat2` 表达向量运算、旋转与矩阵复合 | [源码与 VS 工程](projects/day01-linear-algebra/day01-linear-algebra/)；独立 CMake / CTest 数值断言与旋转方向故障注入 |
| Hello Engine World | 建立最小 C++17 / CMake 构建闭环 | [实验源码](<projects/hello world/day01-hello-world/>)；已有干净构建与运行记录 |
| 单摆仿真 | 比较两个步长下的能量漂移 | [实现与实测](projects/pendulum/README.md) |
| 抽题覆盖率 | 比较两种抽样策略的覆盖与重复 | [脚本与 30 种子结果](projects/question-sampling/README.md) |
| 拉格朗日力学推导 | 保存物理理解与手写推导的上下文 | [推导图片](docs/physics/day-01/) |
| 工具链复盘 | 记录编译器、生成器、终端与 Git 的实际问题 | [Day 01 日志](docs/log/day-01.md)、[原始截图](docs/screenshots/) |

`docs/math/`、`tools/` 等目录目前包含预留位置，不能据此推断已有额外实验或工具。

## 复现第一个实验

需要 **CMake 3.15+** 和支持 **C++17** 的编译器。在仓库根目录执行：

```sh
cmake -S "projects/hello world/day01-hello-world" -B build/hello
cmake --build build/hello
./build/hello/hello
```

预期输出：`Hello, Engine World!`。

Windows Visual Studio 生成器使用：

```powershell
cmake -S "projects/hello world/day01-hello-world" -B build/hello
cmake --build build/hello --config Release
.\build\hello\Release\hello.exe
```

## 运行二维线性代数实验

Windows 可打开原有 [Visual Studio solution](projects/day01-linear-algebra/day01-linear-algebra/day01-linear-algebra.slnx)。Linux / GCC 可以直接编译现有三个源文件：

```sh
mkdir -p build/linear
g++ -std=c++17 \
  projects/day01-linear-algebra/day01-linear-algebra/main.cpp \
  projects/day01-linear-algebra/day01-linear-algebra/vec2.cpp \
  projects/day01-linear-algebra/day01-linear-algebra/mat2.cpp \
  -o build/linear/linear_demo
./build/linear/linear_demo
```

观察旋转结果、点积以及矩阵复合是否符合预期。现有源码仍调用 Windows 的 `system("pause")`，Linux 会出现命令不存在的提示；数值输出和平台行为应分别检查。

### 自动化数值验证（MECH-LA-01）

需要 CMake 3.15+ 与 C++17 编译器。从仓库根目录运行（Linux 和 Windows 均可使用此配置入口）：

```sh
cmake -S projects/day01-linear-algebra/day01-linear-algebra -B build/linear -DCMAKE_BUILD_TYPE=Release
cmake --build build/linear --config Release
cd build/linear
ctest -C Release --output-on-failure -V
```

- `linear_math`：对向量加法、点积、矩阵乘法与变换、独立解析旋转参考值、模长不变性、行列式和逆旋转进行 181 项标量检查。容差为 `1e-5 + 1e-6 * abs(expected)`，非有限数直接失败，Release 模式也不会关闭检查。
- `detects_clockwise_rotation`：使用同一测试程序编译、执行仅存在于构建目录的顺时针旋转故障副本。必须返回退出码 1，并且两个独立方向检查分别明确报告失败；崩溃、启动失败或意外通过均不能算作检测成功。
- `linear_demo`：仍保留原始演示；不纳入自动测试，因为它在 Windows 上会暂停等待输入。使用 `-DBUILD_TESTING=OFF` 可只构建原始数学库和演示。

故障注入不是修改原算法，也不是当前算法发现了方向错误。它是对测试能否拒绝一个已知错误实现的验证。若将来旋转实现重构，注入点变化会明确报错，需要重新设计注入规则。

新增 [Linear algebra 工作流](.github/workflows/linear-algebra.yml) 在相关路径变更的 PR / push 上构建并运行 CTest，分别使用 Linux 与 Windows runner；是否实际通过以对应提交的 Actions 结果为准，不等同于原 VS solution 已实测。

## 已有验证

2026-11-03，Linux GCC 环境下：

- Hello World 从干净导出完成配置、编译和运行。
- 线性代数示例编译并运行；90° 旋转、点积 `5`、`R90 × R45 = R135` 的输出在 `1e-5` 容差内核对。
- 清理前后的源码、工程文件、笔记、图片与截图保留原始 Git blob。

详细证据见 [验证与清理记录](docs/hygiene-20261103.md)。原始演示中出现“expect”只表示示例给出预期值；自动断言现由独立测试程序承担。原 VS 工程尚未实测。

MECH-LA-01 本地验证（Linux GCC 14.2，Release / NDEBUG）：直接编译测试程序，181/181 项通过；在构建目录生成并编译顺时针故障副本，171/181 项通过、10 项失败、退出码 1，包含指定向量与矩阵方向诊断。原演示直接编译并运行，仍有既有的 Linux `pause: not found` 提示。本地环境未安装 CMake/CTest，CMake 流程及 Windows 构建依赖对应提交的 CI 实测。

## 如何积累下一次实验

每个实验保留五项信息：**问题、预期、实现、实际结果、差异与下一步**。先将推导变成可观察的预测，再用最小实现取得反馈。

二维数学实验已通过独立数值检查建立回归测试入口，后续可逐步将独立解析值、几何不变量检验与故障注入方法用于机械系统相关的计算实验。源码、推导和原始图片共同构成实验资产；缓存与编译输出由 `.gitignore` 排除。

项目负责人决定方向与验收标准，AI 工程助手负责实现、验证和文档维护。所有修改通过独立分支、Git 提交和人工审核积累。
