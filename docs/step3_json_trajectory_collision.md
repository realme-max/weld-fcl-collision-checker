# Step 3：JSON Trajectory Collision Check

## 目标

将 Step 2 中写死的 `cylinder vs box` 测试升级为可配置的焊枪 trajectory 碰撞检测闭环：

```text
tool_model.json -> scene_objects.json -> trajectory.json -> FCL collide/distance -> collision_report.json
```

本阶段只实现 primitive 几何体版本，不加载真实 CAD / STL / OBJ。

## 新增/修改文件

- 新增 `include/config_types.h`
- 新增 `include/json_io.h`
- 新增 `src/json_io.cpp`
- 修改 `include/collision_checker.h`
- 修改 `src/collision_checker.cpp`
- 修改 `src/main.cpp`
- 修改 `CMakeLists.txt`
- 新增 `config/tool_model.json`
- 更新 `config/trajectory.json`
- 新增 `config/scene_objects.json`
- 更新 `README.md`
- 更新 `docs/stage_status.md`
- 新增 `docs/step3_json_trajectory_collision.md`

## 输入文件说明

### config/tool_model.json

描述焊枪简化模型。Step 3 支持：

- `type = "cylinder"`
- `radius`
- `length`
- `tcp_offset`

`tcp_offset` 用于计算工具几何体中心位姿：

```text
tool_geometry_pose = tcp_pose * tcp_offset
```

### config/trajectory.json

描述焊枪 TCP 轨迹点。每个点包含：

- `index`
- `x/y/z`
- `rx/ry/rz`

### config/scene_objects.json

描述场景障碍物。Step 3 支持 primitive：

- `box`
- `sphere`
- `cylinder`

`mesh` 类型字段已预留，但不加载真实 mesh。

## 输出文件说明

输出文件：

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

## 新增数据结构

- `ToolModelConfig`
- `SceneObjectConfig`
- `TrajectoryPoint`
- `TrajectoryPointResult`
- `CollisionSummary`
- `CollisionReport`

这些结构定义在 `include/config_types.h`。

## FclCollisionChecker 新增能力

新增接口：

```cpp
CollisionReport checkTrajectory(
    const ToolModelConfig& tool_model,
    const std::vector<TrajectoryPoint>& trajectory,
    const std::vector<SceneObjectConfig>& scene_objects,
    double safety_margin) const;
```

同时保留 Step 2 的 `checkCylinderBox()`，用于基础能力复用和后续回归测试。

## trajectory 逐点检测流程

1. 根据 `tool_model` 创建焊枪 cylinder 几何体。
2. 根据 enabled scene objects 创建 FCL 障碍物对象。
3. 对 trajectory 中每个 TCP 点计算工具几何体位姿。
4. 设置工具 `CollisionObject` 的 `Transform3`。
5. 遍历所有 enabled 障碍物。
6. 调用 `fcl::collide()`。
7. 未碰撞时调用 `fcl::distance()`。
8. 记录最近障碍物、最小距离和碰撞对象。
9. 根据 `safety_margin` 生成 `safety_status`。
10. 汇总 safe/warning/collision 数量并写出报告。

## safety_status 规则

- `collision`：发生碰撞。
- `warning`：未碰撞，但 `min_distance < safety_margin`。
- `safe`：未碰撞，且 `min_distance >= safety_margin`。

`global_min_distance` 统计所有非碰撞点中的最小距离。如果全部点都碰撞，则当前实现输出 `0.0`。

## CAD mesh 预留策略

- `scene_objects.json` 可以出现 `type = "mesh"`。
- `enabled=false` 时跳过。
- `enabled=true` 时输出 warning 并跳过。
- Step 3 不解析 STL / OBJ。
- Step 3 不引入 Assimp。

## 编译命令

```powershell
cmake -S . -B build_step3 -DCMAKE_PREFIX_PATH="E:\weld_fcl_project\deps\install"
cmake --build build_step3 --config Release
```

## 运行命令

```powershell
.\build_step3\Release\fcl_step3_demo.exe
```

## 运行输出摘要

默认样例覆盖 safe、warning、collision 三类点：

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
- mesh / STL / OBJ 只做字段预留。
- 不做轨迹规划。
- 不做完整机械臂自碰撞。
- 不接入 ROS、MoveIt、Qt、PCL。
- 不控制真实机器人。
- 不发送任何机器人运动指令。

## 下一步计划

Step 4 计划增强 primitive 场景能力，包括更多测试样例、更清晰的结果统计、更完整的错误提示，以及为 mesh 接入前的场景组织方式整理接口。
