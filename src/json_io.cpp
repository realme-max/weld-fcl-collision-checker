#include "json_io.h"

#include <nlohmann/json.hpp>

#include <filesystem>
#include <fstream>
#include <stdexcept>

namespace {

using json = nlohmann::json;

json readJsonFile(const std::string& path) {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("Cannot open JSON file: " + path);
    }

    json data;
    input >> data;
    return data;
}

Pose6D readPose(const json& data) {
    Pose6D pose;
    pose.x = data.value("x", 0.0);
    pose.y = data.value("y", 0.0);
    pose.z = data.value("z", 0.0);
    pose.rx = data.value("rx", 0.0);
    pose.ry = data.value("ry", 0.0);
    pose.rz = data.value("rz", 0.0);
    return pose;
}

json poseToJsonArray(const std::vector<double>& values) {
    json array = json::array();
    for (double value : values) {
        array.push_back(value);
    }
    return array;
}

}  // namespace

ToolModelConfig readToolModelConfig(const std::string& path) {
    const auto data = readJsonFile(path);

    ToolModelConfig config;
    config.name = data.value("name", "");
    config.type = data.value("type", "");
    config.radius = data.value("radius", 0.0);
    config.length = data.value("length", 0.0);
    config.tcp_offset = data.contains("tcp_offset") ? readPose(data.at("tcp_offset")) : Pose6D{};

    if (config.name.empty()) {
        throw std::runtime_error("tool_model.json requires non-empty field: name");
    }
    if (config.type.empty()) {
        throw std::runtime_error("tool_model.json requires non-empty field: type");
    }

    return config;
}

std::vector<TrajectoryPoint> readTrajectory(const std::string& path) {
    const auto data = readJsonFile(path);
    if (!data.is_array()) {
        throw std::runtime_error("trajectory.json must be a JSON array.");
    }

    std::vector<TrajectoryPoint> trajectory;
    trajectory.reserve(data.size());
    for (std::size_t i = 0; i < data.size(); ++i) {
        const auto& item = data.at(i);
        TrajectoryPoint point;
        point.index = item.value("index", static_cast<int>(i));
        point.tcp_pose = readPose(item);
        trajectory.push_back(point);
    }
    return trajectory;
}

std::vector<SceneObjectConfig> readSceneObjects(const std::string& path) {
    const auto data = readJsonFile(path);
    if (!data.is_array()) {
        throw std::runtime_error("scene_objects.json must be a JSON array.");
    }

    std::vector<SceneObjectConfig> objects;
    objects.reserve(data.size());
    for (const auto& item : data) {
        SceneObjectConfig object;
        object.name = item.value("name", "");
        object.type = item.value("type", "");
        object.size = item.value("size", std::vector<double>{});
        object.radius = item.value("radius", 0.0);
        object.length = item.value("length", 0.0);
        object.pose = item.contains("pose") ? readPose(item.at("pose")) : Pose6D{};
        object.enabled = item.value("enabled", true);
        object.mesh_path = item.value("mesh_path", "");
        object.unit = item.value("unit", "mm");
        object.scale = item.value("scale", 1.0);

        if (object.name.empty()) {
            throw std::runtime_error("Every scene object requires non-empty field: name");
        }
        if (object.type.empty()) {
            throw std::runtime_error("Scene object '" + object.name + "' requires non-empty field: type");
        }
        objects.push_back(object);
    }
    return objects;
}

void writeCollisionReport(const std::string& path, const CollisionReport& report) {
    json data;
    data["safe"] = report.safe;
    data["safety_margin"] = report.safety_margin;
    data["global_min_distance"] = report.global_min_distance;
    data["first_collision_index"] = report.first_collision_index;
    data["summary"] = {
        {"total_points", report.summary.total_points},
        {"safe_points", report.summary.safe_points},
        {"warning_points", report.summary.warning_points},
        {"collision_points", report.summary.collision_points},
    };
    data["results"] = json::array();

    for (const auto& result : report.results) {
        data["results"].push_back({
            {"point_index", result.point_index},
            {"tool_position", poseToJsonArray(result.tool_position)},
            {"collision", result.collision},
            {"collided_object", result.collided_object},
            {"nearest_object", result.nearest_object},
            {"min_distance", result.min_distance},
            {"safety_status", result.safety_status},
        });
    }

    const std::filesystem::path output_path(path);
    if (output_path.has_parent_path()) {
        std::filesystem::create_directories(output_path.parent_path());
    }

    std::ofstream output(path);
    if (!output) {
        throw std::runtime_error("Cannot write collision report: " + path);
    }
    output << data.dump(4) << '\n';
}
