#include "InfillGenerator.h"
#include <clipper2/clipper.h>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace pxl {

// Helper: generate parallel lines across a bounding box, then clip to region
static Polygons generate_parallel_lines(const ExPolygons& region, double spacing,
                                         double angle_deg)
{
    if (region.empty() || spacing <= 0) return {};

    // Compute bounding box of region in unscaled coords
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

    double angle_rad = angle_deg * M_PI / 180.0;
    double cos_a = std::cos(angle_rad);
    double sin_a = std::sin(angle_rad);

    // Rotate bounding box corners to find range in rotated space
    double diagonal = std::sqrt((max_x - min_x) * (max_x - min_x) +
                                 (max_y - min_y) * (max_y - min_y));
    double cx = (min_x + max_x) / 2.0;
    double cy = (min_y + max_y) / 2.0;

    // Generate lines perpendicular to the angle direction
    int num_lines = static_cast<int>(std::ceil(diagonal / spacing)) + 2;

    // Build subject (clipping region) for Clipper2
    Clipper2Lib::Paths64 clip_paths;
    for (const auto& ep : region) {
        Clipper2Lib::Path64 path;
        for (const auto& pt : ep.contour) {
            path.push_back(Clipper2Lib::Point64(pt.x(), pt.y()));
        }
        clip_paths.push_back(path);
    }

    // Generate lines as thin rectangles and intersect with clip region
    Polygons result;
    double line_length = diagonal * 2.0;

    for (int i = -num_lines / 2; i <= num_lines / 2; ++i) {
        double offset = i * spacing;

        // Line endpoints in rotated space, then transform back
        double lx1 = cx + offset * sin_a - line_length * cos_a;
        double ly1 = cy - offset * cos_a - line_length * sin_a;
        double lx2 = cx + offset * sin_a + line_length * cos_a;
        double ly2 = cy - offset * cos_a + line_length * sin_a;

        // Create a very thin polygon representing the line
        double hw = 0.001; // Half-width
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
                // Extract the centerline of the clipped thin polygon
                // Take midpoints of the long edges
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

// RectilinearInfill
Polygons RectilinearInfill::generate(const ExPolygons& region, double density,
                                      double line_spacing, double angle, int layer_index) const
{
    double effective_angle = angle + (layer_index % 2) * 90.0;
    return generate_parallel_lines(region, line_spacing, effective_angle);
}

// GridInfill
Polygons GridInfill::generate(const ExPolygons& region, double density,
                               double line_spacing, double angle, int layer_index) const
{
    auto lines1 = generate_parallel_lines(region, line_spacing, angle);
    auto lines2 = generate_parallel_lines(region, line_spacing, angle + 90.0);
    lines1.insert(lines1.end(), lines2.begin(), lines2.end());
    return lines1;
}

// ConcentricInfill
Polygons ConcentricInfill::generate(const ExPolygons& region, double density,
                                     double line_spacing, double angle, int layer_index) const
{
    Polygons result;
    ExPolygons current = region;

    while (!current.empty()) {
        for (const auto& ep : current) {
            result.push_back(ep.contour);
        }

        // Offset inward
        Clipper2Lib::Paths64 paths;
        for (const auto& ep : current) {
            Clipper2Lib::Path64 path;
            for (const auto& pt : ep.contour) {
                path.push_back(Clipper2Lib::Point64(pt.x(), pt.y()));
            }
            paths.push_back(path);
        }

        auto inflated = Clipper2Lib::InflatePaths(paths,
            -static_cast<double>(scale_(line_spacing)),
            Clipper2Lib::JoinType::Miter,
            Clipper2Lib::EndType::Polygon);

        current.clear();
        for (const auto& path : inflated) {
            if (Clipper2Lib::Area(path) > 0) {
                ExPolygon ep;
                for (const auto& pt : path) {
                    ep.contour.push_back(Point(pt.x, pt.y));
                }
                current.push_back(std::move(ep));
            }
        }
    }

    return result;
}

// TriangleInfill
Polygons TriangleInfill::generate(const ExPolygons& region, double density,
                                   double line_spacing, double angle, int layer_index) const
{
    double base_angle = angle + (layer_index % 3) * 60.0;
    return generate_parallel_lines(region, line_spacing, base_angle);
}

// HoneycombInfill
Polygons HoneycombInfill::generate(const ExPolygons& region, double density,
                                     double line_spacing, double angle, int layer_index) const
{
    if (region.empty() || line_spacing <= 0) return {};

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

    Clipper2Lib::Paths64 clip_paths;
    for (const auto& ep : region) {
        Clipper2Lib::Path64 path;
        for (const auto& pt : ep.contour) {
            path.push_back(Clipper2Lib::Point64(pt.x(), pt.y()));
        }
        clip_paths.push_back(path);
    }

    Polygons result;
    double hex_w = line_spacing * 2.0;
    double hex_h = line_spacing * std::sqrt(3.0);
    bool odd_layer = (layer_index % 2) != 0;
    double x_offset = odd_layer ? hex_w * 0.5 : 0.0;

    // Generate honeycomb zigzag lines
    for (double y = min_y - hex_h; y <= max_y + hex_h; y += hex_h) {
        Polygon poly;
        bool going_right = true;
        for (double x = min_x - hex_w + x_offset; x <= max_x + hex_w; x += hex_w * 0.5) {
            double py = y + (going_right ? 0 : hex_h * 0.5);
            poly.push_back(Point(scale_(x), scale_(py)));
            going_right = !going_right;
        }

        if (poly.size() < 2) continue;

        // Clip against region
        Clipper2Lib::Path64 line_path;
        double hw = 0.001;
        for (size_t i = 0; i + 1 < poly.size(); ++i) {
            Clipper2Lib::Path64 segment;
            double x1 = unscale_(poly[i].x());
            double y1 = unscale_(poly[i].y());
            double x2 = unscale_(poly[i+1].x());
            double y2 = unscale_(poly[i+1].y());

            double dx = x2 - x1;
            double dy = y2 - y1;
            double len = std::sqrt(dx*dx + dy*dy);
            if (len < 1e-10) continue;
            double nx = -dy / len * hw;
            double ny = dx / len * hw;

            segment.push_back(Clipper2Lib::Point64(scale_(x1 + nx), scale_(y1 + ny)));
            segment.push_back(Clipper2Lib::Point64(scale_(x2 + nx), scale_(y2 + ny)));
            segment.push_back(Clipper2Lib::Point64(scale_(x2 - nx), scale_(y2 - ny)));
            segment.push_back(Clipper2Lib::Point64(scale_(x1 - nx), scale_(y1 - ny)));

            Clipper2Lib::Clipper64 clipper;
            clipper.AddSubject({segment});
            clipper.AddClip(clip_paths);
            Clipper2Lib::Paths64 solution;
            clipper.Execute(Clipper2Lib::ClipType::Intersection,
                            Clipper2Lib::FillRule::NonZero, solution);

            for (const auto& sol : solution) {
                if (sol.size() >= 2) {
                    Polygon p;
                    if (sol.size() == 4) {
                        coord_t mx1 = (sol[0].x + sol[3].x) / 2;
                        coord_t my1 = (sol[0].y + sol[3].y) / 2;
                        coord_t mx2 = (sol[1].x + sol[2].x) / 2;
                        coord_t my2 = (sol[1].y + sol[2].y) / 2;
                        p.push_back(Point(mx1, my1));
                        p.push_back(Point(mx2, my2));
                    } else {
                        for (const auto& pt : sol) {
                            p.push_back(Point(pt.x, pt.y));
                        }
                    }
                    result.push_back(std::move(p));
                }
            }
        }
    }

    return result;
}

// GyroidInfill
Polygons GyroidInfill::generate(const ExPolygons& region, double density,
                                  double line_spacing, double angle, int layer_index) const
{
    if (region.empty() || line_spacing <= 0) return {};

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

    Clipper2Lib::Paths64 clip_paths;
    for (const auto& ep : region) {
        Clipper2Lib::Path64 path;
        for (const auto& pt : ep.contour) {
            path.push_back(Clipper2Lib::Point64(pt.x(), pt.y()));
        }
        clip_paths.push_back(path);
    }

    Polygons result;
    double wave_period = line_spacing * 2.0;
    double phase = layer_index * M_PI / 4.0;
    double step = line_spacing * 0.2; // Resolution of the wave

    // Generate sine wave lines
    for (double y_base = min_y - wave_period; y_base <= max_y + wave_period; y_base += line_spacing) {
        Polygon wave_poly;
        for (double x = min_x - 1.0; x <= max_x + 1.0; x += step) {
            double y_offset = (wave_period / (2.0 * M_PI)) * std::sin(2.0 * M_PI * x / wave_period + phase);
            wave_poly.push_back(Point(scale_(x), scale_(y_base + y_offset)));
        }

        if (wave_poly.size() < 2) continue;

        // Clip wave segments against region
        for (size_t i = 0; i + 1 < wave_poly.size(); ++i) {
            double x1 = unscale_(wave_poly[i].x());
            double y1 = unscale_(wave_poly[i].y());
            double x2 = unscale_(wave_poly[i+1].x());
            double y2 = unscale_(wave_poly[i+1].y());

            double dx = x2 - x1;
            double dy = y2 - y1;
            double len = std::sqrt(dx*dx + dy*dy);
            if (len < 1e-10) continue;
            double hw = 0.001;
            double nx = -dy / len * hw;
            double ny = dx / len * hw;

            Clipper2Lib::Path64 segment;
            segment.push_back(Clipper2Lib::Point64(scale_(x1 + nx), scale_(y1 + ny)));
            segment.push_back(Clipper2Lib::Point64(scale_(x2 + nx), scale_(y2 + ny)));
            segment.push_back(Clipper2Lib::Point64(scale_(x2 - nx), scale_(y2 - ny)));
            segment.push_back(Clipper2Lib::Point64(scale_(x1 - nx), scale_(y1 - ny)));

            Clipper2Lib::Clipper64 clipper;
            clipper.AddSubject({segment});
            clipper.AddClip(clip_paths);
            Clipper2Lib::Paths64 solution;
            clipper.Execute(Clipper2Lib::ClipType::Intersection,
                            Clipper2Lib::FillRule::NonZero, solution);

            for (const auto& sol : solution) {
                if (sol.size() >= 2) {
                    Polygon p;
                    if (sol.size() == 4) {
                        coord_t mx1 = (sol[0].x + sol[3].x) / 2;
                        coord_t my1 = (sol[0].y + sol[3].y) / 2;
                        coord_t mx2 = (sol[1].x + sol[2].x) / 2;
                        coord_t my2 = (sol[1].y + sol[2].y) / 2;
                        p.push_back(Point(mx1, my1));
                        p.push_back(Point(mx2, my2));
                    } else {
                        for (const auto& pt : sol) {
                            p.push_back(Point(pt.x, pt.y));
                        }
                    }
                    result.push_back(std::move(p));
                }
            }
        }
    }

    return result;
}

// CubicInfill
Polygons CubicInfill::generate(const ExPolygons& region, double density,
                                 double line_spacing, double angle, int layer_index) const
{
    // Cubic infill alternates between 3 sets of parallel lines (0, 60, 120 degrees)
    double base_angle = angle + (layer_index % 3) * 60.0;
    return generate_parallel_lines(region, line_spacing, base_angle);
}

// LightningInfill
Polygons LightningInfill::generate(const ExPolygons& region, double density,
                                     double line_spacing, double angle, int layer_index) const
{
    // Lightning infill: sparse internal support that only fills where needed
    // Basic implementation: widely-spaced rectilinear with alternating angle
    double effective_spacing = line_spacing * 3.0; // Much sparser
    double effective_angle = angle + (layer_index % 4) * 45.0;
    return generate_parallel_lines(region, effective_spacing, effective_angle);
}

// InfillGenerator
InfillGenerator::InfillGenerator(const Settings& settings) {
    density_ = settings.getDouble(setting::INFILL_DENSITY) / 100.0;
    extrusion_width_ = settings.getDouble(setting::EXTRUSION_WIDTH);
    infill_angle_ = settings.getDouble(setting::INFILL_ANGLE);

    std::string pattern_name = settings.getString(setting::INFILL_PATTERN);

    if (pattern_name == "rectilinear") {
        pattern_ = std::make_unique<RectilinearInfill>();
    } else if (pattern_name == "grid") {
        pattern_ = std::make_unique<GridInfill>();
    } else if (pattern_name == "concentric") {
        pattern_ = std::make_unique<ConcentricInfill>();
    } else if (pattern_name == "triangles") {
        pattern_ = std::make_unique<TriangleInfill>();
    } else if (pattern_name == "honeycomb") {
        pattern_ = std::make_unique<HoneycombInfill>();
    } else if (pattern_name == "gyroid") {
        pattern_ = std::make_unique<GyroidInfill>();
    } else if (pattern_name == "cubic") {
        pattern_ = std::make_unique<CubicInfill>();
    } else if (pattern_name == "lightning") {
        pattern_ = std::make_unique<LightningInfill>();
    } else {
        pattern_ = std::make_unique<GridInfill>(); // Default
    }
}

Polygons InfillGenerator::generate(const ExPolygons& region, int layer_index) const {
    if (density_ <= 0 || region.empty()) return {};

    double line_spacing = extrusion_width_ / density_;
    return pattern_->generate(region, density_, line_spacing, infill_angle_, layer_index);
}

} // namespace pxl
