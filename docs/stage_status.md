# weld_fcl_project 阶段状态

## 项目信息

- 项目名称：`weld_fcl_project`
- 当前阶段：Step 5 - CAD mesh / STL / OBJ support
- 当前目标：将 `scene_objects.json` 中的 `type="mesh"` 从预留字段升级为可参与 FCL 碰撞/距离检测的 mesh 障碍物。

## 阶段列表

| 阶段 | 状态 | 核心功能 | 验证命令 |
|---|---|---|---|
| Step 1 | DONE | 最小 FCL C++ demo；创建 cylinder 和 box；调用 `collide()` 与 `distance()`。 | `cmake -S . -B build_step1 -DCMAKE_PREFIX_PATH="E:\weld_fcl_project\deps\install"`；`cmake --build build_step1 --config Release`；`.\build_step1\Release\fcl_step1_demo.exe` |
| Step 2 | DONE | `FclCollisionChecker` 封装；保留 `checkCylinderBox()`。 | `cmake -S . -B build_step2 -DCMAKE_PREFIX_PATH="E:\weld_fcl_project\deps\install"`；`cmake --build build_step2 --config Release`；`.\build_step2\Release\fcl_step2_demo.exe` |
| Step 3 | DONE | JSON 配置读取；trajectory 逐点检测；输出 `collision_report.json`。 | `cmake -S . -B build_step3 -DCMAKE_PREFIX_PATH="E:\weld_fcl_project\deps\install"`；`cmake --build build_step3 --config Release`；`.\build_step3\Release\fcl_step3_demo.exe` |
| Step 4 | DONE | CLI 参数、配置校验、多样例配置、smoke test、metadata report。 | `cmake -S . -B build_step4 -DCMAKE_PREFIX_PATH="E:\weld_fcl_project\deps\install"`；`cmake --build build_step4 --config Release`；`powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\run_step4_smoke.ps1` |
| Step 5 | DONE | STL/OBJ mesh 障碍物；MeshLoader；FCL BVHModel；primitive + mesh 混合检测；mesh smoke test；vcpkg Assimp loader 验证。 | `cmake -S . -B build_step5 -DCMAKE_PREFIX_PATH="E:\weld_fcl_project\deps\install"`；`cmake --build build_step5 --config Release`；`.\build_step5\Release\fcl_step5_demo.exe`；`powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\run_step5_smoke.ps1`；`cmake -S . -B build_step5_vcpkg -DCMAKE_TOOLCHAIN_FILE="C:\Users\wlj\vcpkg\scripts\buildsystems\vcpkg.cmake" -DCMAKE_PREFIX_PATH="E:\weld_fcl_project\deps\install"` |
| Step 6 | TODO | 坐标系/单位一致性、CAD mesh 位姿校验、scale 检查、bounding box 摘要、主流程对接。 | 待定 |

## Step 5 输出文件

- 默认报告：`output/collision_report.json`
- Mesh smoke 报告：`output/smoke_mesh_report.json`
- vcpkg Assimp 验证报告：`output/smoke_mesh_assimp_report.json`
- Primitive smoke 报告：`output/smoke_safe_report.json`、`output/smoke_warning_report.json`、`output/smoke_collision_report.json`

## Step 5 vcpkg Assimp 验证

- vcpkg 路径：`C:\Users\wlj\vcpkg`
- CMake toolchain：`C:\Users\wlj\vcpkg\scripts\buildsystems\vcpkg.cmake`
- 验证构建目录：`build_step5_vcpkg`
- 验证输出：`loader=assimp`
- 输出报告：`output/smoke_mesh_assimp_report.json`

## 下一步计划

Step 6 计划：

- 增加 mesh bounding box 摘要。
- 检查 mm / m scale 配置风险。
- 增强 CAD mesh 位姿和坐标系校验。
- 为焊接主流程集成整理接口。

## 维护规则

- 每完成一个 Step，都必须更新本文件。
- 每完成一个 Step，都必须新增或更新对应的 `docs/step*_*.md` 文档。
- 文档需要记录实现内容、修改文件、验证命令、运行输出、当前限制和下一步计划。
