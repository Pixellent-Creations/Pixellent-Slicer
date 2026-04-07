#pragma once

#include "../core/Settings.h"

namespace pxl {

class ExtrusionCalculator {
public:
    ExtrusionCalculator(double nozzle_diameter, double filament_diameter,
                        double layer_height, double extrusion_width,
                        double flow_rate_multiplier = 1.0);

    double extrusion_for_distance(double distance_mm) const;
    double cross_section_area() const;
    double volumetric_flow(double speed_mm_s) const;

    static ExtrusionCalculator from_settings(const Settings& settings);

private:
    double filament_cross_section_;
    double extrusion_cross_section_;
    double e_per_mm_;
};

} // namespace pxl
