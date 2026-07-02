#include "collision_checker.h"
#include "mesh_loader.h"

#include <fcl/fcl.h>

#include <cmath>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

using S = double;

constexpr S kPi = 3.14159265358979323846;

S degreesToRadians(S degrees) {
    return degrees * kPi / 180.0;
}

fcl::Transform3<S> poseToTransform(const Pose6D& pose) {
    // Transform3 表示物体在世界坐标系中的刚体变换：旋转 + 平移。
    // 当前 demo 的两个场景旋转都为 0；这里保留欧拉角转换，方便 Step 3 接入轨迹姿态。
    const Eigen::AngleAxis<S> roll(degreesToRadians(pose.rx), fcl::Vector3<S>::UnitX());
    const Eigen::AngleAxis<S> pitch(degreesToRadians(pose.ry), fcl::Vector3<S>::UnitY());
    const Eigen::AngleAxis<S> yaw(degreesToRadians(pose.rz), fcl::Vector3<S>::UnitZ());

    fcl::Transform3<S> transform = fcl::Transform3<S>::Identity();
    transform.linear() = (yaw * pitch * roll).toRotationMatrix();
    transform.translation() = fcl::Vector3<S>(pose.x, pose.y, pose.z);
    return transform;
}

std::shared_ptr<fcl::CollisionGeometry<S>> createSceneGeometry(const SceneObjectConfig& object) {
    if (object.type == "box") {
        if (object.size.size() != 3) {
            throw std::runtime_error("Scene object '" + object.name + "' box size must contain [x, y, z].");
        }
        return std::make_shared<fcl::Box<S>>(object.size[0], object.size[1], object.size[2]);
    }

    if (object.type == "sphere") {
        if (object.radius <= 0.0) {
            throw std::runtime_error("Scene object '" + object.name + "' sphere radius must be positive.");
        }
        return std::make_shared<fcl::Sphere<S>>(object.radius);
    }

    if (object.type == "cylinder") {
        if (object.radius <= 0.0 || object.length <= 0.0) {
            throw std::runtime_error("Scene object '" + object.name + "' cylinder radius/length must be positive.");
        }
        return std::make_shared<fcl::Cylinder<S>>(object.radius, object.length);
    }

    throw std::runtime_error("Unsupported primitive type for scene object '" + object.name + "': " + object.type);
}

std::string safetyStatus(bool collision, double min_distance, double safety_margin) {
    if (collision) {
        return "collision";
    }
    if (min_distance < safety_margin) {
        return "warning";
    }
    return "safe";
}

struct RuntimeObject {
    std::string name;
    std::shared_ptr<fcl::CollisionGeometry<S>> geometry;
    std::shared_ptr<fcl::CollisionObject<S>> object;
};

}  // namespace

CollisionCheckResult FclCollisionChecker::checkCylinderBox(
    const Pose6D& cylinder_pose,
    double cylinder_radius,
    double cylinder_length,
    const Pose6D& box_pose,
    double box_x,
    double box_y,
    double box_z) const {
    // CollisionGeometry 只描述物体自身几何形状，不包含世界坐标系位姿。
    const auto cylinder_geometry = std::make_shared<fcl::Cylinder<S>>(cylinder_radius, cylinder_length);
    const auto box_geometry = std::make_shared<fcl::Box<S>>(box_x, box_y, box_z);

    // CollisionObject = CollisionGeometry + Transform3，是 FCL 真正参与查询的对象。
    fcl::CollisionObject<S> cylinder_object(cylinder_geometry, poseToTransform(cylinder_pose));
    fcl::CollisionObject<S> box_object(box_geometry, poseToTransform(box_pose));

    // collide() 执行碰撞检测；CollisionResult 保存是否碰撞、接触信息等结果。
    fcl::CollisionRequest<S> collision_request;
    fcl::CollisionResult<S> collision_result;
    fcl::collide(&cylinder_object, &box_object, collision_request, collision_result);

    // distance() 执行最小距离计算；DistanceResult 保存最小距离、最近点等结果。
    fcl::DistanceRequest<S> distance_request;
    fcl::DistanceResult<S> distance_result;
    const S min_distance = fcl::distance(&cylinder_object, &box_object, distance_request, distance_result);

    CollisionCheckResult result;
    result.collision = collision_result.isCollision();
    result.min_distance = min_distance;
    result.object_a = "cylinder";
    result.object_b = "box";
    return result;
}

