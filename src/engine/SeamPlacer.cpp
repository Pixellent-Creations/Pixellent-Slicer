#include "SeamPlacer.h"
#include <cmath>
#include <cstdlib>
#include <algorithm>
#include <random>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace pxl {

SeamPlacer::SeamPlacer(const std::string& mode)
    : mode_(mode) {}

double SeamPlacer::corner_angle(const Polygon& poly, size_t index) {
    if (poly.size() < 3) return M_PI;

    size_t n = poly.size();
    size_t prev = (index + n - 1) % n;
    size_t next = (index + 1) % n;

    double dx1 = static_cast<double>(poly[index].x() - poly[prev].x());
    double dy1 = static_cast<double>(poly[index].y() - poly[prev].y());
    double dx2 = static_cast<double>(poly[next].x() - poly[index].x());
    double dy2 = static_cast<double>(poly[next].y() - poly[index].y());

    double len1 = std::sqrt(dx1 * dx1 + dy1 * dy1);
    double len2 = std::sqrt(dx2 * dx2 + dy2 * dy2);

    if (len1 < 1e-10 || len2 < 1e-10) return M_PI;

    double cos_angle = (dx1 * dx2 + dy1 * dy2) / (len1 * len2);
    cos_angle = std::max(-1.0, std::min(1.0, cos_angle));
    return std::acos(cos_angle);
}

size_t SeamPlacer::nearest_point(const Polygon& polygon, const Vec2d& pos) const {
    if (polygon.empty()) return 0;

    size_t best = 0;
    double best_dist = std::numeric_limits<double>::max();

    for (size_t i = 0; i < polygon.size(); ++i) {
        double dx = unscale_(polygon[i].x()) - pos.x();
        double dy = unscale_(polygon[i].y()) - pos.y();
        double dist = dx * dx + dy * dy;
        if (dist < best_dist) {
            best_dist = dist;
            best = i;
        }
    }
    return best;
}

size_t SeamPlacer::aligned_point(const Polygon& polygon, int layer_index) const {
    // Pick a consistent point based on polygon geometry
    // Use the point closest to the rear-right corner for consistency
    if (polygon.empty()) return 0;

    // Find the point most toward the back-right
    size_t best = 0;
    double best_score = std::numeric_limits<double>::lowest();

    for (size_t i = 0; i < polygon.size(); ++i) {
        double x = unscale_(polygon[i].x());
        double y = unscale_(polygon[i].y());
        // Bias toward consistent corner: max Y and max X
        double score = y * 1.1 + x;
        if (score > best_score) {
            best_score = score;
            best = i;
        }
    }
    return best;
}

size_t SeamPlacer::rear_point(const Polygon& polygon) const {
    if (polygon.empty()) return 0;

    size_t best = 0;
    coord_t max_y = std::numeric_limits<coord_t>::lowest();

    for (size_t i = 0; i < polygon.size(); ++i) {
        if (polygon[i].y() > max_y) {
            max_y = polygon[i].y();
            best = i;
        }
    }
    return best;
}

size_t SeamPlacer::sharpest_corner(const Polygon& polygon) const {
    if (polygon.size() < 3) return 0;

    size_t best = 0;
    double min_angle = M_PI * 2;

    for (size_t i = 0; i < polygon.size(); ++i) {
        double angle = corner_angle(polygon, i);
        if (angle < min_angle) {
            min_angle = angle;
            best = i;
        }
    }
    return best;
}

size_t SeamPlacer::random_point(const Polygon& polygon) const {
    if (polygon.empty()) return 0;
    // Use a deterministic pseudo-random based on polygon size to avoid non-determinism
    return polygon.size() / 3;
}

size_t SeamPlacer::choose_seam_index(
    const Polygon& polygon,
    const Vec2d& last_position,
    int layer_index) const
{
    if (polygon.empty()) return 0;

    if (mode_ == "nearest") {
        return nearest_point(polygon, last_position);
    } else if (mode_ == "aligned") {
        return aligned_point(polygon, layer_index);
    } else if (mode_ == "rear") {
        return rear_point(polygon);
    } else if (mode_ == "sharpest_corner") {
        return sharpest_corner(polygon);
    } else if (mode_ == "random") {
        return random_point(polygon);
    }

    return nearest_point(polygon, last_position);
}

Polygon SeamPlacer::reorder_polygon(const Polygon& polygon, size_t start_index) {
    if (polygon.empty() || start_index >= polygon.size()) return polygon;
    if (start_index == 0) return polygon;

    Polygon reordered;
    reordered.reserve(polygon.size());
    for (size_t i = 0; i < polygon.size(); ++i) {
        reordered.push_back(polygon[(start_index + i) % polygon.size()]);
    }
    return reordered;
}

} // namespace pxl
