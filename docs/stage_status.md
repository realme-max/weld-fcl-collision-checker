# weld_fcl_project 阶段状态

## 项目信息

- 项目名称：`weld_fcl_project`
- 当前阶段：Step 3 - JSON trajectory collision check
- 当前目标：读取工具模型、场景障碍物和 trajectory 配置，逐点调用 FCL 做碰撞/距离检测，并输出 `collision_report.json`。

## 阶段列表

| 阶段 | 状态 | 核心功能 | 验证命令 |
|---|---|---|---|
| Step 1 | DONE | 最小 FCL C++ demo；创建 cylinder 和 box；调用 `collide()` 与 `distance()`；输出两个场景结果。 | `cmake -S . -B build_step1 -DCMAKE_PREFIX_PATH="E:\weld_fcl_project\deps\install"`；`cmake --build build_step1 --config Release`；`.\build_step1\Release\fcl_step1_demo.exe` |
| Step 2 | DONE | 新增 `Pose6D`、`CollisionCheckResult`、`FclCollisionChecker`；`main.cpp` 改为调用封装类；新增 docs 文档机制。 | `cmake -S . -B build_step2 -DCMAKE_PREFIX_PATH="E:\weld_fcl_project\deps\install"`；`cmake --build build_step2 --config Release`；`.\build_step2\Release\fcl_step2_demo.exe` |
| Step 3 | DONE | 新增 JSON 配置读取；支持 `tool_model`、`scene_objects`、`trajectory`；支持 primitive `box/sphere/cylinder`；实现 trajectory 逐点检测；输出 `output/collision_report.json`。 | `cmake -S . -B build_step3 -DCMAKE_PREFIX_PATH="E:\weld_fcl_project\deps\install"`；`cmake --build build_step3 --config Release`；`.\build_step3\Release\fcl_step3_demo.exe` |
| Step 4 | TODO | 增强 primitive 场景能力，支持更丰富的障碍物组织、结果统计和测试样例。 | 待定 |
| Step 5 | TODO | 接入 CAD mesh / STL / OBJ，并为后续机器人焊接系统集成准备接口。 | 待定 |

## 下一步计划

Step 4 计划在 Step 3 的 JSON 闭环基础上增强 primitive 场景能力：

- 增加更多测试样例。
- 改善结果统计和错误提示。
- 为后续 mesh 加载前的场景组织方式做接口整理。

## 维护规则

- 每完成一个 Step，都必须更新本文件。
- 每完成一个 Step，都必须新增或更新对应的 `docs/step*_*.md` 文档。
- 文档需要记录实现内容、修改文件、验证命令、运行输出、当前限制和下一步计划。