CollisionReport FclCollisionChecker::checkTrajectory(
    const ToolModelConfig& tool_model,
    const std::vector<TrajectoryPoint>& trajectory,
    const std::vector<SceneObjectConfig>& scene_objects,
    double safety_margin,
    bool verbose) const {
    if (tool_model.type != "cylinder") {
        throw std::runtime_error("Step 5 supports tool_model.type == 'cylinder' only.");
    }
    if (tool_model.radius <= 0.0 || tool_model.length <= 0.0) {
        throw std::runtime_error("Tool model cylinder radius/length must be positive.");
    }

    // FCL 几何体和场景对象在检测前统一创建，避免 main.cpp 直接接触 FCL 细节。
    const auto tool_geometry = std::make_shared<fcl::Cylinder<S>>(tool_model.radius, tool_model.length);
    fcl::CollisionObject<S> tool_object(tool_geometry);

    std::vector<RuntimeObject> runtime_objects;
    const MeshLoader mesh_loader;
    for (const auto& object_config : scene_objects) {
        if (!object_config.enabled) {
            continue;
        }

        std::shared_ptr<fcl::CollisionGeometry<S>> geometry;
        if (object_config.type == "mesh") {
            const auto loaded_mesh = mesh_loader.loadMeshAsFclGeometry(object_config.mesh_path, object_config.scale);
            geometry = loaded_mesh.geometry;
            if (verbose) {
                std::cout << "mesh loaded: object=" << object_config.name
                          << ", path=" << object_config.mesh_path
                          << ", vertices=" << loaded_mesh.vertex_count
                          << ", triangles=" << loaded_mesh.triangle_count
                          << ", scale=" << object_config.scale
                          << ", loader=" << loaded_mesh.loader_name << '\n';
            }
        } else {
            geometry = createSceneGeometry(object_config);
        }

        auto object = std::make_shared<fcl::CollisionObject<S>>(geometry, poseToTransform(object_config.pose));
        runtime_objects.push_back({object_config.name, geometry, object});
    }

    CollisionReport report;
    report.metadata.step = "Step 5";
    report.metadata.primitive_only = false;
    report.metadata.mesh_supported = true;
#ifdef WELD_FCL_HAS_ASSIMP
    report.metadata.mesh_loader = "assimp";
#else
    report.metadata.mesh_loader = "builtin_ascii_fallback";
#endif
    report.safe = true;
    report.safety_margin = safety_margin;
    report.first_collision_index = -1;
    report.summary.total_points = static_cast<int>(trajectory.size());
    report.results.reserve(trajectory.size());

    double global_min_distance = std::numeric_limits<double>::infinity();

    for (const auto& point : trajectory) {
        const auto tool_transform = poseToTransform(point.tcp_pose) * poseToTransform(tool_model.tcp_offset);
        tool_object.setTransform(tool_transform);
        tool_object.computeAABB();

        TrajectoryPointResult point_result;
        point_result.point_index = point.index;
        point_result.tool_position = {
            tool_transform.translation().x(),
            tool_transform.translation().y(),
            tool_transform.translation().z(),
        };
        point_result.min_distance = std::numeric_limits<double>::infinity();

        for (const auto& scene_object : runtime_objects) {
            fcl::CollisionRequest<S> collision_request;
            fcl::CollisionResult<S> collision_result;
            fcl::collide(&tool_object, scene_object.object.get(), collision_request, collision_result);

            if (collision_result.isCollision()) {
                point_result.collision = true;
                if (point_result.collided_object.empty()) {
                    point_result.collided_object = scene_object.name;
                    point_result.nearest_object = scene_object.name;
                }
                point_result.min_distance = 0.0;
                continue;
            }

            if (!point_result.collision) {
                fcl::DistanceRequest<S> distance_request;
                fcl::DistanceResult<S> distance_result;
                const S distance = fcl::distance(&tool_object, scene_object.object.get(), distance_request, distance_result);

                if (distance < point_result.min_distance) {
                    point_result.min_distance = distance;
                    point_result.nearest_object = scene_object.name;
                }
            }
        }

        if (runtime_objects.empty()) {
            point_result.min_distance = 0.0;
            point_result.nearest_object.clear();
        } else if (!std::isfinite(point_result.min_distance)) {
            point_result.min_distance = 0.0;
        }

        point_result.safety_status = safetyStatus(point_result.collision, point_result.min_distance, safety_margin);

        if (point_result.safety_status == "collision") {
            ++report.summary.collision_points;
            report.safe = false;
            if (report.first_collision_index < 0) {
                report.first_collision_index = point.index;
            }
        } else if (point_result.safety_status == "warning") {
            ++report.summary.warning_points;
            report.safe = false;
            global_min_distance = std::min(global_min_distance, point_result.min_distance);
        } else {
            ++report.summary.safe_points;
            global_min_distance = std::min(global_min_distance, point_result.min_distance);
        }

        report.results.push_back(point_result);
    }

    report.global_min_distance = std::isfinite(global_min_distance) ? global_min_distance : 0.0;
    return report;
}
