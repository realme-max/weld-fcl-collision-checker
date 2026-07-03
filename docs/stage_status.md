# weld_fcl_project 阶段状态

## 项目信息

- 项目名称：`weld_fcl_project`
- 当前阶段：Step 6 - Coordinate / Unit / Mesh Diagnostics
- 当前目标：在 STL/OBJ mesh 支持基础上增加 bbox、单位、scale、坐标系和 inspect-scene 诊断能力。

## 阶段列表

| 阶段 | 状态 | 核心功能 | 验证命令 |
|---|---|---|---|
| Step 1 | DONE | 最小 FCL C++ demo；创建 cylinder 和 box；调用 `collide()` 与 `distance()`。 | `cmake -S . -B build_step1 -DCMAKE_PREFIX_PATH="E:\weld_fcl_project\deps\install"`；`cmake --build build_step1 --config Release`；`.\build_step1\Release\fcl_step1_demo.exe` |
| Step 2 | DONE | `FclCollisionChecker` 封装；保留 `checkCylinderBox()`。 | `cmake -S . -B build_step2 -DCMAKE_PREFIX_PATH="E:\weld_fcl_project\deps\install"`；`cmake --build build_step2 --config Release`；`.\build_step2\Release\fcl_step2_demo.exe` |
| Step 3 | DONE | JSON 配置读取；trajectory 逐点检测；输出 `collision_report.json`。 | `cmake -S . -B build_step3 -DCMAKE_PREFIX_PATH="E:\weld_fcl_project\deps\install"`；`cmake --build build_step3 --config Release`；`.\build_step3\Release\fcl_step3_demo.exe` |
| Step 4 | DONE | CLI 参数、配置校验、多样例配置、smoke test、metadata report。 | `cmake -S . -B build_step4 -DCMAKE_PREFIX_PATH="E:\weld_fcl_project\deps\install"`；`cmake --build build_step4 --config Release`；`powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\run_step4_smoke.ps1` |
| Step 5 | DONE | STL/OBJ mesh 障碍物；MeshLoader；FCL BVHModel；primitive + mesh 混合检测；vcpkg Assimp loader 验证。 | `cmake -S . -B build_step5_vcpkg -DCMAKE_TOOLCHAIN_FILE="C:\Users\wlj\vcpkg\scripts\buildsystems\vcpkg.cmake" -DCMAKE_PREFIX_PATH="E:\weld_fcl_project\deps\install"`；`cmake --build build_step5_vcpkg --config Release`；`.\build_step5_vcpkg\Release\fcl_step5_demo.exe --tool config/samples/mesh/tool_model.json --trajectory config/samples/mesh/trajectory.json --scene config/samples/mesh/scene_objects.json --output output/smoke_mesh_assimp_report.json --verbose` |
| Step 6 | DONE | bbox diagnostics；tool/trajectory/scene object diagnostics；unit/scale/coordinate warnings；`--inspect-scene`；`scene_diagnostics.json`；collision report diagnostics 字段。 | `cmake -S . -B build_step6 -DCMAKE_TOOLCHAIN_FILE="C:\Users\wlj\vcpkg\scripts\buildsystems\vcpkg.cmake" -DCMAKE_PREFIX_PATH="E:\weld_fcl_project\deps\install"`；`cmake --build build_step6 --config Release`；`.\build_step6\Release\fcl_step6_demo.exe --verbose`；`powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\run_step6_smoke.ps1` |
| Step 7 | TODO | Qt/C++ 主项目接入，或真实 CAD 场景验证与坐标系对齐样例。 | 待定 |

## Step 6 输出文件

- 默认报告：`output/collision_report.json`
- 场景诊断报告：`output/scene_diagnostics.json`
- Step 6 mesh smoke 报告：`output/smoke_mesh_step6_report.json`
- Primitive smoke 报告：`output/smoke_safe_report.json`、`output/smoke_warning_report.json`、`output/smoke_collision_report.json`

## 下一步计划

Step 7 计划：

- Qt / C++ 主项目接入；或
- 真实 CAD 场景验证与坐标系对齐样例。

## 维护规则

- 每完成一个 Step，都必须更新本文件。
- 每完成一个 Step，都必须新增或更新对应的 `docs/step*_*.md` 文档。
- 文档需要记录实现内容、修改文件、验证命令、运行输出、当前限制和下一步计划。
