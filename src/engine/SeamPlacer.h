#pragma once

#include "../core/Types.h"
#include "../core/Settings.h"
#include <string>
#include <vector>

namespace pxl {

class SeamPlacer {
public:
    explicit SeamPlacer(const std::string& mode);

    size_t choose_seam_index(
        const Polygon& polygon,
        const Vec2d& last_position,
        int layer_index) const;

    static Polygon reorder_polygon(const Polygon& polygon, size_t start_index);

private:
    std::string mode_;

    size_t nearest_point(const Polygon& polygon, const Vec2d& pos) const;
    size_t aligned_point(const Polygon& polygon, int layer_index) const;
    size_t rear_point(const Polygon& polygon) const;
    size_t sharpest_corner(const Polygon& polygon) const;
    size_t random_point(const Polygon& polygon) const;

    static double corner_angle(const Polygon& poly, size_t index);
};

} // namespace pxl
