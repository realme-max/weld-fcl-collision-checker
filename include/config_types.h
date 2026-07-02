#pragma once

#include <string>
#include <vector>

// Pose6D 用于描述物体在世界坐标系中的位姿。
// x/y/z 为平移，rx/ry/rz 为欧拉角，单位为 degree。
struct Pose6D {
    double x{0.0};
    double y{0.0};
    double z{0.0};
    double rx{0.0};
    double ry{0.0};
    double rz{0.0};
};

struct ToolModelConfig {
    std::string name;
    std::string type;
    double radius{0.0};
    double length{0.0};
    Pose6D tcp_offset;
};

struct SceneObjectConfig {
    std::string name;
    std::string type;
    std::vector<double> size;
    double radius{0.0};
    double length{0.0};
    Pose6D pose;
    bool enabled{true};
    std::string mesh_path;
    std::string unit{"mm"};
    double scale{1.0};
};

struct TrajectoryPoint {
    int index{0};
    Pose6D tcp_pose;
};

struct CollisionCheckResult {
    bool collision{false};
    double min_distance{0.0};
    std::string object_a;
    std::string object_b;
};

struct TrajectoryPointResult {
    int point_index{0};
    std::vector<double> tool_position;
    bool collision{false};
    std::string collided_object;
    std::string nearest_object;
    double min_distance{0.0};
    std::string safety_status{"safe"};
};

struct CollisionSummary {
    int total_points{0};
    int safe_points{0};
    int warning_points{0};
    int collision_points{0};
};

struct CollisionReport {
    bool safe{true};
    double safety_margin{5.0};
    double global_min_distance{0.0};
    int first_collision_index{-1};
    CollisionSummary summary;
    std::vector<TrajectoryPointResult> results;
};
