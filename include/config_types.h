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

struct BBox3D {
    std::vector<double> min{0.0, 0.0, 0.0};
    std::vector<double> max{0.0, 0.0, 0.0};
    std::vector<double> extent{0.0, 0.0, 0.0};
    std::vector<double> center{0.0, 0.0, 0.0};
    double diagonal{0.0};
};

struct ToolDiagnostics {
    std::string name;
    std::string type;
    double radius{0.0};
    double length{0.0};
    std::vector<double> tcp_offset;
    std::vector<double> approx_bbox_extent;
};

struct TrajectoryDiagnostics {
    int point_count{0};
    std::vector<double> start_position;
    std::vector<double> end_position;
    BBox3D bbox;
    double estimated_path_length{0.0};
};

struct SceneObjectDiagnostics {
    std::string name;
    std::string type;
    bool enabled{true};
    std::string mesh_path;
    std::string mesh_loader;
    int vertices_count{0};
    int triangles_count{0};
    std::string unit;
    double scale{1.0};
    Pose6D pose;
    BBox3D local_bbox;
    BBox3D world_bbox;
};

struct DiagnosticWarning {
    std::string level{"warning"};
    std::string category;
    std::string object_name;
    std::string message;
};

struct SceneDiagnostics {
    ToolDiagnostics tool;
    TrajectoryDiagnostics trajectory;
    std::vector<SceneObjectDiagnostics> scene_objects;
    std::vector<DiagnosticWarning> warnings;
};

struct ReportMetadata {
    std::string project{"weld_fcl_project"};
    std::string step{"Step 6"};
    std::string tool_config;
    std::string trajectory_config;
    std::string scene_config;
    bool primitive_only{false};
    bool mesh_supported{true};
    std::string mesh_loader{"assimp"};
    std::vector<std::string> supported_mesh_formats{"stl", "obj"};
    bool diagnostics_supported{true};
    bool inspect_scene_supported{true};
};

struct CollisionReport {
    ReportMetadata metadata;
    SceneDiagnostics diagnostics;
    bool safe{true};
    double safety_margin{5.0};
    double global_min_distance{0.0};
    int first_collision_index{-1};
    CollisionSummary summary;
    std::vector<TrajectoryPointResult> results;
};
