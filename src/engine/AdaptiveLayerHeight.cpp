#include "AdaptiveLayerHeight.h"
#include <cmath>
#include <algorithm>

namespace pxl {

AdaptiveLayerHeight::AdaptiveLayerHeight(double min_height, double max_height, double quality_factor)
    : min_height_(min_height)
    , max_height_(max_height)
    , quality_factor_(quality_factor) {}

double AdaptiveLayerHeight::curvature_at_z(const TriangleMesh& mesh, double z) const {
    // Estimate surface curvature by examining triangle normals near this Z height
    double total_slope = 0.0;
    int count = 0;

    for (const auto& face : mesh.faces) {
        const auto& v0 = mesh.vertices[face.v[0]];
        const auto& v1 = mesh.vertices[face.v[1]];
        const auto& v2 = mesh.vertices[face.v[2]];

        double min_z = std::min({static_cast<double>(v0.z()), static_cast<double>(v1.z()), static_cast<double>(v2.z())});
        double max_z = std::max({static_cast<double>(v0.z()), static_cast<double>(v1.z()), static_cast<double>(v2.z())});

        // Only consider triangles near this Z height
        if (z < min_z - max_height_ || z > max_z + max_height_) continue;

        // Compute face normal
        Vec3f edge1 = v1 - v0;
        Vec3f edge2 = v2 - v0;
        Vec3f normal = edge1.cross(edge2).normalized();

        // Slope relative to Z axis (0 = vertical, 1 = horizontal)
        double slope = std::abs(static_cast<double>(normal.z()));
        total_slope += slope;
        ++count;
    }

    if (count == 0) return 0.0;
    return total_slope / count;
}

std::vector<AdaptiveLayer> AdaptiveLayerHeight::compute(const TriangleMesh& mesh) const {
    std::vector<AdaptiveLayer> layers;

    auto bb = mesh.bounding_box();
    if (!bb.valid() || mesh.empty()) return layers;

    double z = bb.min_pt.z();
    double max_z = bb.max_pt.z();

    while (z < max_z) {
        // Compute curvature at this Z
        double curvature = curvature_at_z(mesh, z);

        // Higher curvature (horizontal faces) = use thicker layers
        // Lower curvature (steep faces) = use thinner layers
        double height;
        if (curvature > 0.9) {
            // Nearly horizontal, use max layer height
            height = max_height_;
        } else if (curvature < 0.1) {
            // Nearly vertical, use min layer height
            height = min_height_;
        } else {
            // Interpolate based on quality factor
            double t = curvature;
            t = std::pow(t, quality_factor_);
            height = min_height_ + t * (max_height_ - min_height_);
        }

        height = std::max(min_height_, std::min(max_height_, height));

        // Don't overshoot
        if (z + height > max_z) {
            height = max_z - z;
            if (height < min_height_ * 0.5) break;
        }

        z += height;
        layers.push_back({z, height});
    }

    return layers;
}

} // namespace pxl
