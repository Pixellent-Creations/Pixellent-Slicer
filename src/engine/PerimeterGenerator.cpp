#include "PerimeterGenerator.h"
#include <clipper2/clipper.h>
#include <cmath>

namespace pxl {

PerimeterGenerator::PerimeterGenerator(const Settings& settings) {
    wall_count_ = settings.getInt(setting::WALL_COUNT);
    extrusion_width_ = settings.getDouble(setting::EXTRUSION_WIDTH);
    detect_thin_walls_ = settings.getBool(setting::DETECT_THIN_WALLS);
    enable_gap_fill_ = settings.getBool(setting::ENABLE_GAP_FILL);
}

// Convert pxl::Polygon to Clipper2 Path64
static Clipper2Lib::Path64 to_clipper(const Polygon& poly) {
    Clipper2Lib::Path64 path;
    path.reserve(poly.size());
    for (const auto& pt : poly) {
        path.push_back(Clipper2Lib::Point64(pt.x(), pt.y()));
    }
    return path;
}

// Convert Clipper2 Path64 to pxl::Polygon
static Polygon from_clipper(const Clipper2Lib::Path64& path) {
    Polygon poly;
    poly.reserve(path.size());
    for (const auto& pt : path) {
        poly.push_back(Point(pt.x, pt.y));
    }
    return poly;
}

static Clipper2Lib::Paths64 expolygons_to_clipper(const ExPolygons& eps) {
    Clipper2Lib::Paths64 paths;
    for (const auto& ep : eps) {
        paths.push_back(to_clipper(ep.contour));
        for (const auto& hole : ep.holes) {
            paths.push_back(to_clipper(hole));
        }
    }
    return paths;
}

static ExPolygons clipper_to_expolygons(const Clipper2Lib::Paths64& paths) {
    ExPolygons result;
    for (const auto& path : paths) {
        double area = Clipper2Lib::Area(path);
        if (area > 0) {
            ExPolygon ep;
            ep.contour = from_clipper(path);
            result.push_back(std::move(ep));
        }
    }

    // Assign holes to their containing contour using point-in-polygon
    for (const auto& path : paths) {
        double area = Clipper2Lib::Area(path);
        if (area < 0 && !path.empty()) {
            Polygon hole = from_clipper(path);
            bool assigned = false;
            for (auto& ep : result) {
                Clipper2Lib::Path64 contour_path = to_clipper(ep.contour);
                if (Clipper2Lib::PointInPolygon(path[0], contour_path) !=
                    Clipper2Lib::PointInPolygonResult::IsOutside) {
                    ep.holes.push_back(std::move(hole));
                    assigned = true;
                    break;
                }
            }
            if (!assigned && !result.empty()) {
                result[0].holes.push_back(std::move(hole));
            }
        }
    }

    return result;
}

ExPolygons PerimeterGenerator::offset_expolygons(const ExPolygons& polys, double distance) const {
    auto paths = expolygons_to_clipper(polys);
    coord_t scaled_dist = scale_(distance);
    auto result = Clipper2Lib::InflatePaths(paths, static_cast<double>(scaled_dist),
                                             Clipper2Lib::JoinType::Miter,
                                             Clipper2Lib::EndType::Polygon);
    return clipper_to_expolygons(result);
}

PerimeterResult PerimeterGenerator::generate(const ExPolygons& slice_contours) const {
    PerimeterResult result;

    if (slice_contours.empty() || wall_count_ <= 0) {
        result.infill_area = slice_contours;
        return result;
    }

    ExPolygons current = slice_contours;

    for (int i = 0; i < wall_count_; ++i) {
        double offset;
        if (i == 0) {
            offset = -extrusion_width_ / 2.0;
        } else {
            offset = -extrusion_width_;
        }

        ExPolygons perimeter = offset_expolygons(current, offset);
        if (perimeter.empty()) break;

        result.perimeters.push_back(perimeter);

        // Next iteration works from the inner edge of this perimeter
        current = offset_expolygons(perimeter, -extrusion_width_ / 2.0);
    }

    // Remaining area after all perimeters is infill
    if (!result.perimeters.empty()) {
        result.infill_area = offset_expolygons(result.perimeters.back(), -extrusion_width_ / 2.0);
    }

    return result;
}

} // namespace pxl
