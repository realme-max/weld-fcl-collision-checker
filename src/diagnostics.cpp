#include "diagnostics.h"

#include "mesh_loader.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>

namespace {

std::vector<double> posePosition(const Pose6D& pose) {
    return {pose.x, pose.y, pose.z};
}

double distance3(const std::vector<double>& a, const std::vector<double>& b) {
    if (a.size() != 3 || b.size() != 3) {
        return 0.0;
    }
    const double dx = a[0] - b[0];
    const double dy = a[1] - b[1];
    const double dz = a[2] - b[2];
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

double maxAbsCoordinate(const BBox3D& bbox) {
    double value = 0.0;
    for (double v : bbox.min) {
        value = std::max(value, std::abs(v));
    }
    for (double v : bbox.max) {
        value = std::max(value, std::abs(v));
    }
    return value;
}

double maxExtent(const BBox3D& bbox) {
    if (bbox.extent.empty()) {
        return 0.0;
    }
    return *std::max_element(bbox.extent.begin(), bbox.extent.end());
}

BBox3D makeCenteredBBox(const std::vector<double>& extent) {
    BBox3D bbox;
    bbox.extent = extent;
    bbox.min = {-extent[0] * 0.5, -extent[1] * 0.5, -extent[2] * 0.5};
    bbox.max = {extent[0] * 0.5, extent[1] * 0.5, extent[2] * 0.5};
    bbox.center = {0.0, 0.0, 0.0};
    bbox.diagonal = std::sqrt(extent[0] * extent[0] + extent[1] * extent[1] + extent[2] * extent[2]);
    return bbox;
}

void addWarning(
    SceneDiagnostics& diagnostics,
    const std::string& category,
    const std::string& object_name,
    const std::string& message) {
    diagnostics.warnings.push_back({"warning", category, object_name, message});
}

void addObjectWarnings(SceneDiagnostics& diagnostics, const SceneObjectDiagnostics& object) {
    if (!object.enabled) {
        return;
    }

    const double object_max_extent = maxExtent(object.world_bbox);
    if (object.type == "mesh" && object.unit == "mm" && object_max_extent < 1.0) {
        addWarning(
            diagnostics,
            "unit",
            object.name,
            "Mesh extent is very small for unit=mm. Check whether the CAD file is exported in meters or scale is missing.");
    }
    if (object_max_extent > 100000.0) {
        addWarning(diagnostics, "unit", object.name, "Mesh/object extent is very large. Check unit, scale, or CAD origin.");
    }
    if (object.scale < 0.001 || object.scale > 1000.0) {
        addWarning(diagnostics, "scale", object.name, "Scale is unusually small/large. Check unit conversion.");
    }
    if (maxAbsCoordinate(object.world_bbox) > 100000.0) {
        addWarning(diagnostics, "coordinate", object.name, "Object coordinate is very large. Check CAD origin or world frame.");
    }
}

void addGlobalWarnings(SceneDiagnostics& diagnostics) {
    if (diagnostics.trajectory.point_count > 1 && diagnostics.trajectory.estimated_path_length == 0.0) {
        addWarning(diagnostics, "trajectory", "", "Trajectory has multiple points but zero estimated path length.");
    }

    if (diagnostics.tool.length > 10000.0 || diagnostics.tool.radius > 1000.0) {
        addWarning(diagnostics, "tool", diagnostics.tool.name, "Tool size is unusually large. Check unit.");
    }

    double nearest_center_distance = std::numeric_limits<double>::infinity();
    double max_scene_diagonal = 0.0;
    for (const auto& object : diagnostics.scene_objects) {
        if (!object.enabled) {
            continue;
        }
        nearest_center_distance = std::min(
            nearest_center_distance,
            distance3(diagnostics.trajectory.bbox.center, object.world_bbox.center));
        max_scene_diagonal = std::max(max_scene_diagonal, object.world_bbox.diagonal);
    }

    if (std::isfinite(nearest_center_distance) && max_scene_diagonal > 0.0 &&
        nearest_center_distance > 10.0 * max_scene_diagonal) {
        addWarning(
            diagnostics,
            "coordinate",
            "",
            "Trajectory appears far away from scene objects. Check coordinate frame alignment.");
    }
}

SceneObjectDiagnostics buildPrimitiveObjectDiagnostics(const SceneObjectConfig& object) {
    SceneObjectDiagnostics diagnostics;
    diagnostics.name = object.name;
    diagnostics.type = object.type;
    diagnostics.enabled = object.enabled;
    diagnostics.unit = object.unit;
    diagnostics.scale = object.scale;
    diagnostics.pose = object.pose;

    if (object.type == "box" && object.size.size() == 3) {
        diagnostics.local_bbox = makeCenteredBBox(object.size);
    } else if (object.type == "sphere") {
        const double d = object.radius * 2.0;
        diagnostics.local_bbox = makeCenteredBBox({d, d, d});
    } else if (object.type == "cylinder") {
        diagnostics.local_bbox = makeCenteredBBox({object.radius * 2.0, object.radius * 2.0, object.length});
    }

    diagnostics.world_bbox = translateBBox(diagnostics.local_bbox, object.pose);
    return diagnostics;
}

}  // namespace

BBox3D makeBBoxFromPoints(const std::vector<std::vector<double>>& points) {
    if (points.empty()) {
        return {};
    }

    BBox3D bbox;
    bbox.min = points.front();
    bbox.max = points.front();
    for (const auto& point : points) {
        if (point.size() != 3) {
            continue;
        }
        bbox.min[0] = std::min(bbox.min[0], point[0]);
        bbox.min[1] = std::min(bbox.min[1], point[1]);
        bbox.min[2] = std::min(bbox.min[2], point[2]);
        bbox.max[0] = std::max(bbox.max[0], point[0]);
        bbox.max[1] = std::max(bbox.max[1], point[1]);
        bbox.max[2] = std::max(bbox.max[2], point[2]);
    }
    bbox.extent = {
        bbox.max[0] - bbox.min[0],
        bbox.max[1] - bbox.min[1],
        bbox.max[2] - bbox.min[2],
    };
    bbox.center = {
        (bbox.min[0] + bbox.max[0]) * 0.5,
        (bbox.min[1] + bbox.max[1]) * 0.5,
        (bbox.min[2] + bbox.max[2]) * 0.5,
    };
    bbox.diagonal = std::sqrt(
        bbox.extent[0] * bbox.extent[0] +
        bbox.extent[1] * bbox.extent[1] +
        bbox.extent[2] * bbox.extent[2]);
    return bbox;
}

BBox3D translateBBox(const BBox3D& bbox, const Pose6D& pose) {
    // Step 6 的 world_bbox 诊断先聚焦平移与 scale。rx/ry/rz 已保留，完整旋转 bbox 后续增强。
    BBox3D translated = bbox;
    translated.min = {bbox.min[0] + pose.x, bbox.min[1] + pose.y, bbox.min[2] + pose.z};
    translated.max = {bbox.max[0] + pose.x, bbox.max[1] + pose.y, bbox.max[2] + pose.z};
    translated.center = {bbox.center[0] + pose.x, bbox.center[1] + pose.y, bbox.center[2] + pose.z};
    return translated;
}

SceneDiagnostics buildSceneDiagnostics(
    const ToolModelConfig& tool_model,
    const std::vector<TrajectoryPoint>& trajectory,
    const std::vector<SceneObjectConfig>& scene_objects,
    bool verbose) {
    SceneDiagnostics diagnostics;
    diagnostics.tool.name = tool_model.name;
    diagnostics.tool.type = tool_model.type;
    diagnostics.tool.radius = tool_model.radius;
    diagnostics.tool.length = tool_model.length;
    diagnostics.tool.tcp_offset = {tool_model.tcp_offset.x, tool_model.tcp_offset.y, tool_model.tcp_offset.z};
    diagnostics.tool.approx_bbox_extent = {2.0 * tool_model.radius, 2.0 * tool_model.radius, tool_model.length};

    diagnostics.trajectory.point_count = static_cast<int>(trajectory.size());
    std::vector<std::vector<double>> trajectory_points;
    trajectory_points.reserve(trajectory.size());
    for (const auto& point : trajectory) {
        trajectory_points.push_back(posePosition(point.tcp_pose));
    }
    if (!trajectory_points.empty()) {
        diagnostics.trajectory.start_position = trajectory_points.front();
        diagnostics.trajectory.end_position = trajectory_points.back();
    }
    diagnostics.trajectory.bbox = makeBBoxFromPoints(trajectory_points);
    for (std::size_t i = 1; i < trajectory_points.size(); ++i) {
        diagnostics.trajectory.estimated_path_length += distance3(trajectory_points[i - 1], trajectory_points[i]);
    }

    const MeshLoader mesh_loader;
    for (const auto& object : scene_objects) {
        SceneObjectDiagnostics object_diag;
        if (object.type == "mesh" && object.enabled) {
            const auto mesh = mesh_loader.loadMeshAsFclGeometry(object.mesh_path, object.scale);
            object_diag.name = object.name;
            object_diag.type = object.type;
            object_diag.enabled = object.enabled;
            object_diag.mesh_path = object.mesh_path;
            object_diag.mesh_loader = mesh.loader_name;
            object_diag.vertices_count = static_cast<int>(mesh.vertex_count);
            object_diag.triangles_count = static_cast<int>(mesh.triangle_count);
            object_diag.unit = object.unit;
            object_diag.scale = object.scale;
            object_diag.pose = object.pose;
            object_diag.local_bbox = mesh.local_bbox;
            object_diag.world_bbox = translateBBox(mesh.local_bbox, object.pose);
        } else {
            object_diag = buildPrimitiveObjectDiagnostics(object);
        }

        addObjectWarnings(diagnostics, object_diag);
        diagnostics.scene_objects.push_back(object_diag);
    }

    addGlobalWarnings(diagnostics);

    if (verbose) {
        printDiagnosticsSummary(diagnostics);
    }
    return diagnostics;
}

void printDiagnosticsSummary(const SceneDiagnostics& diagnostics) {
    std::cout << "Step 6: scene diagnostics\n\n";
    std::cout << "Tool:\n"
              << "name = " << diagnostics.tool.name << '\n'
              << "type = " << diagnostics.tool.type << '\n'
              << "radius = " << diagnostics.tool.radius << '\n'
              << "length = " << diagnostics.tool.length << '\n';

    std::cout << "\nTrajectory:\n"
              << "points = " << diagnostics.trajectory.point_count << '\n'
              << "bbox min = [" << diagnostics.trajectory.bbox.min[0] << ", "
              << diagnostics.trajectory.bbox.min[1] << ", " << diagnostics.trajectory.bbox.min[2] << "]\n"
              << "bbox max = [" << diagnostics.trajectory.bbox.max[0] << ", "
              << diagnostics.trajectory.bbox.max[1] << ", " << diagnostics.trajectory.bbox.max[2] << "]\n"
              << "estimated path length = " << diagnostics.trajectory.estimated_path_length << '\n';

    std::cout << "\nScene objects:\n";
    for (std::size_t i = 0; i < diagnostics.scene_objects.size(); ++i) {
        const auto& object = diagnostics.scene_objects[i];
        std::cout << "[" << i << "] " << object.name << '\n'
                  << "type = " << object.type << '\n'
                  << "loader = " << object.mesh_loader << '\n'
                  << "vertices = " << object.vertices_count << '\n'
                  << "triangles = " << object.triangles_count << '\n'
                  << "unit = " << object.unit << '\n'
                  << "scale = " << object.scale << '\n'
                  << "local_bbox min = [" << object.local_bbox.min[0] << ", "
                  << object.local_bbox.min[1] << ", " << object.local_bbox.min[2] << "]\n"
                  << "local_bbox max = [" << object.local_bbox.max[0] << ", "
                  << object.local_bbox.max[1] << ", " << object.local_bbox.max[2] << "]\n"
                  << "world_bbox min = [" << object.world_bbox.min[0] << ", "
                  << object.world_bbox.min[1] << ", " << object.world_bbox.min[2] << "]\n"
                  << "world_bbox max = [" << object.world_bbox.max[0] << ", "
                  << object.world_bbox.max[1] << ", " << object.world_bbox.max[2] << "]\n";
    }

    std::cout << "\nDiagnostics:\n"
              << "warnings = " << diagnostics.warnings.size() << '\n';
    for (const auto& warning : diagnostics.warnings) {
        std::cout << "- [" << warning.category << "] " << warning.object_name << ": " << warning.message << '\n';
    }
}
