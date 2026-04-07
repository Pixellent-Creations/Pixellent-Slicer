#include "Mesh.h"
#include <cmath>
#include <unordered_map>
#include <unordered_set>

namespace pxl {

void TriangleMesh::clear() {
    vertices.clear();
    normals.clear();
    face_normals.clear();
    faces.clear();
}

bool TriangleMesh::empty() const { return faces.empty(); }
size_t TriangleMesh::face_count() const { return faces.size(); }
size_t TriangleMesh::vertex_count() const { return vertices.size(); }

BoundingBox3d TriangleMesh::bounding_box() const {
    BoundingBox3d bb;
    for (const auto& v : vertices) {
        bb.merge(Vec3d(v.x(), v.y(), v.z()));
    }
    return bb;
}

void TriangleMesh::compute_face_normals() {
    face_normals.resize(faces.size());
    for (size_t i = 0; i < faces.size(); ++i) {
        const auto& f = faces[i];
        Vec3f v0 = vertices[f.v[0]];
        Vec3f v1 = vertices[f.v[1]];
        Vec3f v2 = vertices[f.v[2]];
        Vec3f edge1 = v1 - v0;
        Vec3f edge2 = v2 - v0;
        Vec3f n = edge1.cross(edge2);
        float len = n.norm();
        if (len > 1e-10f) {
            n /= len;
        }
        face_normals[i] = n;
    }
}

void TriangleMesh::compute_vertex_normals() {
    normals.assign(vertices.size(), Vec3f::Zero());
    if (face_normals.size() != faces.size()) {
        compute_face_normals();
    }
    for (size_t i = 0; i < faces.size(); ++i) {
        const auto& f = faces[i];
        for (int j = 0; j < 3; ++j) {
            normals[f.v[j]] += face_normals[i];
        }
    }
    for (auto& n : normals) {
        float len = n.norm();
        if (len > 1e-10f) {
            n /= len;
        }
    }
}

void TriangleMesh::transform(const Transform3d& t) {
    for (auto& v : vertices) {
        Vec3d vd(v.x(), v.y(), v.z());
        Vec3d transformed = t * vd;
        v = Vec3f(static_cast<float>(transformed.x()),
                  static_cast<float>(transformed.y()),
                  static_cast<float>(transformed.z()));
    }
    compute_face_normals();
    compute_vertex_normals();
}

void TriangleMesh::translate(const Vec3d& offset) {
    for (auto& v : vertices) {
        v.x() += static_cast<float>(offset.x());
        v.y() += static_cast<float>(offset.y());
        v.z() += static_cast<float>(offset.z());
    }
}

void TriangleMesh::scale(const Vec3d& factors) {
    for (auto& v : vertices) {
        v.x() *= static_cast<float>(factors.x());
        v.y() *= static_cast<float>(factors.y());
        v.z() *= static_cast<float>(factors.z());
    }
    compute_face_normals();
    compute_vertex_normals();
}

void TriangleMesh::rotate(double angle_rad, const Vec3d& axis) {
    Transform3d t = Transform3d::Identity();
    t.rotate(Eigen::AngleAxisd(angle_rad, axis.normalized()));
    transform(t);
}

void TriangleMesh::mirror(int axis) {
    for (auto& v : vertices) {
        if (axis >= 0 && axis < 3) {
            v[axis] = -v[axis];
        }
    }
    // Flip face winding to maintain correct normals
    for (auto& f : faces) {
        std::swap(f.v[0], f.v[2]);
    }
    compute_face_normals();
    compute_vertex_normals();
}

void TriangleMesh::center_around_origin() {
    auto bb = bounding_box();
    Vec3d center = bb.center();
    translate(-center);
}

void TriangleMesh::place_on_bed() {
    auto bb = bounding_box();
    translate(Vec3d(0, 0, -bb.min_pt.z()));
}

bool TriangleMesh::is_manifold() const {
    return num_open_edges() == 0;
}

int TriangleMesh::num_open_edges() const {
    // Edge is represented as sorted pair of vertex indices
    struct EdgeHash {
        size_t operator()(const std::pair<uint32_t, uint32_t>& e) const {
            return std::hash<uint64_t>()(
                (static_cast<uint64_t>(e.first) << 32) | e.second);
        }
    };
    std::unordered_map<std::pair<uint32_t, uint32_t>, int, EdgeHash> edge_count;

    for (const auto& f : faces) {
        for (int i = 0; i < 3; ++i) {
            uint32_t a = f.v[i];
            uint32_t b = f.v[(i + 1) % 3];
            auto edge = std::make_pair(std::min(a, b), std::max(a, b));
            edge_count[edge]++;
        }
    }

    int open = 0;
    for (const auto& [edge, count] : edge_count) {
        if (count != 2) ++open;
    }
    return open;
}

double TriangleMesh::volume() const {
    double vol = 0.0;
    for (const auto& f : faces) {
        Vec3d v0(vertices[f.v[0]].x(), vertices[f.v[0]].y(), vertices[f.v[0]].z());
        Vec3d v1(vertices[f.v[1]].x(), vertices[f.v[1]].y(), vertices[f.v[1]].z());
        Vec3d v2(vertices[f.v[2]].x(), vertices[f.v[2]].y(), vertices[f.v[2]].z());
        vol += v0.dot(v1.cross(v2));
    }
    return std::abs(vol) / 6.0;
}

double TriangleMesh::surface_area() const {
    double area = 0.0;
    for (const auto& f : faces) {
        Vec3d v0(vertices[f.v[0]].x(), vertices[f.v[0]].y(), vertices[f.v[0]].z());
        Vec3d v1(vertices[f.v[1]].x(), vertices[f.v[1]].y(), vertices[f.v[1]].z());
        Vec3d v2(vertices[f.v[2]].x(), vertices[f.v[2]].y(), vertices[f.v[2]].z());
        area += (v1 - v0).cross(v2 - v0).norm() * 0.5;
    }
    return area;
}

void TriangleMesh::merge(const TriangleMesh& other) {
    uint32_t base = static_cast<uint32_t>(vertices.size());
    vertices.insert(vertices.end(), other.vertices.begin(), other.vertices.end());
    normals.insert(normals.end(), other.normals.begin(), other.normals.end());
    face_normals.insert(face_normals.end(), other.face_normals.begin(), other.face_normals.end());

    for (const auto& f : other.faces) {
        TriangleIndices nf;
        nf.v[0] = f.v[0] + base;
        nf.v[1] = f.v[1] + base;
        nf.v[2] = f.v[2] + base;
        faces.push_back(nf);
    }
}

} // namespace pxl
