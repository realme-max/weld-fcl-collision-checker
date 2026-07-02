# weld_fcl_project

本项目是机器人焊接场景下 FCL 碰撞检测模块的独立验证工程。当前使用 FCL 原生 C++ 接口，为后续焊枪 trajectory 碰撞检测、CAD mesh 接入和 Qt/C++ 主项目集成打基础。

## 当前阶段

- Step 1：FCL 最小 demo。
- Step 2：`FclCollisionChecker` 封装。
- Step 3：JSON trajectory 检测。
- Step 4：命令行工具工程化增强。
- Step 5：CAD mesh / STL / OBJ 支持。

Step 5 支持 primitive + mesh 混合场景，但仍不接入 Qt、PCL、ROS、MoveIt，不做轨迹规划，不控制真实机器人，不做 CAD 自动配准，也不做点云转 mesh。

## Step 5 新增能力

- `scene_objects.json` 支持 `type="mesh"`。
- 支持 STL / OBJ mesh 障碍物。
- 新增 `MeshLoader`，将 mesh 转为 FCL `BVHModel`。
- 支持 primitive + mesh 混合碰撞检测。
- 新增 mesh 示例：`models/sample_workpiece.stl`。
- 新增 mesh 样例配置：`config/samples/mesh`。
- 新增 Step 5 smoke test：`scripts/run_step5_smoke.ps1`。
- 报告 metadata 增加 `mesh_supported`、`mesh_loader`、`supported_mesh_formats`。

## CAD 到 FCL 的转换路线

```text
CAD 原始数模
-> 导出 STL / OBJ
-> MeshLoader 读取 mesh
-> 提取 vertices + triangles
-> 构建 FCL BVHModel
-> 创建 CollisionObject
-> collide / distance
```

当前推荐统一使用 mm 作为单位。如果 CAD 导出单位不是 mm，请在 `scene_objects.json` 中通过 `scale` 显式换算。

## Assimp 说明

CMake 会优先查找 Assimp：

```cmake
find_package(assimp CONFIG QUIET)
find_package(assimp QUIET)
```

如果安装了 Assimp，请把它的安装前缀加入 `CMAKE_PREFIX_PATH`，或使用 vcpkg toolchain。找不到 Assimp 时，项目会给出清楚 warning，并使用内置 ASCII STL / OBJ fallback 跑通本项目示例。

### vcpkg Assimp 验证记录

本机已通过 vcpkg 安装 Assimp，并验证 Step 5 能使用 Assimp loader。

- vcpkg 路径：`C:\Users\wlj\vcpkg`
- CMake toolchain：`C:\Users\wlj\vcpkg\scripts\buildsystems\vcpkg.cmake`
- 验证构建目录：`build_step5_vcpkg`
- 输出报告：`output/smoke_mesh_assimp_report.json`

验证命令：

```powershell
cmake -S . -B build_step5_vcpkg `
  -DCMAKE_TOOLCHAIN_FILE="C:\Users\wlj\vcpkg\scripts\buildsystems\vcpkg.cmake" `
  -DCMAKE_PREFIX_PATH="E:\weld_fcl_project\deps\install"

cmake --build build_step5_vcpkg --config Release

.\build_step5_vcpkg\Release\fcl_step5_demo.exe `
  --tool config/samples/mesh/tool_model.json `
  --trajectory config/samples/mesh/trajectory.json `
  --scene config/samples/mesh/scene_objects.json `
  --safety-margin 5.0 `
  --output output/smoke_mesh_assimp_report.json `
  --verbose
```

关键输出：

```text
loader=assimp
collision_points = 1
first_collision_index = 1
```

## scene_objects.json mesh 示例

```json
{
  "name": "workpiece_mesh",
  "type": "mesh",
  "mesh_path": "models/sample_workpiece.stl",
  "pose": {
    "x": 0.0,
    "y": 0.0,
    "z": 0.0,
    "rx": 0.0,
    "ry": 0.0,
    "rz": 0.0
  },
  "unit": "mm",
  "scale": 1.0,
  "enabled": true
}
```

规则：

- `enabled=false`：跳过。
- `enabled=true`：必须读取 `mesh_path`。
- `mesh_path` 必须存在。
- 后缀必须是 `.stl` 或 `.obj`。
- `scale` 必须 `> 0`。
- primitive 类型仍支持 `box`、`sphere`、`cylinder`。

## 编译与默认运行

```powershell
cmake -S . -B build_step5 -DCMAKE_PREFIX_PATH="E:\weld_fcl_project\deps\install"
cmake --build build_step5 --config Release
.\build_step5\Release\fcl_step5_demo.exe
```

默认输入仍是：

- `config/tool_model.json`
- `config/trajectory.json`
- `config/scene_objects.json`

默认输出：

- `output/collision_report.json`

## Mesh 样例运行

```powershell
.\build_step5\Release\fcl_step5_demo.exe `
  --tool config/samples/mesh/tool_model.json `
  --trajectory config/samples/mesh/trajectory.json `
  --scene config/samples/mesh/scene_objects.json `
  --safety-margin 5.0 `
  --output output/smoke_mesh_report.json `
  --verbose
```

## Smoke Test

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\run_step5_smoke.ps1
```

脚本会配置、编译，验证 Step 4 的 primitive safe / warning / collision 样例仍然可用，并运行 mesh 样例。

## 当前限制

- 支持 STL / OBJ；不直接读取 STEP / IGES / SolidWorks / UG 原始 CAD。
- 找不到 Assimp 时使用内置 ASCII STL / OBJ fallback；本机 vcpkg Assimp 已验证可输出 `loader=assimp`。
- 不做 CAD 自动配准。
- 不做点云转 mesh。
- 不接入 Qt / PCL / ROS / MoveIt。
- 不做轨迹规划。
- 不控制真实机器人。

## Step 6 计划

- 坐标系与单位一致性增强。
- CAD mesh 位姿校验。
- mm / m scale 检查。
- 模型 bounding box 摘要。
- 与焊接主流程对接。
