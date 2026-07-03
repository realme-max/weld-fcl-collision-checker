#include "json_io.h"

#include <nlohmann/json.hpp>

#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <stdexcept>

namespace {

using json = nlohmann::json;

std::runtime_error jsonError(const std::string& path, const std::string& message) {
    return std::runtime_error(path + ": " + message);
}

json readJsonFile(const std::string& path) {
    std::ifstream input(path);
    if (!input) {
        throw jsonError(path, "cannot open file.");
    }

    try {
        json data;
        input >> data;
        return data;
    } catch (const json::parse_error& ex) {
        throw jsonError(path, std::string("JSON parse error: ") + ex.what());
    }
}

const json& requireField(const json& data, const std::string& field, const std::string& context, const std::string& path) {
    if (!data.contains(field)) {
        throw jsonError(path, context + " missing required field '" + field + "'.");
    }
    return data.at(field);
}

std::string requireString(const json& data, const std::string& field, const std::string& context, const std::string& path) {
    const auto& value = requireField(data, field, context, path);
    if (!value.is_string()) {
        throw jsonError(path, context + " field '" + field + "' must be a string.");
    }
    const auto parsed = value.get<std::string>();
    if (parsed.empty()) {
        throw jsonError(path, context + " field '" + field + "' must not be empty.");
    }
    return parsed;
}

double requireNumber(const json& data, const std::string& field, const std::string& context, const std::string& path) {
    const auto& value = requireField(data, field, context, path);
    if (!value.is_number()) {
        throw jsonError(path, context + " field '" + field + "' must be a number.");
    }
    return value.get<double>();
}

double optionalNumber(const json& data, const std::string& field, double fallback, const std::string& context, const std::string& path) {
    if (!data.contains(field)) {
        return fallback;
    }
    if (!data.at(field).is_number()) {
        throw jsonError(path, context + " field '" + field + "' must be a number.");
    }
    return data.at(field).get<double>();
}

bool optionalBool(const json& data, const std::string& field, bool fallback, const std::string& context, const std::string& path) {
    if (!data.contains(field)) {
        return fallback;
    }
    if (!data.at(field).is_boolean()) {
        throw jsonError(path, context + " field '" + field + "' must be a boolean.");
    }
    return data.at(field).get<bool>();
}

std::string optionalString(const json& data, const std::string& field, const std::string& fallback, const std::string& context, const std::string& path) {
    if (!data.contains(field)) {
        return fallback;
    }
    if (!data.at(field).is_string()) {
        throw jsonError(path, context + " field '" + field + "' must be a string.");
    }
    return data.at(field).get<std::string>();
}

Pose6D readPose(const json& data, const std::string& context, const std::string& path) {
    if (!data.is_object()) {
        throw jsonError(path, context + " must be an object.");
    }

    Pose6D pose;
    pose.x = optionalNumber(data, "x", 0.0, context, path);
    pose.y = optionalNumber(data, "y", 0.0, context, path);
    pose.z = optionalNumber(data, "z", 0.0, context, path);
    pose.rx = optionalNumber(data, "rx", 0.0, context, path);
    pose.ry = optionalNumber(data, "ry", 0.0, context, path);
    pose.rz = optionalNumber(data, "rz", 0.0, context, path);
    return pose;
}

std::vector<double> readSize(const json& data, const std::string& context, const std::string& path) {
    const auto& value = requireField(data, "size", context, path);
    if (!value.is_array()) {
        throw jsonError(path, context + " field 'size' must be an array.");
    }

    std::vector<double> size;
    size.reserve(value.size());
    for (const auto& item : value) {
        if (!item.is_number()) {
            throw jsonError(path, context + " field 'size' must contain only numbers.");
        }
        size.push_back(item.get<double>());
    }
    return size;
}

json vectorToJsonArray(const std::vector<double>& values) {
    json array = json::array();
    for (double value : values) {
        array.push_back(value);
    }
    return array;
}

json bboxToJson(const BBox3D& bbox) {
    return {
        {"min", vectorToJsonArray(bbox.min)},
        {"max", vectorToJsonArray(bbox.max)},
        {"extent", vectorToJsonArray(bbox.extent)},
        {"center", vectorToJsonArray(bbox.center)},
        {"diagonal", bbox.diagonal},
    };
}

json poseToJson(const Pose6D& pose) {
    return {
        {"x", pose.x},
        {"y", pose.y},
        {"z", pose.z},
        {"rx", pose.rx},
        {"ry", pose.ry},
        {"rz", pose.rz},
    };
}

json diagnosticsToJson(const SceneDiagnostics& diagnostics) {
    json data;
    data["tool"] = {
        {"name", diagnostics.tool.name},
        {"type", diagnostics.tool.type},
        {"radius", diagnostics.tool.radius},
        {"length", diagnostics.tool.length},
        {"tcp_offset", vectorToJsonArray(diagnostics.tool.tcp_offset)},
        {"approx_bbox_extent", vectorToJsonArray(diagnostics.tool.approx_bbox_extent)},
    };
    data["trajectory"] = {
        {"point_count", diagnostics.trajectory.point_count},
        {"start_position", vectorToJsonArray(diagnostics.trajectory.start_position)},
        {"end_position", vectorToJsonArray(diagnostics.trajectory.end_position)},
        {"bbox", bboxToJson(diagnostics.trajectory.bbox)},
        {"estimated_path_length", diagnostics.trajectory.estimated_path_length},
    };

    data["scene_objects"] = json::array();
    for (const auto& object : diagnostics.scene_objects) {
        data["scene_objects"].push_back({
            {"name", object.name},
            {"type", object.type},
            {"enabled", object.enabled},
            {"mesh_path", object.mesh_path},
            {"mesh_loader", object.mesh_loader},
            {"vertices_count", object.vertices_count},
            {"triangles_count", object.triangles_count},
            {"unit", object.unit},
            {"scale", object.scale},
            {"pose", poseToJson(object.pose)},
            {"local_bbox", bboxToJson(object.local_bbox)},
            {"world_bbox", bboxToJson(object.world_bbox)},
        });
    }

    data["warnings"] = json::array();
    for (const auto& warning : diagnostics.warnings) {
        data["warnings"].push_back({
            {"level", warning.level},
            {"category", warning.category},
            {"object_name", warning.object_name},
            {"message", warning.message},
        });
    }
    return data;
}

json metadataToJson(const ReportMetadata& metadata, const std::string& mode = "") {
    json data = {
        {"project", metadata.project},
        {"step", metadata.step},
        {"tool_config", metadata.tool_config},
        {"trajectory_config", metadata.trajectory_config},
        {"scene_config", metadata.scene_config},
        {"primitive_only", metadata.primitive_only},
        {"mesh_supported", metadata.mesh_supported},
        {"mesh_loader", metadata.mesh_loader},
        {"supported_mesh_formats", metadata.supported_mesh_formats},
        {"diagnostics_supported", metadata.diagnostics_supported},
        {"inspect_scene_supported", metadata.inspect_scene_supported},
    };
    if (!mode.empty()) {
        data["mode"] = mode;
    }
    return data;
}

}  // namespace

