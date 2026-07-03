#include "mesh_loader.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#ifdef WELD_FCL_HAS_ASSIMP
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#endif

namespace {

using S = double;

struct RawMesh {
    std::vector<fcl::Vector3<S>> vertices;
    std::vector<fcl::Triangle> triangles;
};

std::string lowerExtension(const std::filesystem::path& path) {
    auto ext = path.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return ext;
}

void ensureMeshPathSupported(const std::string& mesh_path) {
    const std::filesystem::path path(mesh_path);
    if (!std::filesystem::exists(path)) {
        throw std::runtime_error("Mesh file does not exist: " + mesh_path);
    }

    const auto ext = lowerExtension(path);
    if (ext != ".stl" && ext != ".obj") {
        throw std::runtime_error("Unsupported mesh extension for '" + mesh_path + "'. Supported formats: .stl, .obj");
    }
}

std::shared_ptr<fcl::CollisionGeometry<S>> buildBvhModel(const RawMesh& mesh, const std::string& mesh_path) {
    if (mesh.vertices.empty()) {
        throw std::runtime_error("Mesh has no vertices: " + mesh_path);
    }
    if (mesh.triangles.empty()) {
        throw std::runtime_error("Mesh has no triangles: " + mesh_path);
    }

    // FCL BVHModel 使用三角网格构建包围体层次结构，用于 mesh 的碰撞和距离查询。
    auto model = std::make_shared<fcl::BVHModel<fcl::OBBRSS<S>>>();
    model->beginModel();
    model->addSubModel(mesh.vertices, mesh.triangles);
    model->endModel();
    return model;
}

BBox3D computeLocalBBox(const RawMesh& mesh) {
    if (mesh.vertices.empty()) {
        return {};
    }

    BBox3D bbox;
    bbox.min = {mesh.vertices[0].x(), mesh.vertices[0].y(), mesh.vertices[0].z()};
    bbox.max = bbox.min;

    for (const auto& vertex : mesh.vertices) {
        bbox.min[0] = std::min(bbox.min[0], vertex.x());
        bbox.min[1] = std::min(bbox.min[1], vertex.y());
        bbox.min[2] = std::min(bbox.min[2], vertex.z());
        bbox.max[0] = std::max(bbox.max[0], vertex.x());
        bbox.max[1] = std::max(bbox.max[1], vertex.y());
        bbox.max[2] = std::max(bbox.max[2], vertex.z());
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

#ifdef WELD_FCL_HAS_ASSIMP
RawMesh loadWithAssimp(const std::string& mesh_path, double scale) {
    Assimp::Importer importer;
    const aiScene* scene = importer.ReadFile(
        mesh_path,
        aiProcess_Triangulate | aiProcess_JoinIdenticalVertices | aiProcess_SortByPType);

    if (!scene || !scene->HasMeshes()) {
        throw std::runtime_error("Assimp failed to load mesh '" + mesh_path + "': " + importer.GetErrorString());
    }

    RawMesh result;
    for (unsigned int mesh_index = 0; mesh_index < scene->mNumMeshes; ++mesh_index) {
        const aiMesh* mesh = scene->mMeshes[mesh_index];
        if (!mesh || mesh->mNumVertices == 0 || mesh->mNumFaces == 0) {
            continue;
        }

        const unsigned int vertex_offset = static_cast<unsigned int>(result.vertices.size());
        for (unsigned int i = 0; i < mesh->mNumVertices; ++i) {
            const auto& v = mesh->mVertices[i];
            result.vertices.emplace_back(v.x * scale, v.y * scale, v.z * scale);
        }

        for (unsigned int i = 0; i < mesh->mNumFaces; ++i) {
            const aiFace& face = mesh->mFaces[i];
            if (face.mNumIndices != 3) {
                throw std::runtime_error("Assimp returned non-triangle face for mesh: " + mesh_path);
            }
            result.triangles.emplace_back(
                vertex_offset + face.mIndices[0],
                vertex_offset + face.mIndices[1],
                vertex_offset + face.mIndices[2]);
        }
    }

    return result;
}
#endif

RawMesh loadAsciiStlFallback(const std::string& mesh_path, double scale) {
    std::ifstream input(mesh_path);
    if (!input) {
        throw std::runtime_error("Cannot open STL file: " + mesh_path);
    }

    RawMesh result;
    std::string word;
    std::vector<unsigned int> current_face;
    while (input >> word) {
        if (word == "vertex") {
            double x = 0.0;
            double y = 0.0;
            double z = 0.0;
            if (!(input >> x >> y >> z)) {
                throw std::runtime_error("Invalid ASCII STL vertex in: " + mesh_path);
            }
            result.vertices.emplace_back(x * scale, y * scale, z * scale);
            current_face.push_back(static_cast<unsigned int>(result.vertices.size() - 1));
            if (current_face.size() == 3) {
                result.triangles.emplace_back(current_face[0], current_face[1], current_face[2]);
                current_face.clear();
            }
        }
    }

    return result;
}

int parseObjIndex(const std::string& token, std::size_t vertex_count, const std::string& mesh_path) {
    const auto slash = token.find('/');
    const auto index_text = slash == std::string::npos ? token : token.substr(0, slash);
    if (index_text.empty()) {
        throw std::runtime_error("Invalid OBJ face index in: " + mesh_path);
    }

    const int raw_index = std::stoi(index_text);
    if (raw_index == 0) {
        throw std::runtime_error("OBJ indices are 1-based; got 0 in: " + mesh_path);
    }
    if (raw_index > 0) {
        return raw_index - 1;
    }
    return static_cast<int>(vertex_count) + raw_index;
}

RawMesh loadObjFallback(const std::string& mesh_path, double scale) {
    std::ifstream input(mesh_path);
    if (!input) {
        throw std::runtime_error("Cannot open OBJ file: " + mesh_path);
    }

    RawMesh result;
    std::string line;
    while (std::getline(input, line)) {
        std::istringstream stream(line);
        std::string tag;
        stream >> tag;
        if (tag == "v") {
            double x = 0.0;
            double y = 0.0;
            double z = 0.0;
            if (!(stream >> x >> y >> z)) {
                throw std::runtime_error("Invalid OBJ vertex in: " + mesh_path);
            }
            result.vertices.emplace_back(x * scale, y * scale, z * scale);
        } else if (tag == "f") {
            std::vector<int> face_indices;
            std::string token;
            while (stream >> token) {
                face_indices.push_back(parseObjIndex(token, result.vertices.size(), mesh_path));
            }
            if (face_indices.size() < 3) {
                throw std::runtime_error("OBJ face has fewer than 3 vertices in: " + mesh_path);
            }
            for (std::size_t i = 1; i + 1 < face_indices.size(); ++i) {
                result.triangles.emplace_back(face_indices[0], face_indices[i], face_indices[i + 1]);
            }
        }
    }

    return result;
}

RawMesh loadFallback(const std::string& mesh_path, double scale) {
    const auto ext = lowerExtension(std::filesystem::path(mesh_path));
    if (ext == ".stl") {
        return loadAsciiStlFallback(mesh_path, scale);
    }
    if (ext == ".obj") {
        return loadObjFallback(mesh_path, scale);
    }
    throw std::runtime_error("Unsupported mesh extension for '" + mesh_path + "'. Supported formats: .stl, .obj");
}

}  // namespace

MeshLoadResult MeshLoader::loadMeshAsFclGeometry(const std::string& mesh_path, double scale) const {
    if (scale <= 0.0) {
        throw std::runtime_error("Mesh scale must be > 0 for: " + mesh_path);
    }

    ensureMeshPathSupported(mesh_path);

    // CAD 原始格式往往包含曲面、装配和制造语义；碰撞检测更适合使用 STL/OBJ 三角网格。
    // STL/OBJ 被读取后会转换为 vertices + triangles，再交给 FCL BVHModel 建立加速结构。
#ifdef WELD_FCL_HAS_ASSIMP
    RawMesh mesh = loadWithAssimp(mesh_path, scale);
    const std::string loader_name = "assimp";
#else
    RawMesh mesh = loadFallback(mesh_path, scale);
    const std::string loader_name = "builtin_ascii_fallback";
#endif

    MeshLoadResult result;
    result.vertex_count = mesh.vertices.size();
    result.triangle_count = mesh.triangles.size();
    result.loader_name = loader_name;
    result.local_bbox = computeLocalBBox(mesh);
    result.geometry = buildBvhModel(mesh, mesh_path);
    return result;
}
