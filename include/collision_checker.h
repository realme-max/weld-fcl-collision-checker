#pragma once

#include "config_types.h"

#include <vector>

class FclCollisionChecker {
public:
    // 将 FCL 细节封装在 checker 内部，main.cpp 只需要提供几何参数和位姿。
    // 这样后续扩展 trajectory、JSON 配置、mesh 模型时，可以复用同一个检测入口。
    CollisionCheckResult checkCylinderBox(
        const Pose6D& cylinder_pose,
        double cylinder_radius,
        double cylinder_length,
        const Pose6D& box_pose,
        double box_x,
        double box_y,
        double box_z) const;

    // Step 3 主入口：根据工具模型、轨迹点和场景障碍物执行逐点碰撞/距离检测。
    CollisionReport checkTrajectory(
        const ToolModelConfig& tool_model,
        const std::vector<TrajectoryPoint>& trajectory,
        const std::vector<SceneObjectConfig>& scene_objects,
        double safety_margin,
        bool verbose = false) const;
};