ToolModelConfig readToolModelConfig(const std::string& path) {
    const auto data = readJsonFile(path);
    if (!data.is_object()) {
        throw jsonError(path, "tool_model.json root must be an object.");
    }

    ToolModelConfig config;
    config.name = requireString(data, "name", "tool_model", path);
    config.type = requireString(data, "type", "tool_model", path);
    config.radius = requireNumber(data, "radius", "tool_model", path);
    config.length = requireNumber(data, "length", "tool_model", path);
    config.tcp_offset = readPose(requireField(data, "tcp_offset", "tool_model", path), "tool_model.tcp_offset", path);
    return config;
}

std::vector<TrajectoryPoint> readTrajectory(const std::string& path) {
    const auto data = readJsonFile(path);
    if (!data.is_array()) {
        throw jsonError(path, "trajectory.json root must be an array.");
    }
    if (data.empty()) {
        throw jsonError(path, "trajectory must contain at least one point.");
    }

    std::vector<TrajectoryPoint> trajectory;
    trajectory.reserve(data.size());
    for (std::size_t i = 0; i < data.size(); ++i) {
        const auto& item = data.at(i);
        const std::string context = "trajectory[" + std::to_string(i) + "]";
        if (!item.is_object()) {
            throw jsonError(path, context + " must be an object.");
        }

        const auto& index_value = requireField(item, "index", context, path);
        if (!index_value.is_number_integer()) {
            throw jsonError(path, context + " field 'index' must be an integer.");
        }

        TrajectoryPoint point;
        point.index = index_value.get<int>();
        point.tcp_pose.x = requireNumber(item, "x", context, path);
        point.tcp_pose.y = requireNumber(item, "y", context, path);
        point.tcp_pose.z = requireNumber(item, "z", context, path);
        point.tcp_pose.rx = optionalNumber(item, "rx", 0.0, context, path);
        point.tcp_pose.ry = optionalNumber(item, "ry", 0.0, context, path);
        point.tcp_pose.rz = optionalNumber(item, "rz", 0.0, context, path);
        trajectory.push_back(point);
    }
    return trajectory;
}

