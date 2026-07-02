# Step 1：最小 FCL C++ Demo

## 目标

验证本项目能使用 C++17 + CMake + FCL 原生 C++ 接口完成最小可运行 demo。

## 实现文件

- `CMakeLists.txt`
- `src/main.cpp`
- `README.md`

## 实现功能

- 验证 FCL C++ API 环境可用。
- 使用 `fcl::Cylinder<double>` 创建简化焊枪。
- 使用 `fcl::Box<double>` 创建简化障碍物。
- 实现 `safe / no collision` 场景。
- 实现 `collision` 场景。
- 调用 `fcl::collide()` 做碰撞检测。
- 调用 `fcl::distance()` 做最小距离计算。
- 在控制台输出 `collision=true/false` 和 `min_distance`。

## 验证命令

```powershell
cmake -S . -B build_step1 -DCMAKE_PREFIX_PATH="E:\weld_fcl_project\deps\install"
cmake --build build_step1 --config Release
.\build_step1\Release\fcl_step1_demo.exe
```

## 验证输出

```text
Scene: safe / no collision
collision = false
min_distance = 62.000

Scene: collision
collision = true
min_distance = -1.000
```

## 注意事项

本机 FCL 没有注册到全局 CMake 查找路径，需要使用：

```powershell
-DCMAKE_PREFIX_PATH="E:\weld_fcl_project\deps\install"
```

## 未做内容

Step 1 未引入 Python、ROS、MoveIt、Qt、JSON、CAD/STL/OBJ、轨迹规划、完整机械臂自碰撞或真实机器人控制。
