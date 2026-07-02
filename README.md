# weld_fcl_project

本项目是机器人焊接场景下 FCL 碰撞检测模块的独立验证工程。当前使用 FCL 原生 C++ 接口，目标是为后续焊枪轨迹碰撞检测、轨迹修正和焊接系统集成打基础。

当前阶段是 Step 3：JSON 配置化 + trajectory 逐点碰撞检测 + `collision_report.json` 输出。

## 当前阶段

- Step 1：最小 FCL demo，验证 C++17 + CMake + FCL 原生 API 可编译、可运行。
- Step 2：封装 `FclCollisionChecker`，把 FCL 细节从 `main.cpp` 移到独立模块。
- Step 3：读取 JSON 配置，按 trajectory 逐点执行 `collide()` / `distance()`，输出检测报告。

本项目当前不使用 Python、ROS、MoveIt、Qt、PCL，不读取真实 CAD / STL / OBJ，不引入 Assimp，不做轨迹规划，不控制真实机器人，也不发送任何机器人运动指令。

## Step 3 输入文件

默认输入文件位于 `config/`：

- `config/tool_model.json`：焊枪简化模型。当前支持 `type = "cylinder"`。
- `config/trajectory.json`：焊枪 TCP 轨迹点。
- `config/scene_objects.json`：场景障碍物。当前支持 primitive：`box`、`sphere`、`cylinder`。

`tool_model.json` 中的 `tcp_offset` 表示工具几何体中心相对 TCP 的偏移。程序会计算：

```text
tool_geometry_pose = tcp_pose * tcp_offset
```

当前 demo 已支持 x/y/z 平移和 rx/ry/rz 欧拉角字段；默认样例主要验证平移场景。

## Step 3 输出文件

默认输出文件：

```text
output/collision_report.json
```

报告包含：

- `safe`
- `safety_margin`
- `global_min_distance`
- `first_collision_index`
- `summary`
- `results`

每个 trajectory 点的结果包含：

- `point_index`
- `tool_position`
- `collision`
- `collided_object`
- `nearest_object`
- `min_distance`
- `safety_status`

## safety_status 规则

- `collision`：发生碰撞。
- `warning`：未碰撞，但 `min_distance < safety_margin`。
- `safe`：未碰撞，且 `min_distance >= safety_margin`。

默认 `safety_margin = 5.0`。默认样例覆盖 safe、warning、collision 三类结果。

## 编译方式

本机 FCL 当前没有注册到全局 CMake 查找路径，因此需要通过 `CMAKE_PREFIX_PATH` 指向本项目已有依赖安装目录：

```powershell
cmake -S . -B build_step3 -DCMAKE_PREFIX_PATH="E:\weld_fcl_project\deps\install"
cmake --build build_step3 --config Release
```

CMake 会优先 `find_package(nlohmann_json)`，找不到时通过 `FetchContent` 获取 nlohmann/json。

Windows 下如果通过 `CMAKE_PREFIX_PATH` 指定了本地依赖安装目录，当前 CMake 会尝试把该目录 `bin` 下的 DLL 复制到可执行文件同目录。

## 运行方式

```powershell
.\build_step3\Release\fcl_step3_demo.exe
```

也可以手动指定输入输出：

```powershell
.\build_step3\Release\fcl_step3_demo.exe `
  config\tool_model.json `
  config\trajectory.json `
  config\scene_objects.json `
  output\collision_report.json `
  5.0
```

示例控制台输出：

```text
Step 3: JSON trajectory collision check
total_points = 4
safe_points = 2
warning_points = 1
collision_points = 1
global_min_distance = 4.000
first_collision_index = 2
report written to output/collision_report.json
```

## 当前限制

- 当前只支持 primitive：`box`、`sphere`、`cylinder`。
- `mesh` 配置字段已预留；`enabled=false` 时跳过，`enabled=true` 时输出 warning 并跳过。
- 当前不解析 STL / OBJ。
- 当前不引入 Assimp。
- 当前不做轨迹规划。
- 当前不接入机器人控制。

## 后续 Step 4 / Step 5 计划

- Step 4：增强 primitive 场景能力，支持更丰富的障碍物组织、结果统计和测试样例。
- Step 5：接入 CAD mesh / STL / OBJ，考虑 Assimp + FCL `BVHModel`，并为 Qt / C++ 主项目集成准备接口。
