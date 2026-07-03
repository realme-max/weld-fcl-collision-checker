#pragma once

#include "config_types.h"

#include <fcl/fcl.h>

#include <memory>
#include <string>

struct MeshLoadResult {
    std::shared_ptr<fcl::CollisionGeometry<double>> geometry;
    std::size_t vertex_count{0};
    std::size_t triangle_count{0};
    std::string loader_name;
    BBox3D local_bbox;
};

class MeshLoader {
public:
    // 读取 STL/OBJ，提取 vertices + triangles，并构建 FCL BVHModel。
    // CAD 原始数模通常先导出为 STL/OBJ，再由碰撞检测模块读取三角网格。
    MeshLoadResult loadMeshAsFclGeometry(const std::string& mesh_path, double scale) const;
};
