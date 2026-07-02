# Step 2：FclCollisionChecker 封装重构

## 目标

把 Step 1 中直接写在 `main.cpp` 里的 FCL 调用逻辑封装成独立的 `FclCollisionChecker` 类，为后续 trajectory、JSON 配置和 CAD mesh 扩展铺路。

本阶段只做代码结构升级和文档沉淀，不做复杂业务功能。

## 新增/修改文件

- 新增/重写 `include/collision_checker.h`
- 新增/重写 `src/collision_checker.cpp`
- 修改 `src/main.cpp`
- 修改 `CMakeLists.txt`
- 更新 `README.md`
- 新增 `docs/stage_status.md`
- 新增 `docs/step1_fcl_minimal_demo.md`
- 新增 `docs/step2_collision_checker_refactor.md`

## 新增数据结构

### Pose6D

字段：

- `double x`
- `double y`
- `double z`
- `double rx`
- `double ry`
- `double rz`

用途：描述物体在世界坐标系下的位姿。当前场景主要使用平移，旋转字段为后续轨迹姿态预留。

### CollisionCheckResult

字段：

- `bool collision`
- `double min_distance`
- `std::string object_a`
- `std::string object_b`

用途：保存一次碰撞检测和距离检测的结果。

## 新增 FclCollisionChecker 类

当前提供接口：

```cpp
CollisionCheckResult checkCylinderBox(
    const Pose6D& cylinder_pose,
    double cylinder_radius,
    double cylinder_length,
    const Pose6D& box_pose,
    double box_x,
    double box_y,
    double box_z) const;
```

内部完成：

- 创建 `fcl::Cylinder<double>`
- 创建 `fcl::Box<double>`
- 创建 `fcl::CollisionObject<double>`
- 创建 `fcl::Transform3<double>`
- 调用 `fcl::collide()`
- 调用 `fcl::distance()`
- 返回 `CollisionCheckResult`

## main.cpp 的变化

Step 1 中，`main.cpp` 直接创建 FCL 几何体、位姿、碰撞对象并调用 `collide()` / `distance()`。

Step 2 中，`main.cpp` 只负责：

- 构造 `safe / no collision` 输入。
- 构造 `collision` 输入。
- 调用 `FclCollisionChecker::checkCylinderBox()`。
- 打印结果。

FCL 细节主要封装在 `src/collision_checker.cpp` 中。

## 当前支持能力

- `cylinder vs box`
- `collide`
- `distance`
- `safe / no collision` 测试场景
- `collision` 测试场景

## 编译命令

```powershell
cmake -S . -B build_step2 -DCMAKE_PREFIX_PATH="E:\weld_fcl_project\deps\install"
cmake --build build_step2 --config Release
```

## 运行命令

```powershell
.\build_step2\Release\fcl_step2_demo.exe
```

## 运行输出

```text
FCL Step 2 collision checker demo

Scene: safe / no collision
  object_a = cylinder
  object_b = box
  collision = false
  min_distance = 62.000
  explanation = cylinder 和 box 在 x 方向分开，预期不发生碰撞。

Scene: collision
  object_a = cylinder
  object_b = box
  collision = true
  min_distance = -1.000
  explanation = box 靠近 cylinder 中心区域，预期发生碰撞。
```

## 当前限制

- 不读取 JSON。
- 不读取 CAD / STL / OBJ。
- 不做轨迹规划。
- 不做完整机械臂自碰撞。
- 不接入 ROS、MoveIt、Qt。
- 不控制真实机器人。
- 不发送任何机器人运动指令。
- 当前只支持 `cylinder vs box` 的最小封装验证。

## 下一步计划

Step 3 计划支持：

- `tool_model`
- `scene_objects`
- `trajectory`
- trajectory 逐点检测
- 输出 `collision_report.json`
- 后续预留 CAD mesh / STL / OBJ 接入
