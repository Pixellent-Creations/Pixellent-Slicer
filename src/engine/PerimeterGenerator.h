#pragma once

#include "../core/Types.h"
#include "../core/Settings.h"
#include <vector>

namespace pxl {

struct PerimeterResult {
    std::vector<ExPolygons> perimeters; // [0] = outermost, [N-1] = innermost
    ExPolygons infill_area;             // Remaining area after all perimeters
    Polygons thin_walls;
    Polygons gap_fills;
};

class PerimeterGenerator {
public:
    explicit PerimeterGenerator(const Settings& settings);
    PerimeterResult generate(const ExPolygons& slice_contours) const;

private:
    int wall_count_;
    double extrusion_width_;
    bool detect_thin_walls_;
    bool enable_gap_fill_;

    ExPolygons offset_expolygons(const ExPolygons& polys, double distance) const;
};

} // namespace pxl
