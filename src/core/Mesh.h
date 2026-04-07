#pragma once

#include "Types.h"
#include <vector>
#include <string>

namespace pxl {

struct TriangleIndices {
    uint32_t v[3];
};

class TriangleMesh {
public:
    std::vector<Vec3f> vertices;
    std::vector<Vec3f> normals;         // Per-vertex normals
    std::vector<Vec3f> face_normals;    // Per-face normals
    std::vector<TriangleIndices> faces;

    void clear();
    bool empty() const;
    size_t face_count() const;
    size_t vertex_count() const;

    BoundingBox3d bounding_box() const;
    void compute_face_normals();
    void compute_vertex_normals();

    void transform(const Transform3d& t);
    void translate(const Vec3d& offset);
    void scale(const Vec3d& factors);
    void rotate(double angle_rad, const Vec3d& axis);
    void mirror(int axis); // 0=X, 1=Y, 2=Z
    void center_around_origin();
    void place_on_bed();

    bool is_manifold() const;
    int num_open_edges() const;
    double volume() const;
    double surface_area() const;

    void merge(const TriangleMesh& other);
};

} // namespace pxl
