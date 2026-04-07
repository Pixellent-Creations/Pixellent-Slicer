#include "SupportGenerator.h"
#include <clipper2/clipper.h>
#include <cmath>
#include <algorithm>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace pxl {

SupportGenerator::SupportGenerator(const Settings& settings) {
    enabled_ = settings.getBool(setting::SUPPORT_ENABLE);
    overhang_angle_ = settings.getDouble(setting::SUPPORT_ANGLE);
    density_ = settings.getDouble(setting::SUPPORT_DENSITY) / 100.0;
    xy_distance_ = settings.getDouble(setting::SUPPORT_XY_DISTANCE);
    z_distance_ = settings.getDouble(setting::SUPPORT_Z_DISTANCE);
    interface_layers_ = settings.getInt(setting::SUPPORT_INTERFACE_LAYERS);
    pattern_ = settings.getString(setting::SUPPORT_PATTERN);
    extrusion_width_ = settings.getDouble(setting::EXTRUSION_WIDTH);
}

static Clipper2Lib::Paths64 eps_to_clipper(const ExPolygons& eps) {
    Clipper2Lib::Paths64 paths;
    for (const auto& ep : eps) {
        Clipper2Lib::Path64 path;
        for (const auto& pt : ep.contour) {
            path.push_back(Clipper2Lib::Point64(pt.x(), pt.y()));
        }
        paths.push_back(path);
        for (const auto& hole : ep.holes) {
            Clipper2Lib::Path64 hpath;
            for (const auto& pt : hole) {
                hpath.push_back(Clipper2Lib::Point64(pt.x(), pt.y()));
            }
            paths.push_back(hpath);
        }
    }
    return paths;
}

static ExPolygons clipper_to_eps(const Clipper2Lib::Paths64& paths) {
    ExPolygons result;
    for (const auto& path : paths) {
        double area = Clipper2Lib::Area(path);
        if (area > 0) {
            ExPolygon ep;
            for (const auto& pt : path) {
                ep.contour.push_back(Point(pt.x, pt.y));
            }
            result.push_back(std::move(ep));
        }
    }
    for (const auto& path : paths) {
        double area = Clipper2Lib::Area(path);
        if (area < 0 && !result.empty()) {
            Polygon hole;
            for (const auto& pt : path) {
                hole.push_back(Point(pt.x, pt.y));
            }
            result[0].holes.push_back(std::move(hole));
        }
    }
    return result;
}

ExPolygons SupportGenerator::detect_overhangs(
    const ExPolygons& current_contours,
    const ExPolygons& below_contours) const
{
    if (current_contours.empty()) return {};

    // Offset the below contours outward to account for the overhang angle
    auto below_paths = eps_to_clipper(below_contours);
    // Inset below by the XY distance, then diff with current
    auto inset_below = Clipper2Lib::InflatePaths(below_paths,
        -static_cast<double>(scale_(xy_distance_)),
        Clipper2Lib::JoinType::Miter,
        Clipper2Lib::EndType::Polygon);

    // Overhangs = areas in current layer not covered by the layer below
    Clipper2Lib::Clipper64 clipper;
    clipper.AddSubject(eps_to_clipper(current_contours));
    clipper.AddClip(inset_below);

    Clipper2Lib::Paths64 solution;
    clipper.Execute(Clipper2Lib::ClipType::Difference, Clipper2Lib::FillRule::NonZero, solution);

    // Filter out tiny areas
    ExPolygons overhangs;
    for (const auto& path : solution) {
        double area = std::abs(Clipper2Lib::Area(path));
        if (area > scale_(extrusion_width_) * scale_(extrusion_width_)) {
            ExPolygon ep;
            for (const auto& pt : path) {
                ep.contour.push_back(Point(pt.x, pt.y));
            }
            overhangs.push_back(std::move(ep));
        }
    }

    return overhangs;
}

Polygons SupportGenerator::generate_support_pattern(
    const ExPolygons& region, double spacing, double angle) const
{
    if (region.empty() || spacing <= 0) return {};

    double min_x = std::numeric_limits<double>::max();
    double min_y = std::numeric_limits<double>::max();
    double max_x = std::numeric_limits<double>::lowest();
    double max_y = std::numeric_limits<double>::lowest();

    for (const auto& ep : region) {
        for (const auto& pt : ep.contour) {
            double x = unscale_(pt.x());
            double y = unscale_(pt.y());
            min_x = std::min(min_x, x);
            min_y = std::min(min_y, y);
            max_x = std::max(max_x, x);
            max_y = std::max(max_y, y);
        }
    }

    double angle_rad = angle * M_PI / 180.0;
    double cos_a = std::cos(angle_rad);
    double sin_a = std::sin(angle_rad);
    double diagonal = std::sqrt((max_x - min_x) * (max_x - min_x) +
                                 (max_y - min_y) * (max_y - min_y));
    double cx = (min_x + max_x) / 2.0;
    double cy = (min_y + max_y) / 2.0;

    int num_lines = static_cast<int>(std::ceil(diagonal / spacing)) + 2;

    Clipper2Lib::Paths64 clip_paths = eps_to_clipper(region);
    Polygons result;
    double line_length = diagonal * 2.0;

    for (int i = -num_lines / 2; i <= num_lines / 2; ++i) {
        double offset = i * spacing;
        double lx1 = cx + offset * sin_a - line_length * cos_a;
        double ly1 = cy - offset * cos_a - line_length * sin_a;
        double lx2 = cx + offset * sin_a + line_length * cos_a;
        double ly2 = cy - offset * cos_a + line_length * sin_a;

        double hw = 0.001;
        double nx = -sin_a * hw;
        double ny = cos_a * hw;

        Clipper2Lib::Path64 line_path;
        line_path.push_back(Clipper2Lib::Point64(scale_(lx1 + nx), scale_(ly1 + ny)));
        line_path.push_back(Clipper2Lib::Point64(scale_(lx2 + nx), scale_(ly2 + ny)));
        line_path.push_back(Clipper2Lib::Point64(scale_(lx2 - nx), scale_(ly2 - ny)));
        line_path.push_back(Clipper2Lib::Point64(scale_(lx1 - nx), scale_(ly1 - ny)));

        Clipper2Lib::Clipper64 clipper;
        clipper.AddSubject({line_path});
        clipper.AddClip(clip_paths);

        Clipper2Lib::Paths64 solution;
        clipper.Execute(Clipper2Lib::ClipType::Intersection,
                        Clipper2Lib::FillRule::NonZero, solution);

        for (const auto& path : solution) {
            if (path.size() >= 2) {
                Polygon poly;
                if (path.size() == 4) {
                    coord_t mx1 = (path[0].x + path[3].x) / 2;
                    coord_t my1 = (path[0].y + path[3].y) / 2;
                    coord_t mx2 = (path[1].x + path[2].x) / 2;
                    coord_t my2 = (path[1].y + path[2].y) / 2;
                    poly.push_back(Point(mx1, my1));
                    poly.push_back(Point(mx2, my2));
                } else {
                    for (const auto& pt : path) {
                        poly.push_back(Point(pt.x, pt.y));
                    }
                }
                result.push_back(std::move(poly));
            }
        }
    }

    return result;
}

