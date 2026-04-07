#pragma once

#include <cmath>
#include <array>
#include <vector>
#include <limits>
#include <cstdint>
#include <string>

#include <Eigen/Core>
#include <Eigen/Geometry>

namespace pxl {

using Vec2d = Eigen::Vector2d;
using Vec2f = Eigen::Vector2f;
using Vec3d = Eigen::Vector3d;
using Vec3f = Eigen::Vector3f;
using Vec2i = Eigen::Vector2i;
using Vec3i = Eigen::Vector3i;
using Mat3d = Eigen::Matrix3d;
using Mat4d = Eigen::Matrix4d;
using Transform3d = Eigen::Affine3d;
using Quatd = Eigen::Quaterniond;

// Scaled integer coordinates for Clipper2 (nanometer precision)
using coord_t = int64_t;
constexpr double SCALING_FACTOR = 1e6;

inline coord_t scale_(double val) { return static_cast<coord_t>(val * SCALING_FACTOR); }
inline double unscale_(coord_t val) { return static_cast<double>(val) / SCALING_FACTOR; }

struct BoundingBox3d {
    Vec3d min_pt{std::numeric_limits<double>::max(),
                 std::numeric_limits<double>::max(),
                 std::numeric_limits<double>::max()};
    Vec3d max_pt{std::numeric_limits<double>::lowest(),
                 std::numeric_limits<double>::lowest(),
                 std::numeric_limits<double>::lowest()};

    void merge(const Vec3d& pt) {
        min_pt = min_pt.cwiseMin(pt);
        max_pt = max_pt.cwiseMax(pt);
    }

    void merge(const BoundingBox3d& other) {
        min_pt = min_pt.cwiseMin(other.min_pt);
        max_pt = max_pt.cwiseMax(other.max_pt);
    }

    Vec3d center() const { return (min_pt + max_pt) * 0.5; }
    Vec3d size() const { return max_pt - min_pt; }

    bool valid() const {
        return min_pt.x() <= max_pt.x() &&
               min_pt.y() <= max_pt.y() &&
               min_pt.z() <= max_pt.z();
    }
};

// Polygon types using Clipper2's integer coordinates
using Point = Eigen::Vector2<coord_t>;
using Points = std::vector<Point>;
using Polygon = std::vector<Point>;
using Polygons = std::vector<Polygon>;

// Classified polygon: outer shell (CCW) vs holes (CW)
struct ExPolygon {
    Polygon contour;       // Outer boundary (CCW winding)
    Polygons holes;        // Inner holes (CW winding)
};
using ExPolygons = std::vector<ExPolygon>;

enum class ExtrusionRole {
    None,
    Perimeter,
    ExternalPerimeter,
    InternalPerimeter,
    OverhangPerimeter,
    Infill,
    SolidInfill,
    TopSolidInfill,
    BottomSolidInfill,
    BridgeInfill,
    GapFill,
    Skirt,
    Brim,
    Raft,
    SupportMaterial,
    SupportInterface,
    Ironing,
    Travel,
    Wipe,
    Custom
};

inline const char* extrusion_role_name(ExtrusionRole role) {
    switch (role) {
        case ExtrusionRole::None:               return "None";
        case ExtrusionRole::Perimeter:          return "Perimeter";
        case ExtrusionRole::ExternalPerimeter:  return "External Perimeter";
        case ExtrusionRole::InternalPerimeter:  return "Internal Perimeter";
        case ExtrusionRole::OverhangPerimeter:  return "Overhang Perimeter";
        case ExtrusionRole::Infill:             return "Infill";
        case ExtrusionRole::SolidInfill:        return "Solid Infill";
        case ExtrusionRole::TopSolidInfill:     return "Top Solid Infill";
        case ExtrusionRole::BottomSolidInfill:  return "Bottom Solid Infill";
        case ExtrusionRole::BridgeInfill:       return "Bridge Infill";
        case ExtrusionRole::GapFill:            return "Gap Fill";
        case ExtrusionRole::Skirt:              return "Skirt";
        case ExtrusionRole::Brim:               return "Brim";
        case ExtrusionRole::Raft:               return "Raft";
        case ExtrusionRole::SupportMaterial:    return "Support Material";
        case ExtrusionRole::SupportInterface:   return "Support Interface";
        case ExtrusionRole::Ironing:            return "Ironing";
        case ExtrusionRole::Travel:             return "Travel";
        case ExtrusionRole::Wipe:               return "Wipe";
        case ExtrusionRole::Custom:             return "Custom";
    }
    return "Unknown";
}

} // namespace pxl
