# Step 6：Coordinate / Unit / Mesh Diagnostics

## 目标

在 Step 5 已支持 STL / OBJ mesh 的基础上，增加真实 CAD 接入前的诊断能力，帮助排查单位、scale、bbox、坐标系和 trajectory / scene 对齐问题。

## 新增/修改文件

- 新增 `include/diagnostics.h`
- 新增 `src/diagnostics.cpp`
- 修改 `include/config_types.h`
- 修改 `include/mesh_loader.h`
- 修改 `src/mesh_loader.cpp`
- 修改 `include/cli_options.h`
- 修改 `src/cli_options.cpp`
- 修改 `src/main.cpp`
- 修改 `include/json_io.h`
- 修改 `src/json_io.cpp`
- 修改 `CMakeLists.txt`
- 新增 `scripts/run_step6_smoke.ps1`
- 新增 `docs/coordinate_system_convention.md`
- 新增 `docs/step6_coordinate_unit_mesh_diagnostics.md`
- 更新 `README.md`
- 更新 `docs/stage_status.md`

## diagnostics 数据结构

新增结构：

- `BBox3D`
- `ToolDiagnostics`
- `TrajectoryDiagnostics`
- `SceneObjectDiagnostics`
- `DiagnosticWarning`
- `SceneDiagnostics`

这些结构记录 tool、trajectory、scene objects 和 warnings。

## bbox 计算

- mesh local bbox：基于 mesh 加载后的 vertices 计算，已应用 `scale`。
- mesh world bbox：当前按 scene object `pose.x/y/z` 平移 local bbox。
- primitive world bbox：box / sphere / cylinder 根据尺寸和 pose 平移计算。
- tool bbox：cylinder 近似为 `[2r, 2r, length]`。
- trajectory bbox：基于所有 TCP 点计算。

当前 world bbox 主要用于平移和 scale 诊断；完整旋转 bbox 后续增强。

## tool diagnostics

记录：

- name
- type
- radius
- length
- tcp_offset
- approx_bbox_extent

## trajectory diagnostics

记录：

- point_count
- start_position
- end_position
- bbox
- estimated_path_length

路径长度按相邻 TCP 点欧氏距离累加。

## scene object diagnostics

记录：

- name
- type
- enabled
- mesh_path
- mesh_loader
- vertices_count
- triangles_count
- unit
- scale
- pose
- local_bbox
- world_bbox

## unit / scale warnings

当前实现了简单启发式规则：

- mesh extent 很小且 unit 为 mm：提示检查 CAD 是否以 m 导出或 scale 缺失。
- mesh/object extent 很大：提示检查单位、scale 或 CAD origin。
- scale 小于 `0.001` 或大于 `1000`：提示 scale 可疑。
- object 坐标绝对值大于 `100000`：提示检查 CAD origin 或 world frame。
- 多点 trajectory 但路径长度为 0：提示 trajectory 可疑。
- tool 尺寸异常大：提示检查单位。
- trajectory bbox center 与 scene object bbox center 距离过远：提示检查坐标系对齐。

warning 不会中断程序，只写入 diagnostics 和 verbose 输出。

## --inspect-scene 用法

```powershell
.\build_step6\Release\fcl_step6_demo.exe `
  --tool config/samples/mesh/tool_model.json `
  --trajectory config/samples/mesh/trajectory.json `
  --scene config/samples/mesh/scene_objects.json `
  --inspect-scene `
  --diagnostics-output output/scene_diagnostics.json `
  --verbose
```

inspect-scene 会加载配置和 mesh，生成 diagnostics，不强制输出 collision report。

## scene_diagnostics.json 格式

输出包含：

- `metadata`
- `tool`
- `trajectory`
- `scene_objects`
- `warnings`

## collision_report.json diagnostics 字段

正常碰撞检测时，`collision_report.json` 保留原有字段，并新增：

```json
"diagnostics": {
  "tool": {},
  "trajectory": {},
  "scene_objects": [],
  "warnings": []
}
```

metadata 中新增：

- `diagnostics_supported = true`
- `inspect_scene_supported = true`

## 编译命令

```powershell
cmake -S . -B build_step6 `
  -DCMAKE_TOOLCHAIN_FILE="C:\Users\wlj\vcpkg\scripts\buildsystems\vcpkg.cmake" `
  -DCMAKE_PREFIX_PATH="E:\weld_fcl_project\deps\install"

cmake --build build_step6 --config Release
```

## 运行命令

```powershell
.\build_step6\Release\fcl_step6_demo.exe --verbose
```

## Smoke Test

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\run_step6_smoke.ps1
```

## 验证输出摘要

默认运行输出：

```text
Step 6: coordinate / unit / mesh diagnostics
total_points = 4
safe_points = 2
warning_points = 1
collision_points = 1
```

inspect-scene 输出：

```text
Step 6: scene diagnostics
mesh_loader = assimp
vertices = 24
triangles = 12
scene diagnostics written to output/scene_diagnostics.json
```

Smoke test 输出：

```text
Step 6 smoke test passed.
```

## 当前限制

- world_bbox 当前主要支持平移和 scale 诊断。
- `rx/ry/rz` 完整旋转 bbox 后续增强。
- 不做 CAD 自动配准。
- 不做点云配准。
- 不做 trajectory 自动修正。
- 不接入 Qt / PCL / ROS / MoveIt。
- 不控制真实机器人。

## 下一步计划

Step 7 可以进入 Qt / C++ 主项目接入，或真实 CAD 场景验证与坐标系对齐样例。