Polygons SupportGenerator::generate_interface_pattern(
    const ExPolygons& region, double spacing) const
{
    return generate_support_pattern(region, spacing, 0.0);
}

std::vector<SupportLayer> SupportGenerator::generate(
    const TriangleMesh& mesh,
    const std::vector<ExPolygons>& layer_contours,
    const std::vector<double>& z_heights) const
{
    std::vector<SupportLayer> result;
    if (!enabled_ || layer_contours.size() < 2) return result;

    size_t num_layers = layer_contours.size();

    // Detect overhangs per layer
    std::vector<ExPolygons> overhang_regions(num_layers);
    for (size_t i = 1; i < num_layers; ++i) {
        overhang_regions[i] = detect_overhangs(layer_contours[i], layer_contours[i - 1]);
    }

    // Build support volumes by dropping overhangs down to the build plate
    std::vector<ExPolygons> support_areas(num_layers);
    for (int i = static_cast<int>(num_layers) - 1; i >= 1; --i) {
        size_t idx = static_cast<size_t>(i);
        if (!overhang_regions[idx].empty() || !support_areas[idx].empty()) {
            // Union of overhang at this layer with support propagated from above
            ExPolygons combined;
            if (!overhang_regions[idx].empty() && !support_areas[idx].empty()) {
                Clipper2Lib::Clipper64 clipper;
                clipper.AddSubject(eps_to_clipper(overhang_regions[idx]));
                clipper.AddClip(eps_to_clipper(support_areas[idx]));
                Clipper2Lib::Paths64 solution;
                clipper.Execute(Clipper2Lib::ClipType::Union,
                                Clipper2Lib::FillRule::NonZero, solution);
                combined = clipper_to_eps(solution);
            } else if (!overhang_regions[idx].empty()) {
                combined = overhang_regions[idx];
            } else {
                combined = support_areas[idx];
            }

            // Subtract the model contour from support
            Clipper2Lib::Clipper64 subtract;
            auto support_paths = eps_to_clipper(combined);
            auto model_inset = Clipper2Lib::InflatePaths(
                eps_to_clipper(layer_contours[idx]),
                static_cast<double>(scale_(xy_distance_)),
                Clipper2Lib::JoinType::Miter,
                Clipper2Lib::EndType::Polygon);

            subtract.AddSubject(support_paths);
            subtract.AddClip(model_inset);
            Clipper2Lib::Paths64 final_support;
            subtract.Execute(Clipper2Lib::ClipType::Difference,
                             Clipper2Lib::FillRule::NonZero, final_support);

            support_areas[idx] = clipper_to_eps(final_support);

            // Propagate down
            if (idx > 0) {
                support_areas[idx - 1] = clipper_to_eps(final_support);
            }
        }
    }

    // Generate support patterns for each layer
    double support_spacing = (density_ > 0) ? (extrusion_width_ / density_) : extrusion_width_ * 5.0;
    double interface_spacing = extrusion_width_ * 1.2;

    result.resize(num_layers);
    for (size_t i = 0; i < num_layers; ++i) {
        result[i].z = z_heights[i];
        if (support_areas[i].empty()) continue;

        // Determine if this layer is a support interface (near the model)
        bool is_roof = false;
        bool is_floor = false;

        if (interface_layers_ > 0) {
            for (int j = 1; j <= interface_layers_ && i + static_cast<size_t>(j) < num_layers; ++j) {
                if (support_areas[i + static_cast<size_t>(j)].empty()) {
                    is_roof = true;
                    break;
                }
            }
            if (i > 0 && support_areas[i - 1].empty()) {
                is_floor = true;
            }
        }

        if (is_roof) {
            result[i].roof_lines = generate_interface_pattern(support_areas[i], interface_spacing);
        } else if (is_floor) {
            result[i].floor_lines = generate_interface_pattern(support_areas[i], interface_spacing);
        } else {
            result[i].base_lines = generate_support_pattern(
                support_areas[i], support_spacing, 0.0);
        }
    }

    return result;
}

} // namespace pxl
