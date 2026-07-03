# Coordinate System Convention

## FCL World Frame

当前建议使用机器人基坐标系或工件基准坐标系作为 FCL world frame。所有 tool、trajectory、scene object 最终都应转换到这个统一 world frame 中。

## trajectory.json

`trajectory.json` 中每个点的 `x/y/z` 表示 TCP 在 world frame 下的位置。`rx/ry/rz` 表示 TCP 姿态，单位为 degree。

## tool_model.json

`tool_model.json` 中的 `tcp_offset` 表示焊枪几何体中心相对 TCP 的偏移。

```text
tool_geometry_pose = tcp_pose * tcp_offset
```

## scene_objects.json

`scene_objects.json` 中的 `pose` 表示 object local frame 到 world frame 的变换。

```text
world_pose = scene_object.pose * mesh_local_point
```

## Mesh Local Frame

mesh 文件自身坐标是 local frame。STL / OBJ 中的顶点会先按 `scale` 缩放，再由 scene object `pose` 放到 world frame。

## 单位建议

当前推荐统一使用 mm。

- CAD 如果以 mm 导出：`scale = 1.0`
- CAD 如果以 m 导出：建议 `scale = 1000.0`

不建议混用 m / mm。若 trajectory bbox 与 scene bbox 相距很远，应优先检查 world frame 是否一致。

## 常见诊断线索

- mesh bbox 尺寸小于 1 mm：优先检查 CAD 是否以 m 导出但缺少 `scale=1000`。
- mesh bbox 尺寸大于 100000 mm：优先检查单位、scale 或 CAD 原点。
- trajectory bbox 与 scene bbox 很远：优先检查机器人基坐标系、工件基准坐标系和 CAD 坐标系是否对齐。
- tool bbox 异常大：优先检查 tool_model 单位。

## 当前限制

Step 6 的 world bbox 主要用于平移和 scale 诊断。`rx/ry/rz` 字段已保留，完整旋转 bbox 后续增强。
