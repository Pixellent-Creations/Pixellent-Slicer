#include "SpecialModes.h"
#include <cmath>
#include <random>
#include <clipper2/clipper.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace pxl {

// ---- IroningPass ----

IroningPass::IroningPass(const Settings& settings) {
    enabled_ = settings.getBool(setting::ENABLE_IRONING);
    flow_rate_ = settings.getDouble(setting::IRONING_FLOW) / 100.0;
    spacing_ = settings.getDouble(setting::IRONING_SPACING);
    speed_ = settings.getDouble(setting::IRONING_SPEED);
    extrusion_width_ = settings.getDouble(setting::EXTRUSION_WIDTH);
}

Polygons IroningPass::generate(const ExPolygons& top_surfaces) const {
    Polygons result;
    if (!enabled_ || top_surfaces.empty()) return result;

    for (const auto& ep : top_surfaces) {
        double min_x = std::numeric_limits<double>::max();
        double min_y = std::numeric_limits<double>::max();
        double max_x = std::numeric_limits<double>::lowest();
        double max_y = std::numeric_limits<double>::lowest();

        for (const auto& pt : ep.contour) {
            double x = unscale_(pt.x());
            double y = unscale_(pt.y());
            min_x = std::min(min_x, x);
            min_y = std::min(min_y, y);
            max_x = std::max(max_x, x);
            max_y = std::max(max_y, y);
        }

        Clipper2Lib::Paths64 clip_paths;
        Clipper2Lib::Path64 clip_path;
        for (const auto& pt : ep.contour) {
            clip_path.push_back(Clipper2Lib::Point64(pt.x(), pt.y()));
        }
        clip_paths.push_back(clip_path);

        double y = min_y + spacing_ / 2.0;
        bool dir = true;
        while (y <= max_y) {
            double x1 = dir ? min_x - 1.0 : max_x + 1.0;
            double x2 = dir ? max_x + 1.0 : min_x - 1.0;

            Clipper2Lib::Path64 line_poly;
            double hw = 0.001;
            line_poly.push_back(Clipper2Lib::Point64(scale_(x1), scale_(y - hw)));
            line_poly.push_back(Clipper2Lib::Point64(scale_(x2), scale_(y - hw)));
            line_poly.push_back(Clipper2Lib::Point64(scale_(x2), scale_(y + hw)));
            line_poly.push_back(Clipper2Lib::Point64(scale_(x1), scale_(y + hw)));

            Clipper2Lib::Clipper64 clipper;
            clipper.AddSubject({line_poly});
            clipper.AddClip(clip_paths);
            Clipper2Lib::Paths64 solution;
            clipper.Execute(Clipper2Lib::ClipType::Intersection,
                            Clipper2Lib::FillRule::NonZero, solution);

            for (const auto& sol : solution) {
                if (sol.size() >= 2) {
                    Polygon poly;
                    if (sol.size() == 4) {
                        coord_t mx1 = (sol[0].x + sol[3].x) / 2;
                        coord_t my1 = (sol[0].y + sol[3].y) / 2;
                        coord_t mx2 = (sol[1].x + sol[2].x) / 2;
                        coord_t my2 = (sol[1].y + sol[2].y) / 2;
                        poly.push_back(Point(mx1, my1));
                        poly.push_back(Point(mx2, my2));
                    } else {
                        for (const auto& pt : sol) {
                            poly.push_back(Point(pt.x, pt.y));
                        }
                    }
                    result.push_back(std::move(poly));
                }
            }

            y += spacing_;
            dir = !dir;
        }
    }

    return result;
}

// ---- FuzzySkin ----

FuzzySkin::FuzzySkin(const Settings& settings) {
    enabled_ = settings.getBool(setting::ENABLE_FUZZY_SKIN);
    thickness_ = settings.getDouble(setting::FUZZY_SKIN_THICKNESS);
    point_distance_ = settings.getDouble(setting::FUZZY_SKIN_POINT_DIST);
}

Polygon FuzzySkin::apply(const Polygon& polygon) const {
    if (!enabled_ || polygon.size() < 3) return polygon;

    Polygon result;
    std::mt19937 rng(42);
    std::uniform_real_distribution<double> dist(-thickness_, thickness_);

    double scaled_point_dist = scale_(point_distance_);

    for (size_t i = 0; i < polygon.size(); ++i) {
        size_t next = (i + 1) % polygon.size();

        double dx = dist(rng);
        double dy = dist(rng);
        result.push_back(Point(
            polygon[i].x() + scale_(dx),
            polygon[i].y() + scale_(dy)));

        double edge_dx = static_cast<double>(polygon[next].x() - polygon[i].x());
        double edge_dy = static_cast<double>(polygon[next].y() - polygon[i].y());
        double edge_len = std::sqrt(edge_dx * edge_dx + edge_dy * edge_dy);

        if (edge_len > scaled_point_dist * 1.5) {
            int num_intermediate = static_cast<int>(edge_len / scaled_point_dist);
            for (int j = 1; j < num_intermediate; ++j) {
                double t = static_cast<double>(j) / num_intermediate;
                coord_t ix = polygon[i].x() + static_cast<coord_t>(edge_dx * t);
                coord_t iy = polygon[i].y() + static_cast<coord_t>(edge_dy * t);
                double rdx = dist(rng);
                double rdy = dist(rng);
                result.push_back(Point(ix + scale_(rdx), iy + scale_(rdy)));
            }
        }
    }

    return result;
}

} // namespace pxl
