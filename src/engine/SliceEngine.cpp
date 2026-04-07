#include "SliceEngine.h"
#include "AdaptiveLayerHeight.h"
#include "BridgeDetector.h"
#include <clipper2/clipper.h>
#include <cmath>
#include <algorithm>

namespace pxl {

SliceEngine::SliceEngine(const Settings& settings, const PrinterProfile& printer)
    : settings_(settings), printer_(printer) {}

std::vector<double> SliceEngine::compute_layer_heights(const TriangleMesh& mesh, double min_z, double max_z) const {
    std::vector<double> heights;
    double layer_height = settings_.getDouble(setting::LAYER_HEIGHT);
    double first_layer_height = settings_.getDouble(setting::FIRST_LAYER_HEIGHT);

    if (layer_height <= 0) layer_height = 0.2;
    if (first_layer_height <= 0) first_layer_height = layer_height;

    // Check for adaptive layers
    if (settings_.getBool(setting::ADAPTIVE_LAYERS)) {
        double quality = settings_.getDouble(setting::ADAPTIVE_LAYERS_QUALITY);
        AdaptiveLayerHeight adaptive(layer_height * 0.5, layer_height, quality);
        auto adaptive_layers = adaptive.compute(mesh);
        for (const auto& al : adaptive_layers) {
            heights.push_back(al.z);
        }
        if (!heights.empty()) return heights;
    }

    double z = min_z + first_layer_height;
    heights.push_back(z);

    while (z + layer_height <= max_z + layer_height * 0.5) {
        z += layer_height;
        heights.push_back(z);
    }

    return heights;
}

void SliceEngine::generate_skirt(std::vector<SliceLayer>& layers) const {
    if (layers.empty()) return;

    std::string adhesion = settings_.getString(setting::ADHESION_TYPE);
    if (adhesion != "skirt") return;

    int loops = settings_.getInt(setting::SKIRT_LOOPS);
    double distance = settings_.getDouble(setting::SKIRT_DISTANCE);
    double extrusion_width = settings_.getDouble(setting::EXTRUSION_WIDTH);

    if (loops <= 0) return;

    Clipper2Lib::Paths64 first_layer_paths;
    for (const auto& ep : layers[0].contours) {
        Clipper2Lib::Path64 path;
        for (const auto& pt : ep.contour) {
            path.push_back(Clipper2Lib::Point64(pt.x(), pt.y()));
        }
        first_layer_paths.push_back(path);
    }

    for (int i = 0; i < loops; ++i) {
        double offset = distance + extrusion_width * i;
        auto skirt_paths = Clipper2Lib::InflatePaths(first_layer_paths,
            static_cast<double>(scale_(offset)),
            Clipper2Lib::JoinType::Round,
            Clipper2Lib::EndType::Polygon);

        for (const auto& path : skirt_paths) {
            Polygon poly;
            for (const auto& pt : path) {
                poly.push_back(Point(pt.x, pt.y));
            }
            layers[0].skirt_brim.push_back(std::move(poly));
        }
    }
}

void SliceEngine::generate_brim(std::vector<SliceLayer>& layers) const {
    if (layers.empty()) return;

    std::string adhesion = settings_.getString(setting::ADHESION_TYPE);
    if (adhesion != "brim") return;

    double brim_width = settings_.getDouble(setting::BRIM_WIDTH);
    double extrusion_width = settings_.getDouble(setting::EXTRUSION_WIDTH);

    if (brim_width <= 0) return;

    int brim_lines = static_cast<int>(std::ceil(brim_width / extrusion_width));

    Clipper2Lib::Paths64 first_layer_paths;
    for (const auto& ep : layers[0].contours) {
        Clipper2Lib::Path64 path;
        for (const auto& pt : ep.contour) {
            path.push_back(Clipper2Lib::Point64(pt.x(), pt.y()));
        }
        first_layer_paths.push_back(path);
    }

    for (int i = 0; i < brim_lines; ++i) {
        double offset = extrusion_width * (i + 1);
        auto brim_paths = Clipper2Lib::InflatePaths(first_layer_paths,
            static_cast<double>(scale_(offset)),
            Clipper2Lib::JoinType::Round,
            Clipper2Lib::EndType::Polygon);

        for (const auto& path : brim_paths) {
            Polygon poly;
            for (const auto& pt : path) {
                poly.push_back(Point(pt.x, pt.y));
            }
            layers[0].skirt_brim.push_back(std::move(poly));
        }
    }
}

void SliceEngine::generate_raft(std::vector<SliceLayer>& layers) const {
    if (layers.empty()) return;

    std::string adhesion = settings_.getString(setting::ADHESION_TYPE);
    if (adhesion != "raft") return;

    int raft_layers_count = settings_.getInt(setting::RAFT_LAYERS);
    double extrusion_width = settings_.getDouble(setting::EXTRUSION_WIDTH);

    if (raft_layers_count <= 0) return;

    // Generate raft contours from first-layer contours expanded outward
    Clipper2Lib::Paths64 base_paths;
    for (const auto& ep : layers[0].contours) {
        Clipper2Lib::Path64 path;
        for (const auto& pt : ep.contour) {
            path.push_back(Clipper2Lib::Point64(pt.x(), pt.y()));
        }
        base_paths.push_back(path);
    }

    // Expand outward for raft margin
    double raft_margin = 5.0; // mm
    auto raft_outline = Clipper2Lib::InflatePaths(base_paths,
        static_cast<double>(scale_(raft_margin)),
        Clipper2Lib::JoinType::Round,
        Clipper2Lib::EndType::Polygon);

    // Insert raft layers before the model layers
    std::vector<SliceLayer> raft_layers;
    double raft_layer_height = extrusion_width * 0.75;
    double raft_z = raft_layer_height;

    for (int i = 0; i < raft_layers_count; ++i) {
        SliceLayer raft_layer;
        raft_layer.z = raft_z;
        raft_layer.height = raft_layer_height;

        // Create raft fill pattern (alternating 0/90 degree lines)
        double angle = (i % 2 == 0) ? 0.0 : 90.0;

        // Build raft contour as ExPolygons
        ExPolygons raft_region;
        for (const auto& path : raft_outline) {
            if (Clipper2Lib::Area(path) > 0) {
                ExPolygon ep;
                for (const auto& pt : path) {
                    ep.contour.push_back(Point(pt.x, pt.y));
                }
                raft_region.push_back(std::move(ep));
            }
        }

        // Generate infill for raft
        Settings raft_settings = settings_;
        raft_settings.set(setting::INFILL_DENSITY, 100.0);
        raft_settings.set(setting::INFILL_PATTERN, std::string("rectilinear"));
        raft_settings.set(setting::INFILL_ANGLE, angle);
        InfillGenerator raft_infill(raft_settings);
        raft_layer.infill_lines = raft_infill.generate(raft_region, i);
        raft_layer.contours = raft_region;

        raft_layers.push_back(std::move(raft_layer));
        raft_z += raft_layer_height;
    }

    // Shift all model layers up by raft height
    double raft_total_height = raft_z;
    for (auto& layer : layers) {
        layer.z += raft_total_height;
    }

    // Prepend raft layers
    layers.insert(layers.begin(), raft_layers.begin(), raft_layers.end());
}

SliceResult SliceEngine::slice(const TriangleMesh& mesh,
                                std::function<void(int, int)> progress_callback)
{
    SliceResult result;
    result.print_bounds = mesh.bounding_box();

    auto bb = mesh.bounding_box();
    if (!bb.valid() || mesh.empty()) return result;

    // Compute layer heights (with adaptive support)
    auto z_heights = compute_layer_heights(mesh, bb.min_pt.z(), bb.max_pt.z());
    if (z_heights.empty()) return result;

    int total_steps = static_cast<int>(z_heights.size()) * 5; // contour + perimeter + solid detect + infill + support
    int step = 0;

    // Phase 1: Extract contours for all layers
    auto all_contours = ContourExtractor::extract_all_layers(mesh, z_heights);

    result.layers.resize(z_heights.size());
    double layer_height = settings_.getDouble(setting::LAYER_HEIGHT);
    double first_layer_height = settings_.getDouble(setting::FIRST_LAYER_HEIGHT);

    for (size_t i = 0; i < z_heights.size(); ++i) {
        result.layers[i].z = z_heights[i];
        result.layers[i].height = (i == 0) ? first_layer_height : layer_height;
        result.layers[i].contours = std::move(all_contours[i]);

        if (progress_callback) {
            progress_callback(++step, total_steps);
        }
    }

    // Phase 2: Generate perimeters for each layer
    PerimeterGenerator perim_gen(settings_);
    for (size_t i = 0; i < result.layers.size(); ++i) {
        auto& layer = result.layers[i];
        if (!layer.contours.empty()) {
            layer.perimeters = perim_gen.generate(layer.contours);
        }
        if (progress_callback) {
            progress_callback(++step, total_steps);
        }
    }

    // Phase 3: Solid layer detection (top/bottom surfaces)
    int top_layers = settings_.getInt(setting::TOP_LAYERS);
    int bottom_layers = settings_.getInt(setting::BOTTOM_LAYERS);

    if (top_layers > 0 || bottom_layers > 0) {
        std::vector<ExPolygons> contours_copy(result.layers.size());
        std::vector<ExPolygons> infill_areas(result.layers.size());
        for (size_t i = 0; i < result.layers.size(); ++i) {
            contours_copy[i] = result.layers[i].contours;
            infill_areas[i] = result.layers[i].perimeters.infill_area;
        }

        SolidLayerDetector detector(top_layers, bottom_layers);
        auto surfaces = detector.detect(contours_copy, infill_areas);

        // Generate solid infill for top/bottom surfaces
        Settings solid_settings = settings_;
        solid_settings.set(setting::INFILL_DENSITY, 100.0);
        solid_settings.set(setting::INFILL_PATTERN, settings_.getString(setting::TOP_PATTERN));
        InfillGenerator solid_infill(solid_settings);

        for (size_t i = 0; i < result.layers.size(); ++i) {
            auto& layer = result.layers[i];

            // Top solid infill
            if (!surfaces[i].top_solid.empty()) {
                layer.top_infill_lines = solid_infill.generate(
                    surfaces[i].top_solid, static_cast<int>(i));
            }

            // Bottom solid infill
            if (!surfaces[i].bottom_solid.empty()) {
                Settings bottom_settings = settings_;
                bottom_settings.set(setting::INFILL_DENSITY, 100.0);
                bottom_settings.set(setting::INFILL_PATTERN, settings_.getString(setting::BOTTOM_PATTERN));
                InfillGenerator bottom_infill(bottom_settings);
                layer.bottom_infill_lines = bottom_infill.generate(
                    surfaces[i].bottom_solid, static_cast<int>(i));
            }

            // Update infill area to only sparse region
            if (!surfaces[i].sparse_infill.empty()) {
                result.layers[i].perimeters.infill_area = surfaces[i].sparse_infill;
            }

            if (progress_callback) {
                progress_callback(++step, total_steps);
            }
        }
    }

    // Phase 4: Generate sparse infill
    InfillGenerator infill_gen(settings_);
    double density = settings_.getDouble(setting::INFILL_DENSITY);
    for (size_t i = 0; i < result.layers.size(); ++i) {
        auto& layer = result.layers[i];
        if (!layer.perimeters.infill_area.empty() && density > 0) {
            layer.infill_lines = infill_gen.generate(
                layer.perimeters.infill_area, static_cast<int>(i));
        }
        if (progress_callback) {
            progress_callback(++step, total_steps);
        }
    }

    // Phase 5: Support generation
    if (settings_.getBool(setting::SUPPORT_ENABLE)) {
        SupportGenerator support_gen(settings_);
        std::vector<ExPolygons> contours_for_support(result.layers.size());
        for (size_t i = 0; i < result.layers.size(); ++i) {
            contours_for_support[i] = result.layers[i].contours;
        }

        auto support_layers = support_gen.generate(mesh, contours_for_support, z_heights);
        for (size_t i = 0; i < std::min(result.layers.size(), support_layers.size()); ++i) {
            auto& layer = result.layers[i];
            auto& sl = support_layers[i];
            layer.support_lines.insert(layer.support_lines.end(),
                sl.base_lines.begin(), sl.base_lines.end());
            layer.support_interface_lines.insert(layer.support_interface_lines.end(),
                sl.roof_lines.begin(), sl.roof_lines.end());
            layer.support_interface_lines.insert(layer.support_interface_lines.end(),
                sl.floor_lines.begin(), sl.floor_lines.end());
            layer.support_interface_lines.insert(layer.support_interface_lines.end(),
                sl.interface_lines.begin(), sl.interface_lines.end());
        }

        if (progress_callback) {
            progress_callback(total_steps, total_steps);
        }
    }

    // Phase 6: Bed adhesion
    generate_skirt(result.layers);
    generate_brim(result.layers);
    generate_raft(result.layers);

    return result;
}

} // namespace pxl
