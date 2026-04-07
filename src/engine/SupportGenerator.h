#pragma once

#include "../core/Types.h"
#include "../core/Settings.h"
#include "../core/Mesh.h"
#include <vector>

namespace pxl {

struct SupportLayer {
    double z = 0;
    Polygons base_lines;
    Polygons interface_lines;
    Polygons roof_lines;
    Polygons floor_lines;
};

class SupportGenerator {
public:
    explicit SupportGenerator(const Settings& settings);

    std::vector<SupportLayer> generate(
        const TriangleMesh& mesh,
        const std::vector<ExPolygons>& layer_contours,
        const std::vector<double>& z_heights) const;

private:
    bool enabled_;
    double overhang_angle_;
    double density_;
    double xy_distance_;
    double z_distance_;
    int interface_layers_;
    std::string pattern_;
    double extrusion_width_;

    ExPolygons detect_overhangs(
        const ExPolygons& current_contours,
        const ExPolygons& below_contours) const;

    Polygons generate_support_pattern(
        const ExPolygons& region, double spacing, double angle) const;

    Polygons generate_interface_pattern(
        const ExPolygons& region, double spacing) const;
};

} // namespace pxl
