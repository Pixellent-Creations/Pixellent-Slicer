#include "TimeEstimator.h"
#include "ExtrusionCalculator.h"
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace pxl {

TimeEstimator::TimeEstimator(const PrinterProfile& printer) {
    max_accel_ = std::min(printer.max_accel_x, printer.max_accel_y);
    if (max_accel_ <= 0) max_accel_ = 3000.0;
}

double TimeEstimator::segment_time(double distance, double speed, double acceleration) const {
    if (distance <= 0 || speed <= 0) return 0;

    // Trapezoidal velocity profile
    double accel = (acceleration > 0) ? acceleration : max_accel_;
    double time_to_accel = speed / accel;
    double dist_to_accel = 0.5 * accel * time_to_accel * time_to_accel;

    if (dist_to_accel * 2.0 >= distance) {
        // Triangle profile - never reaches full speed
        return 2.0 * std::sqrt(distance / accel);
    } else {
        // Trapezoidal profile
        double cruise_dist = distance - 2.0 * dist_to_accel;
        return 2.0 * time_to_accel + cruise_dist / speed;
    }
}

TimeEstimate TimeEstimator::estimate(const std::vector<LayerToolpath>& toolpaths,
                                      const MaterialProfile& material,
                                      double filament_diameter) const
{
    TimeEstimate est;
    est.per_layer_time_s.resize(toolpaths.size(), 0);

    double total_e = 0;

    for (size_t li = 0; li < toolpaths.size(); ++li) {
        const auto& layer = toolpaths[li];
        double layer_time = 0;

        for (const auto& move : layer.moves) {
            if (auto* ext = std::get_if<ExtrusionPath>(&move)) {
                for (size_t i = 1; i < ext->points.size(); ++i) {
                    Vec2d delta = ext->points[i].position - ext->points[i-1].position;
                    double dist = delta.norm();
                    double time = segment_time(dist, ext->speed, max_accel_);
                    est.print_time_s += time;
                    layer_time += time;

                    // Estimate extrusion
                    ExtrusionCalculator calc(0.4, filament_diameter,
                                             ext->height, ext->width, 1.0);
                    total_e += calc.extrusion_for_distance(dist);
                }
            } else if (auto* travel = std::get_if<TravelMove>(&move)) {
                Vec2d delta = travel->to - travel->from;
                double dist = delta.norm();
                double time = segment_time(dist, 150.0, max_accel_); // Default travel speed
                est.travel_time_s += time;
                layer_time += time;
            }
        }

        est.per_layer_time_s[li] = layer_time;
    }

    est.total_time_s = est.print_time_s + est.travel_time_s;
    est.filament_length_mm = total_e;

    // Weight and cost
    double filament_area = M_PI * (filament_diameter / 2.0) * (filament_diameter / 2.0);
    double volume_mm3 = total_e * filament_area;
    double volume_cm3 = volume_mm3 / 1000.0;
    est.filament_weight_g = volume_cm3 * material.density;
    est.filament_cost = (est.filament_weight_g / 1000.0) * material.cost_per_kg;

    return est;
}

} // namespace pxl
