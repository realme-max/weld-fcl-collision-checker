# models

`sample_workpiece.stl` 是 Step 5 smoke test 使用的小型 ASCII STL 测试模型，只用于验证 mesh loader、FCL `BVHModel` 和 trajectory 碰撞检测流程。

真实 CAD 建议先从 CAD 软件导出为 STL 或 OBJ，再作为 `scene_objects.json` 中的 `type="mesh"` 障碍物输入。本项目当前推荐统一使用 mm 作为单位；如果 CAD 导出单位不同，请通过 `scale` 做显式换算。

后续可以把该示例替换为真实工件、夹具或工作台 mesh。
