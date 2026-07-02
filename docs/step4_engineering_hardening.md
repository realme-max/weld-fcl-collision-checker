# Step 4：Primitive Collision Checker 工程化增强

## 目标

在不引入 CAD mesh、Assimp、Qt、ROS、MoveIt、PCL 的前提下，把 Step 3 的 primitive trajectory 碰撞检测原型增强为更稳定、可配置、可测试、方便后续集成的命令行工具。

## 新增/修改文件

- 新增 `include/cli_options.h`
- 新增 `src/cli_options.cpp`
- 新增 `include/config_validator.h`
- 新增 `src/config_validator.cpp`
- 修改 `include/config_types.h`
- 修改 `src/json_io.cpp`
- 修改 `src/main.cpp`
- 修改 `CMakeLists.txt`
- 新增 `config/samples/safe/*`
- 新增 `config/samples/warning/*`
- 新增 `config/samples/collision/*`
- 新增 `scripts/run_step4_smoke.ps1`
- 更新 `README.md`
- 更新 `docs/stage_status.md`
- 新增 `docs/step4_engineering_hardening.md`

## CLI 参数

支持参数：

- `--tool <path>`
- `--trajectory <path>`
- `--scene <path>`
- `--safety-margin <double>`
- `--output <path>`
- `--verbose`
- `--help`

默认值：

- `--tool config/tool_model.json`
- `--trajectory config/trajectory.json`
- `--scene config/scene_objects.json`
- `--safety-margin 5.0`
- `--output output/collision_report.json`

## 配置校验规则

### tool_model.json

- `name` 必须存在且为非空字符串。
- `type` 必须存在且为非空字符串。
- Step 4 只支持 `type = "cylinder"`。
- `radius` 必须存在且 `> 0`。
- `length` 必须存在且 `> 0`。
- `tcp_offset` 必须存在。
- `tcp_offset.x/y/z/rx/ry/rz` 可缺省，缺省时为 `0`。

### trajectory.json

- 顶层必须是数组。
- 至少包含一个轨迹点。
- 每个轨迹点必须包含 `index`。
- 每个轨迹点必须包含 `x/y/z`。
- `rx/ry/rz` 可缺省，缺省时为 `0`。
- 重复 `index` 会输出 warning。

### scene_objects.json

- 顶层必须是数组。
- 至少包含一个 `enabled=true` 的有效 primitive 对象。
- 每个对象必须包含 `name` 和 `type`。
- `enabled` 缺省为 `true`。
- `box` 必须包含长度为 3 且每项 `> 0` 的 `size`。
- `sphere` 必须包含 `radius > 0`。
- `cylinder` 必须包含 `radius > 0` 和 `length > 0`。
- `pose` 可缺省，缺省时为零位姿。
- `mesh` 仍是 reserved；Step 4 不加载 mesh，`enabled=true` 时输出 warning 并跳过。

### safety_margin

- 必须 `>= 0`。
- 小于 `0` 时程序返回非 0。

## 输出报告 metadata

Step 4 在保留 Step 3 字段基础上新增：

```json
"metadata": {
  "project": "weld_fcl_project",
  "step": "Step 4",
  "tool_config": "config/tool_model.json",
  "trajectory_config": "config/trajectory.json",
  "scene_config": "config/scene_objects.json",
  "primitive_only": true,
  "mesh_supported": false
}
```

## 多样例配置

- `config/samples/safe`：所有轨迹点均为 safe，报告 `safe=true`。
- `config/samples/warning`：至少一个 warning 点，无 collision 点，报告 `safe=false`。
- `config/samples/collision`：至少一个 collision 点，`first_collision_index` 有效，报告 `safe=false`。

## Smoke Test

脚本：

```powershell
.\scripts\run_step4_smoke.ps1
```

如果当前 PowerShell 执行策略禁止直接运行脚本，可使用：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\run_step4_smoke.ps1
```

脚本会：

1. 配置 `build_step4`。
2. 编译 `fcl_step4_demo`。
3. 运行 safe 样例并检查 `output/smoke_safe_report.json`。
4. 运行 warning 样例并检查 `output/smoke_warning_report.json`。
5. 运行 collision 样例并检查 `output/smoke_collision_report.json`。

## 编译命令

```powershell
cmake -S . -B build_step4 -DCMAKE_PREFIX_PATH="E:\weld_fcl_project\deps\install"
cmake --build build_step4 --config Release
```

## 运行命令

默认运行：

```powershell
.\build_step4\Release\fcl_step4_demo.exe
```

带参数运行：

```powershell
.\build_step4\Release\fcl_step4_demo.exe --tool config/tool_model.json --trajectory config/trajectory.json --scene config/scene_objects.json --safety-margin 5.0 --output output/collision_report.json --verbose
```

## 验证输出摘要

默认样例：

```text
Step 4: primitive trajectory collision checker
total_points = 4
safe_points = 2
warning_points = 1
collision_points = 1
global_min_distance = 4.000
first_collision_index = 2
report written to output/collision_report.json
```

Smoke test 最终输出：

```text
Step 4 smoke test passed.
```

## 当前限制

- 只支持 primitive：`box`、`sphere`、`cylinder`。
- 不读取 CAD / STL / OBJ。
- 不实现 mesh 几何加载。
- 不引入 Assimp。
- 不接入 Qt / ROS / MoveIt / PCL。
- 不做完整机械臂自碰撞。
- 不做轨迹规划。
- 不控制真实机器人。

## 下一步 Step 5 计划

- 引入 `MeshLoader`。
- 使用 Assimp 读取 STL / OBJ。
- 构建 FCL `BVHModel`。
- 支持 CAD mesh 场景对象。
- 支持 primitive + mesh 混合建模。
