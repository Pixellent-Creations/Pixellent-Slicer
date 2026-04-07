#pragma once

#include "../core/Types.h"
#include "../core/Settings.h"
#include "../core/Mesh.h"
#include "../core/Profile.h"
#include "Contour.h"
#include "PerimeterGenerator.h"
#include "InfillGenerator.h"
#include "SolidLayerDetector.h"
#include "SupportGenerator.h"
#include <vector>
#include <functional>

namespace pxl {

struct SliceLayer {
    double z = 0;
    double height = 0;
    ExPolygons contours;
    PerimeterResult perimeters;
    Polygons infill_lines;
    Polygons solid_infill_lines;
    Polygons top_infill_lines;
    Polygons bottom_infill_lines;
    Polygons support_lines;
    Polygons support_interface_lines;
    Polygons skirt_brim;
    bool has_bridge = false;
    double bridge_angle = 0.0;
};

struct SliceResult {
    std::vector<SliceLayer> layers;
    double total_print_time_s = 0;
    double total_filament_mm = 0;
    double total_filament_g = 0;
    double total_filament_cost = 0;
    BoundingBox3d print_bounds;
};

class SliceEngine {
public:
    SliceEngine(const Settings& settings, const PrinterProfile& printer);

    SliceResult slice(const TriangleMesh& mesh,
                      std::function<void(int, int)> progress_callback = nullptr);

private:
    Settings settings_;
    PrinterProfile printer_;

    std::vector<double> compute_layer_heights(const TriangleMesh& mesh, double min_z, double max_z) const;
    void generate_skirt(std::vector<SliceLayer>& layers) const;
    void generate_brim(std::vector<SliceLayer>& layers) const;
    void generate_raft(std::vector<SliceLayer>& layers) const;
};

} // namespace pxl
