#include "ExtrusionCalculator.h"
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace pxl {

ExtrusionCalculator::ExtrusionCalculator(double nozzle_diameter, double filament_diameter,
                                         double layer_height, double extrusion_width,
                                         double flow_rate_multiplier)
{
    filament_cross_section_ = M_PI * (filament_diameter / 2.0) * (filament_diameter / 2.0);

    // Extrusion cross-section: rectangle with semicircular caps
    // Area = h * (w - h) + pi * (h/2)^2
    double h = layer_height;
    double w = extrusion_width;
    if (w < h) w = h; // Minimum extrusion width == layer height

    extrusion_cross_section_ = h * (w - h) + M_PI * (h / 2.0) * (h / 2.0);
    extrusion_cross_section_ *= flow_rate_multiplier;

    e_per_mm_ = extrusion_cross_section_ / filament_cross_section_;
}

double ExtrusionCalculator::extrusion_for_distance(double distance_mm) const {
    return distance_mm * e_per_mm_;
}

double ExtrusionCalculator::cross_section_area() const {
    return extrusion_cross_section_;
}

double ExtrusionCalculator::volumetric_flow(double speed_mm_s) const {
    return extrusion_cross_section_ * speed_mm_s;
}

ExtrusionCalculator ExtrusionCalculator::from_settings(const Settings& settings) {
    return ExtrusionCalculator(
        settings.getDouble(setting::NOZZLE_DIAMETER),
        settings.getDouble(setting::FILAMENT_DIAMETER),
        settings.getDouble(setting::LAYER_HEIGHT),
        settings.getDouble(setting::EXTRUSION_WIDTH),
        settings.getDouble(setting::EXTRUSION_MULTIPLIER)
    );
}

} // namespace pxl
