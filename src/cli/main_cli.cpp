#include "../core/Logger.h"
#include "../core/Settings.h"
#include "../core/Profile.h"
#include "../core/Mesh.h"
#include "../core/Scene.h"
#include "../io/STLReader.h"
#include "../io/OBJReader.h"
#include "../io/ProfileIO.h"
#include "../engine/SliceEngine.h"
#include "../engine/SeamPlacer.h"
#include "../engine/SpecialModes.h"
#include "../toolpath/Toolpath.h"
#include "../toolpath/MotionPlanner.h"
#include "../toolpath/SpeedManager.h"
#include "../toolpath/RetractManager.h"
#include "../toolpath/TimeEstimator.h"
#include "../gcode/GCodeBuilder.h"

#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
#include <iomanip>
#include <algorithm>

static std::string get_extension(const std::string& path) {
    auto pos = path.rfind('.');
    if (pos == std::string::npos) return "";
    std::string ext = path.substr(pos);
    std::transform(ext.begin(), ext.end(), ext.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    return ext;
}

static void print_usage(const char* prog) {
    std::cerr << "Pixellent Slicer v0.3.0\n\n"
              << "Usage:\n"
              << "  " << prog << " <input> <output.gcode> [options]\n\n"
              << "Supported input formats: .stl, .obj\n\n"
              << "Options:\n"
              << "  --layer-height <mm>       Layer height (default: 0.2)\n"
              << "  --wall-count <n>          Number of perimeter walls (default: 3)\n"
              << "  --top-layers <n>          Number of top solid layers (default: 4)\n"
              << "  --bottom-layers <n>       Number of bottom solid layers (default: 4)\n"
              << "  --infill <percent>        Infill density (default: 20)\n"
              << "  --infill-pattern <name>   Infill pattern (grid, rectilinear, concentric,\n"
              << "                            triangles, honeycomb, gyroid, cubic, lightning)\n"
              << "  --nozzle <mm>             Nozzle diameter (default: 0.4)\n"
              << "  --filament <mm>           Filament diameter (default: 1.75)\n"
              << "  --print-temp <C>          Print temperature (default: 200)\n"
              << "  --bed-temp <C>            Bed temperature (default: 60)\n"
              << "  --print-speed <mm/s>      Print speed (default: 60)\n"
              << "  --travel-speed <mm/s>     Travel speed (default: 150)\n"
              << "  --retract <mm>            Retraction distance (default: 5)\n"
              << "  --z-hop <mm>              Z-hop height on retract (default: 0)\n"
              << "  --support                 Enable support generation\n"
              << "  --support-angle <deg>     Support overhang angle (default: 45)\n"
              << "  --adhesion <type>         Bed adhesion type (skirt, brim, raft, none)\n"
              << "  --seam <mode>             Seam position (nearest, aligned, rear,\n"
              << "                            sharpest_corner, random)\n"
              << "  --ironing                 Enable ironing on top surfaces\n"
              << "  --fuzzy-skin              Enable fuzzy skin on outer walls\n"
              << "  --adaptive-layers         Enable adaptive layer heights\n"
              << "  --flavor <name>           G-code flavor (marlin, klipper, reprap, smoothieware)\n"
              << "  --printer <json>          Load printer profile from JSON file\n"
              << "  --material <json>         Load material profile from JSON file\n"
              << "  --help                    Show this help message\n";
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        print_usage(argv[0]);
        return 1;
    }

    std::string input_file;
    std::string output_file;
    std::string printer_profile_path;
    std::string material_profile_path;

    input_file = argv[1];
    output_file = argv[2];

    if (input_file == "--help" || input_file == "-h") {
        print_usage(argv[0]);
        return 0;
    }

    auto settings = pxl::SettingsRegistry::instance().create_defaults();
    pxl::PrinterProfile printer;
    pxl::MaterialProfile material;

    // Parse optional args
    for (int i = 3; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--help" || arg == "-h") {
            print_usage(argv[0]);
            return 0;
        }

        // Boolean flags (no value)
        if (arg == "--support") {
            settings.set(pxl::setting::SUPPORT_ENABLE, true);
            continue;
        }
        if (arg == "--ironing") {
            settings.set(pxl::setting::ENABLE_IRONING, true);
            continue;
        }
        if (arg == "--fuzzy-skin") {
            settings.set(pxl::setting::ENABLE_FUZZY_SKIN, true);
            continue;
        }
        if (arg == "--adaptive-layers") {
            settings.set(pxl::setting::ADAPTIVE_LAYERS, true);
            continue;
        }

        if (i + 1 >= argc) {
            std::cerr << "Error: Missing value for " << arg << "\n";
            return 1;
        }
        std::string val = argv[++i];

        if (arg == "--layer-height") {
            settings.set(pxl::setting::LAYER_HEIGHT, std::stod(val));
        } else if (arg == "--wall-count") {
            settings.set(pxl::setting::WALL_COUNT, std::stoi(val));
        } else if (arg == "--top-layers") {
            settings.set(pxl::setting::TOP_LAYERS, std::stoi(val));
        } else if (arg == "--bottom-layers") {
            settings.set(pxl::setting::BOTTOM_LAYERS, std::stoi(val));
        } else if (arg == "--infill") {
            settings.set(pxl::setting::INFILL_DENSITY, std::stod(val));
        } else if (arg == "--infill-pattern") {
            settings.set(pxl::setting::INFILL_PATTERN, val);
        } else if (arg == "--nozzle") {
            settings.set(pxl::setting::NOZZLE_DIAMETER, std::stod(val));
        } else if (arg == "--filament") {
            settings.set(pxl::setting::FILAMENT_DIAMETER, std::stod(val));
        } else if (arg == "--print-temp") {
            settings.set(pxl::setting::PRINT_TEMP, std::stoi(val));
            settings.set(pxl::setting::PRINT_TEMP_FIRST_LAYER, std::stoi(val) + 5);
        } else if (arg == "--bed-temp") {
            settings.set(pxl::setting::BED_TEMP, std::stoi(val));
            settings.set(pxl::setting::BED_TEMP_FIRST_LAYER, std::stoi(val) + 5);
        } else if (arg == "--print-speed") {
            settings.set(pxl::setting::PRINT_SPEED, std::stod(val));
        } else if (arg == "--travel-speed") {
            settings.set(pxl::setting::TRAVEL_SPEED, std::stod(val));
        } else if (arg == "--retract") {
            settings.set(pxl::setting::RETRACT_DISTANCE, std::stod(val));
        } else if (arg == "--z-hop") {
            settings.set(pxl::setting::Z_HOP, std::stod(val));
            settings.set(pxl::setting::Z_HOP_ENABLE, true);
        } else if (arg == "--support-angle") {
            settings.set(pxl::setting::SUPPORT_ANGLE, std::stod(val));
        } else if (arg == "--adhesion") {
            settings.set(pxl::setting::ADHESION_TYPE, val);
        } else if (arg == "--seam") {
            settings.set(pxl::setting::SEAM_POSITION, val);
        } else if (arg == "--flavor") {
            settings.set(pxl::setting::GCODE_FLAVOR, val);
            printer.gcode_flavor = val;
        } else if (arg == "--printer") {
            printer_profile_path = val;
        } else if (arg == "--material") {
            material_profile_path = val;
        } else {
            std::cerr << "Unknown option: " << arg << "\n";
            return 1;
        }
    }

    // Load profiles if specified
    if (!printer_profile_path.empty()) {
        if (!pxl::ProfileIO::load_printer(printer_profile_path, printer)) {
            std::cerr << "Error: Could not load printer profile from " << printer_profile_path << "\n";
            return 1;
        }
    }
    if (!material_profile_path.empty()) {
        if (!pxl::ProfileIO::load_material(material_profile_path, material)) {
            std::cerr << "Error: Could not load material profile from " << material_profile_path << "\n";
            return 1;
        }
    }

    // Load model (detect format from extension)
    std::cout << "Loading: " << input_file << "\n";
    pxl::TriangleMesh mesh;
    std::string ext = get_extension(input_file);
    bool loaded = false;

    if (ext == ".stl") {
        loaded = pxl::STLReader::read(input_file, mesh);
    } else if (ext == ".obj") {
        loaded = pxl::OBJReader::read(input_file, mesh);
    } else {
        // Try STL as default
        loaded = pxl::STLReader::read(input_file, mesh);
    }

    if (!loaded) {
        std::cerr << "Error: Could not load model file: " << input_file << "\n";
        return 1;
    }

    std::cout << "  Triangles: " << mesh.face_count() << "\n";
    std::cout << "  Vertices:  " << mesh.vertex_count() << "\n";

    auto bb = mesh.bounding_box();
    auto sz = bb.size();
    std::cout << "  Size:      " << std::fixed << std::setprecision(1)
              << sz.x() << " x " << sz.y() << " x " << sz.z() << " mm\n";
    std::cout << "  Volume:    " << std::setprecision(1)
              << mesh.volume() << " mm^3\n";

    mesh.place_on_bed();

    // Slice
    std::cout << "Slicing...\n";
    pxl::SliceEngine engine(settings, printer);
    auto result = engine.slice(mesh, [](int current, int total) {
        int pct = (total > 0) ? (current * 100) / total : 0;
        std::cout << "\r  Progress: " << pct << "%" << std::flush;
    });
    std::cout << "\r  Layers: " << result.layers.size() << "       \n";

    if (settings.getBool(pxl::setting::SUPPORT_ENABLE)) {
        int support_layers = 0;
        for (const auto& layer : result.layers) {
            if (!layer.support_lines.empty() || !layer.support_interface_lines.empty()) {
                ++support_layers;
            }
        }
        std::cout << "  Support layers: " << support_layers << "\n";
    }

    // Convert SliceResult to LayerToolpaths using MotionPlanner
    std::cout << "Planning toolpaths...\n";
    std::vector<pxl::LayerToolpath> toolpaths;
    pxl::SpeedManager speed_mgr(settings);
    pxl::MotionPlanner motion_planner(settings);
    pxl::SeamPlacer seam_placer(settings.getString(pxl::setting::SEAM_POSITION));
    pxl::FuzzySkin fuzzy_skin(settings);
    pxl::IroningPass ironing(settings);
    double extrusion_width = settings.getDouble(pxl::setting::EXTRUSION_WIDTH);

    for (size_t li = 0; li < result.layers.size(); ++li) {
        const auto& layer = result.layers[li];
        std::vector<pxl::ExtrusionPath> layer_paths;

        // Helper: convert Polygon to ExtrusionPath
        auto poly_to_path = [&](const pxl::Polygon& poly, pxl::ExtrusionRole role) {
            if (poly.size() < 2) return;

            pxl::Polygon ordered_poly = poly;

            // Apply seam placement for closed polygons (perimeters)
            if (role != pxl::ExtrusionRole::Infill && ordered_poly.size() >= 3) {
                pxl::Vec2d last_pos(0, 0);
                if (!layer_paths.empty() && !layer_paths.back().points.empty()) {
                    last_pos = layer_paths.back().points.back().position;
                }
                size_t seam_idx = seam_placer.choose_seam_index(
                    ordered_poly, last_pos, static_cast<int>(li));
                ordered_poly = pxl::SeamPlacer::reorder_polygon(ordered_poly, seam_idx);
            }

            // Apply fuzzy skin on external perimeters
            if (role == pxl::ExtrusionRole::ExternalPerimeter && fuzzy_skin.enabled()) {
                ordered_poly = fuzzy_skin.apply(ordered_poly);
            }

            pxl::ExtrusionPath epath;
            epath.role = role;
            epath.width = extrusion_width;
            epath.height = layer.height;
            epath.speed = (li == 0) ? speed_mgr.first_layer_speed() : speed_mgr.speed_for_role(role);

            for (const auto& pt : ordered_poly) {
                pxl::ExtrusionPoint ep;
                ep.position = pxl::Vec2d(pxl::unscale_(pt.x()), pxl::unscale_(pt.y()));
                ep.width = epath.width;
                ep.height = epath.height;
                ep.speed = epath.speed;
                ep.role = role;
                epath.points.push_back(ep);
            }

            // Close loop for perimeters
            if (role != pxl::ExtrusionRole::Infill &&
                role != pxl::ExtrusionRole::SupportMaterial &&
                role != pxl::ExtrusionRole::SupportInterface &&
                !epath.points.empty()) {
                epath.points.push_back(epath.points.front());
            }

            layer_paths.push_back(std::move(epath));
        };

        // Skirt/Brim first
        for (const auto& poly : layer.skirt_brim) {
            poly_to_path(poly, pxl::ExtrusionRole::Skirt);
        }

        // Support material
        for (const auto& line : layer.support_lines) {
            poly_to_path(line, pxl::ExtrusionRole::SupportMaterial);
        }
        for (const auto& line : layer.support_interface_lines) {
            poly_to_path(line, pxl::ExtrusionRole::SupportInterface);
        }

        // Perimeters (outer first)
        for (const auto& perim_level : layer.perimeters.perimeters) {
            for (const auto& ep : perim_level) {
                pxl::ExtrusionRole role = (&perim_level == &layer.perimeters.perimeters.front())
                    ? pxl::ExtrusionRole::ExternalPerimeter
                    : pxl::ExtrusionRole::InternalPerimeter;
                poly_to_path(ep.contour, role);
                for (const auto& hole : ep.holes) {
                    poly_to_path(hole, role);
                }
            }
        }

        // Bottom solid infill
        for (const auto& line : layer.bottom_infill_lines) {
            poly_to_path(line, pxl::ExtrusionRole::BottomSolidInfill);
        }

        // Top solid infill
        for (const auto& line : layer.top_infill_lines) {
            poly_to_path(line, pxl::ExtrusionRole::TopSolidInfill);
        }

        // Solid infill (legacy)
        for (const auto& line : layer.solid_infill_lines) {
            poly_to_path(line, pxl::ExtrusionRole::SolidInfill);
        }

        // Sparse infill
        for (const auto& line : layer.infill_lines) {
            poly_to_path(line, pxl::ExtrusionRole::Infill);
        }

        // Use MotionPlanner for optimized ordering
        auto planned = motion_planner.plan_layer(
            layer_paths, layer.z, layer.height, static_cast<int>(li));

        toolpaths.push_back(std::move(planned));
    }

    // Estimate time and filament
    pxl::TimeEstimator estimator(printer);
    auto estimate = estimator.estimate(toolpaths, material,
                                       settings.getDouble(pxl::setting::FILAMENT_DIAMETER));

    int hours = static_cast<int>(estimate.total_time_s / 3600);
    int mins = static_cast<int>(std::fmod(estimate.total_time_s, 3600.0) / 60);
    std::cout << "  Estimated time:     " << hours << "h " << mins << "m\n";
    std::cout << "  Filament length:    " << std::fixed << std::setprecision(1)
              << (estimate.filament_length_mm / 1000.0) << " m\n";
    std::cout << "  Filament weight:    " << std::setprecision(1)
              << estimate.filament_weight_g << " g\n";
    std::cout << "  Estimated cost:     $" << std::setprecision(2)
              << estimate.filament_cost << "\n";

    // Generate G-code
    std::cout << "Generating G-code...\n";
    auto flavor = pxl::GCodeBuilder::create_flavor(printer.gcode_flavor);
    pxl::GCodeBuilder builder(std::move(flavor), settings, printer, material);

    std::ofstream out(output_file);
    if (!out.is_open()) {
        std::cerr << "Error: Could not open output file: " << output_file << "\n";
        return 1;
    }

    builder.generate(toolpaths, out);
    out.close();

    std::cout << "Done! Output: " << output_file << "\n";
    return 0;
}
