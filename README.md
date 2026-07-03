# weld_fcl_project

本项目是机器人焊接场景下 FCL 碰撞检测模块的独立验证工程。当前使用 FCL 原生 C++ 接口，已支持 primitive、STL/OBJ mesh、trajectory 逐点碰撞检测和场景诊断。

## 当前阶段

- Step 1：FCL 最小 demo。
- Step 2：`FclCollisionChecker` 封装。
- Step 3：JSON trajectory 检测。
- Step 4：命令行工具工程化增强。
- Step 5：CAD mesh / STL / OBJ 支持。
- Step 6：坐标系、单位、scale、bbox、mesh 诊断增强。

## Step 6 目标

Step 6 不继续增加复杂碰撞算法，而是增强真实 CAD 接入前的诊断能力，用于判断：

- CAD mesh 尺寸是否合理。
- mesh 单位和 `scale` 是否可疑。
- mesh local bbox / world bbox 是否符合预期。
- trajectory 和 scene objects 是否处在同一 world frame。
- tool_model 尺寸和 `tcp_offset` 是否合理。

## Step 6 新增能力

- bbox diagnostics：tool、trajectory、scene object。
- tool diagnostics：半径、长度、TCP offset、近似 bbox。
- trajectory diagnostics：点数、起止点、bbox、估算路径长度。
- scene object diagnostics：primitive / mesh 的 local bbox 和 world bbox。
- unit / scale warnings。
- coordinate warnings。
- `--inspect-scene` 模式。
- `--diagnostics-output <path>`。
- 输出 `output/scene_diagnostics.json`。
- `collision_report.json` 新增 `diagnostics` 字段。

## 编译

推荐使用 vcpkg toolchain，以启用 Assimp loader：

```powershell
cmake -S . -B build_step6 `
  -DCMAKE_TOOLCHAIN_FILE="C:\Users\wlj\vcpkg\scripts\buildsystems\vcpkg.cmake" `
  -DCMAKE_PREFIX_PATH="E:\weld_fcl_project\deps\install"

cmake --build build_step6 --config Release
```

## 正常运行

```powershell
.\build_step6\Release\fcl_step6_demo.exe --verbose
```

输出：

- `output/collision_report.json`
- 其中包含原有 collision report 字段和新增 `diagnostics` 字段。

## Inspect Scene

只做场景诊断，不强制执行完整 trajectory collision report：

```powershell
.\build_step6\Release\fcl_step6_demo.exe `
  --tool config/samples/mesh/tool_model.json `
  --trajectory config/samples/mesh/trajectory.json `
  --scene config/samples/mesh/scene_objects.json `
  --inspect-scene `
  --diagnostics-output output/scene_diagnostics.json `
  --verbose
```

输出：

- `output/scene_diagnostics.json`

## Smoke Test

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\run_step6_smoke.ps1
```

脚本会：

- 使用 vcpkg toolchain 配置 `build_step6`。
- 编译 `fcl_step6_demo`。
- 运行 primitive safe / warning / collision 样例，确认 Step 4 能力不回归。
- 运行 mesh 样例，确认 Step 5 能力不回归。
- 运行 `--inspect-scene` 并生成 `output/scene_diagnostics.json`。

## 坐标与单位约定

详细说明见：

- `docs/coordinate_system_convention.md`

当前建议：

- FCL world frame 使用机器人基坐标系或工件基准坐标系。
- `trajectory.json` 的 `x/y/z` 表示 TCP 在 world frame 下的位置。
- `tool_model.json` 的 `tcp_offset` 表示焊枪几何中心相对 TCP 的偏移。
- `scene_objects.json` 的 `pose` 表示 object local frame 到 world frame 的变换。
- mesh 文件自身坐标是 local frame。
- 当前推荐统一使用 mm。
- CAD 若以 m 导出，可设置 `scale=1000`。

## 当前限制

- Step 6 的 world_bbox 诊断主要基于平移和 scale；`rx/ry/rz` 字段保留，完整旋转 bbox 后续增强。
- 不做 CAD 自动配准。
- 不做点云配准或点云转 mesh。
- 不做 trajectory 自动修正。
- 不接入 Qt / PCL / ROS / MoveIt。
- 不控制真实机器人。

## Step 7 计划

Step 7 可以进入：

- Qt / C++ 主项目接入；或
- 真实 CAD 场景验证与坐标系对齐样例。
