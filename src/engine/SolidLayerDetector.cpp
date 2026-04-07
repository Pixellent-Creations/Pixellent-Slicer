#include "SolidLayerDetector.h"
#include <clipper2/clipper.h>
#include <algorithm>

namespace pxl {

SolidLayerDetector::SolidLayerDetector(int top_layers, int bottom_layers)
    : top_layers_(top_layers), bottom_layers_(bottom_layers) {}

static Clipper2Lib::Paths64 to_clipper_paths(const ExPolygons& eps) {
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

static ExPolygons from_clipper_paths(const Clipper2Lib::Paths64& paths) {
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
    // Assign holes
    for (const auto& path : paths) {
        double area = Clipper2Lib::Area(path);
        if (area < 0 && !result.empty()) {
            Polygon hole;
            for (const auto& pt : path) {
                hole.push_back(Point(pt.x, pt.y));
            }
            // Find the containing contour using point-in-polygon
            for (auto& ep : result) {
                Clipper2Lib::Path64 contour_path;
                for (const auto& pt : ep.contour) {
                    contour_path.push_back(Clipper2Lib::Point64(pt.x(), pt.y()));
                }
                if (!path.empty() &&
                    Clipper2Lib::PointInPolygon(path[0], contour_path) != Clipper2Lib::PointInPolygonResult::IsOutside) {
                    ep.holes.push_back(std::move(hole));
                    break;
                }
            }
        }
    }
    return result;
}

ExPolygons SolidLayerDetector::polygon_difference(const ExPolygons& subject, const ExPolygons& clip) {
    if (subject.empty()) return {};
    if (clip.empty()) return subject;

    Clipper2Lib::Clipper64 clipper;
    clipper.AddSubject(to_clipper_paths(subject));
    clipper.AddClip(to_clipper_paths(clip));

    Clipper2Lib::Paths64 solution;
    clipper.Execute(Clipper2Lib::ClipType::Difference, Clipper2Lib::FillRule::NonZero, solution);
    return from_clipper_paths(solution);
}

ExPolygons SolidLayerDetector::polygon_intersection(const ExPolygons& subject, const ExPolygons& clip) {
    if (subject.empty() || clip.empty()) return {};

    Clipper2Lib::Clipper64 clipper;
    clipper.AddSubject(to_clipper_paths(subject));
    clipper.AddClip(to_clipper_paths(clip));

    Clipper2Lib::Paths64 solution;
    clipper.Execute(Clipper2Lib::ClipType::Intersection, Clipper2Lib::FillRule::NonZero, solution);
    return from_clipper_paths(solution);
}

ExPolygons SolidLayerDetector::polygon_union(const ExPolygons& a, const ExPolygons& b) {
    if (a.empty()) return b;
    if (b.empty()) return a;

    Clipper2Lib::Clipper64 clipper;
    clipper.AddSubject(to_clipper_paths(a));
    clipper.AddClip(to_clipper_paths(b));

    Clipper2Lib::Paths64 solution;
    clipper.Execute(Clipper2Lib::ClipType::Union, Clipper2Lib::FillRule::NonZero, solution);
    return from_clipper_paths(solution);
}

std::vector<LayerSurfaces> SolidLayerDetector::detect(
    const std::vector<ExPolygons>& layer_contours,
    const std::vector<ExPolygons>& layer_infill_areas) const
{
    size_t num_layers = layer_contours.size();
    std::vector<LayerSurfaces> result(num_layers);

    if (num_layers == 0) return result;

    // Detect bottom surfaces: areas that don't exist in layer below
    for (size_t i = 0; i < num_layers; ++i) {
        if (i == 0) {
            // First layer is entirely bottom
            result[i].bottom_solid = layer_infill_areas[i];
        } else {
            // Bottom: areas in this layer's infill but not in layer below
            result[i].bottom_solid = polygon_difference(
                layer_infill_areas[i], layer_contours[i - 1]);
        }
    }

    // Detect top surfaces: areas that don't exist in layer above
    for (size_t i = 0; i < num_layers; ++i) {
        if (i == num_layers - 1) {
            // Last layer is entirely top
            result[i].top_solid = layer_infill_areas[i];
        } else {
            // Top: areas in this layer's infill but not in layer above
            result[i].top_solid = polygon_difference(
                layer_infill_areas[i], layer_contours[i + 1]);
        }
    }

    // Propagate bottom/top solid through multiple layers
    for (int pass = 1; pass < bottom_layers_; ++pass) {
        for (size_t i = 1; i < num_layers; ++i) {
            if (!result[i - 1].bottom_solid.empty()) {
                ExPolygons propagated = polygon_intersection(
                    result[i - 1].bottom_solid, layer_infill_areas[i]);
                result[i].bottom_solid = polygon_union(
                    result[i].bottom_solid, propagated);
            }
        }
    }

    for (int pass = 1; pass < top_layers_; ++pass) {
        for (int i = static_cast<int>(num_layers) - 2; i >= 0; --i) {
            size_t idx = static_cast<size_t>(i);
            if (!result[idx + 1].top_solid.empty()) {
                ExPolygons propagated = polygon_intersection(
                    result[idx + 1].top_solid, layer_infill_areas[idx]);
                result[idx].top_solid = polygon_union(
                    result[idx].top_solid, propagated);
            }
        }
    }

    // Classify remaining infill as sparse
    for (size_t i = 0; i < num_layers; ++i) {
        ExPolygons all_solid = polygon_union(result[i].top_solid, result[i].bottom_solid);
        result[i].sparse_infill = polygon_difference(layer_infill_areas[i], all_solid);
    }

    return result;
}

} // namespace pxl