std::vector<SceneObjectConfig> readSceneObjects(const std::string& path) {
    const auto data = readJsonFile(path);
    if (!data.is_array()) {
        throw jsonError(path, "scene_objects.json root must be an array.");
    }

    std::vector<SceneObjectConfig> objects;
    objects.reserve(data.size());
    for (std::size_t i = 0; i < data.size(); ++i) {
        const auto& item = data.at(i);
        const std::string context = "scene_objects[" + std::to_string(i) + "]";
        if (!item.is_object()) {
            throw jsonError(path, context + " must be an object.");
        }

        SceneObjectConfig object;
        object.name = requireString(item, "name", context, path);
        object.type = requireString(item, "type", context + " ('" + object.name + "')", path);
        object.enabled = optionalBool(item, "enabled", true, context + " ('" + object.name + "')", path);
        object.pose = item.contains("pose")
                          ? readPose(item.at("pose"), context + " ('" + object.name + "').pose", path)
                          : Pose6D{};
        object.mesh_path = optionalString(item, "mesh_path", "", context + " ('" + object.name + "')", path);
        object.unit = optionalString(item, "unit", "mm", context + " ('" + object.name + "')", path);
        object.scale = optionalNumber(item, "scale", 1.0, context + " ('" + object.name + "')", path);

        if (object.type == "box") {
            object.size = readSize(item, context + " ('" + object.name + "')", path);
        } else if (object.type == "sphere") {
            object.radius = requireNumber(item, "radius", context + " ('" + object.name + "')", path);
        } else if (object.type == "cylinder") {
            object.radius = requireNumber(item, "radius", context + " ('" + object.name + "')", path);
            object.length = requireNumber(item, "length", context + " ('" + object.name + "')", path);
        }

        objects.push_back(object);
    }
    return objects;
}

void writeCollisionReport(const std::string& path, const CollisionReport& report) {
    json data;
    data["metadata"] = metadataToJson(report.metadata);
    data["diagnostics"] = diagnosticsToJson(report.diagnostics);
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
            {"tool_position", vectorToJsonArray(result.tool_position)},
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

void writeSceneDiagnostics(
    const std::string& path,
    const SceneDiagnostics& diagnostics,
    const ReportMetadata& metadata,
    const std::string& mode) {
    json data = diagnosticsToJson(diagnostics);
    data["metadata"] = metadataToJson(metadata, mode);

    const std::filesystem::path output_path(path);
    if (output_path.has_parent_path()) {
        std::filesystem::create_directories(output_path.parent_path());
    }

    std::ofstream output(path);
    if (!output) {
        throw std::runtime_error("Cannot write scene diagnostics: " + path);
    }
    output << data.dump(4) << '\n';
}
