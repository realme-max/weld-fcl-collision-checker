#include "config_validator.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <iostream>
#include <set>
#include <stdexcept>
#include <string>

namespace {

void requirePositive(double value, const std::string& context, const std::string& field) {
    if (value <= 0.0) {
        throw std::runtime_error(context + " field '" + field + "' must be > 0.");
    }
}

bool isSupportedPrimitive(const std::string& type) {
    return type == "box" || type == "sphere" || type == "cylinder";
}

std::string lowerExtension(const std::filesystem::path& path) {
    auto ext = path.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return ext;
}

}  // namespace

void validateRuntimeConfig(
    const ToolModelConfig& tool_model,
    const std::vector<TrajectoryPoint>& trajectory,
    const std::vector<SceneObjectConfig>& scene_objects,
    double safety_margin) {
    if (safety_margin < 0.0) {
        throw std::runtime_error("safety_margin must be >= 0.");
    }

    if (tool_model.name.empty()) {
        throw std::runtime_error("tool_model field 'name' must be a non-empty string.");
    }
    if (tool_model.type != "cylinder") {
        throw std::runtime_error("Unsupported tool_model type '" + tool_model.type + "'. Supported types: cylinder.");
    }
    requirePositive(tool_model.radius, "tool_model", "radius");
    requirePositive(tool_model.length, "tool_model", "length");

    if (trajectory.empty()) {
        throw std::runtime_error("trajectory must contain at least one point.");
    }

    std::set<int> trajectory_indices;
    for (const auto& point : trajectory) {
        if (!trajectory_indices.insert(point.index).second) {
            std::cerr << "Warning: duplicate trajectory index detected: " << point.index << '\n';
        }
    }

    int enabled_scene_object_count = 0;
    for (const auto& object : scene_objects) {
        const std::string context = "scene object '" + object.name + "'";
        if (object.name.empty()) {
            throw std::runtime_error("scene object field 'name' must be a non-empty string.");
        }
        if (object.type.empty()) {
            throw std::runtime_error(context + " field 'type' must be a non-empty string.");
        }
        if (!object.enabled) {
            continue;
        }

        if (object.type == "mesh") {
            if (object.mesh_path.empty()) {
                throw std::runtime_error(context + " type 'mesh' requires non-empty field 'mesh_path'.");
            }
            if (!std::filesystem::exists(object.mesh_path)) {
                throw std::runtime_error(context + " mesh_path does not exist: " + object.mesh_path);
            }
            const auto ext = lowerExtension(std::filesystem::path(object.mesh_path));
            if (ext != ".stl" && ext != ".obj") {
                throw std::runtime_error(
                    context + " mesh_path '" + object.mesh_path + "' must have extension .stl or .obj.");
            }
            requirePositive(object.scale, context, "scale");
        } else if (!isSupportedPrimitive(object.type)) {
            throw std::runtime_error(
                context + " has unsupported type '" + object.type + "'. Supported types: box, sphere, cylinder, mesh.");
        } else if (object.type == "box") {
            if (object.size.size() != 3) {
                throw std::runtime_error(context + " field 'size' must contain exactly 3 values for type box.");
            }
            requirePositive(object.size[0], context, "size[0]");
            requirePositive(object.size[1], context, "size[1]");
            requirePositive(object.size[2], context, "size[2]");
        } else if (object.type == "sphere") {
            requirePositive(object.radius, context, "radius");
        } else if (object.type == "cylinder") {
            requirePositive(object.radius, context, "radius");
            requirePositive(object.length, context, "length");
        }

        ++enabled_scene_object_count;
    }

    if (enabled_scene_object_count == 0) {
        throw std::runtime_error("scene_objects must contain at least one enabled primitive or mesh object.");
    }
}
