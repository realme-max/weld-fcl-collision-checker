# Step 5：CAD Mesh / STL / OBJ Support

## 目标

将 Step 4 中 `scene_objects.json` 的 `type="mesh"` 从预留字段升级为真实可用能力：

```text
CAD 导出 STL / OBJ
-> MeshLoader 读取 mesh
-> 提取 vertices + triangles
-> 构建 FCL BVHModel
-> 创建 mesh CollisionObject
-> trajectory 逐点 collide / distance
-> collision_report.json
```

## 新增/修改文件

- 新增 `include/mesh_loader.h`
- 新增 `src/mesh_loader.cpp`
- 修改 `src/collision_checker.cpp`
- 修改 `include/collision_checker.h`
- 修改 `src/config_validator.cpp`
- 修改 `include/config_types.h`
- 修改 `src/json_io.cpp`
- 修改 `src/main.cpp`
- 修改 `CMakeLists.txt`
- 新增 `models/sample_workpiece.stl`
- 新增 `models/README.md`
- 新增 `config/samples/mesh/*`
- 新增 `scripts/run_step5_smoke.ps1`
- 更新 `README.md`
- 更新 `docs/stage_status.md`
- 新增 `docs/step5_cad_mesh_support.md`

## Assimp 接入方式

CMake 优先查找 Assimp：

```cmake
find_package(assimp CONFIG QUIET)
find_package(assimp QUIET)
```

如果找到 Assimp，会定义 `WELD_FCL_HAS_ASSIMP` 并链接 Assimp。找不到 Assimp 时，CMake 会输出 warning，并使用内置 ASCII STL / OBJ fallback 跑通本项目示例。

### vcpkg Assimp 验证记录

本机已有 vcpkg，并已安装 Assimp。已使用 vcpkg toolchain 验证 Step 5 Assimp loader。

- vcpkg 路径：`C:\Users\wlj\vcpkg`
- CMake toolchain：`C:\Users\wlj\vcpkg\scripts\buildsystems\vcpkg.cmake`
- 验证构建目录：`build_step5_vcpkg`
- 验证输出：`loader=assimp`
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

验证输出摘要：

```text
mesh loaded: object=workpiece_mesh, path=models/sample_workpiece.stl, vertices=24, triangles=12, scale=1.000, loader=assimp
collision_points = 1
first_collision_index = 1
```

## MeshLoader 设计

`MeshLoader` 暴露：

```cpp
MeshLoadResult loadMeshAsFclGeometry(const std::string& mesh_path, double scale) const;
```

返回：

- FCL mesh geometry
- vertices count
- triangles count
- loader name

## CAD / STL / OBJ 到 FCL BVHModel

1. CAD 软件导出 STL / OBJ。
2. Loader 读取 mesh 文件。
3. 提取 vertices。
4. 提取 triangles。
5. 应用 `scale`。
6. 构建 `fcl::BVHModel<fcl::OBBRSS<double>>`。
7. 创建 `fcl::CollisionObject<double>`。
8. 参与 `collide()` / `distance()`。

## scene_objects.json mesh 字段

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

校验规则：

- `enabled=false` 时跳过。
- `enabled=true` 时 `mesh_path` 必须存在。
- 后缀必须是 `.stl` 或 `.obj`。
- `scale` 必须 `> 0`。
- `unit` 缺省为 `mm`，当前只记录，不自动换算。

## primitive + mesh 混合检测流程

`FclCollisionChecker::checkTrajectory()` 会根据每个 `SceneObjectConfig` 创建 primitive 或 mesh `CollisionObject`。trajectory 每个点仍然执行：

- tool vs each scene object
- `fcl::collide()`
- 未碰撞时 `fcl::distance()`
- 写入 `collided_object`、`nearest_object`、`min_distance`、`safety_status`

## Mesh 样例

- 模型：`models/sample_workpiece.stl`
- 配置：`config/samples/mesh`
- 输出：`output/smoke_mesh_report.json`

mesh 样例会让 `workpiece_mesh` 出现在 `nearest_object` 和 `collided_object` 中。

## Smoke Test

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\run_step5_smoke.ps1
```

脚本会：

1. 配置 `build_step5`。
2. 编译 `fcl_step5_demo`。
3. 验证 Step 4 primitive safe / warning / collision 样例。
4. 运行 mesh 样例。
5. 检查 `output/smoke_mesh_report.json`。

## 编译命令

```powershell
cmake -S . -B build_step5 -DCMAKE_PREFIX_PATH="E:\weld_fcl_project\deps\install"
cmake --build build_step5 --config Release
```

## 运行命令

```powershell
.\build_step5\Release\fcl_step5_demo.exe
```

Mesh 样例：

```powershell
.\build_step5\Release\fcl_step5_demo.exe --tool config/samples/mesh/tool_model.json --trajectory config/samples/mesh/trajectory.json --scene config/samples/mesh/scene_objects.json --safety-margin 5.0 --output output/smoke_mesh_report.json --verbose
```

## 验证输出摘要

mesh 样例输出包含：

```text
mesh loaded: object=workpiece_mesh, path=models/sample_workpiece.stl, vertices=36, triangles=12
collision_points = 1
first_collision_index = 1
```

报告 metadata 包含：

- `step = Step 5`
- `mesh_supported = true`
- `mesh_loader`
- `supported_mesh_formats = ["stl", "obj"]`

## 当前限制

- 当前支持 STL / OBJ；不直接读取 STEP / IGES / SolidWorks / UG 原始 CAD。
- 找不到 Assimp 时使用内置 ASCII STL / OBJ fallback；本机 vcpkg Assimp 已验证可输出 `loader=assimp`。
- 不做 CAD 自动配准。
- 不做点云转 mesh。
- 不接入 Qt / PCL / ROS / MoveIt。
- 不做轨迹规划。
- 不控制真实机器人。

## 下一步 Step 6 计划

- 坐标系与单位一致性增强。
- CAD mesh 位姿校验。
- mm / m scale 检查。
- 模型 bounding box 摘要。
- 与焊接主流程对接。
