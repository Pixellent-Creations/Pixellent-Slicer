#pragma once

#include "../core/Types.h"
#include "../core/Profile.h"
#include "Toolpath.h"
#include <vector>

namespace pxl {

struct TimeEstimate {
    double total_time_s = 0;
    double print_time_s = 0;
    double travel_time_s = 0;
    double filament_length_mm = 0;
    double filament_weight_g = 0;
    double filament_cost = 0;
    std::vector<double> per_layer_time_s;
};

class TimeEstimator {
public:
    explicit TimeEstimator(const PrinterProfile& printer);

    TimeEstimate estimate(const std::vector<LayerToolpath>& toolpaths,
                          const MaterialProfile& material,
                          double filament_diameter) const;

private:
    double segment_time(double distance, double speed, double acceleration) const;
    double max_accel_;
};

} // namespace pxl
