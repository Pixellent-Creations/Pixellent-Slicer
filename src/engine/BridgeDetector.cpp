#include "BridgeDetector.h"
#include <cmath>
#include <algorithm>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace pxl {

double BridgeDetector::compute_span(const ExPolygons& bridge_area, double angle) {
    if (bridge_area.empty()) return 0.0;

    double angle_rad = angle * M_PI / 180.0;
    double cos_a = std::cos(angle_rad);
    double sin_a = std::sin(angle_rad);

    double max_span = 0.0;
    for (const auto& ep : bridge_area) {
        for (size_t i = 0; i < ep.contour.size(); ++i) {
            for (size_t j = i + 1; j < ep.contour.size(); ++j) {
                double dx = unscale_(ep.contour[j].x() - ep.contour[i].x());
                double dy = unscale_(ep.contour[j].y() - ep.contour[i].y());
                // Project distance onto the bridge direction
                double projected = std::abs(dx * cos_a + dy * sin_a);
                max_span = std::max(max_span, projected);
            }
        }
    }
    return max_span;
}

double BridgeDetector::evaluate_angle(
    const ExPolygons& bridge_area,
    const ExPolygons& lower_slices,
    double angle)
{
    // The optimal angle minimizes the maximum unsupported span
    return compute_span(bridge_area, angle);
}

BridgeResult BridgeDetector::detect(
    const ExPolygons& unsupported_area,
    const ExPolygons& lower_slices)
{
    BridgeResult result;
    result.bridge_regions = unsupported_area;

    if (unsupported_area.empty()) return result;

    // Test angles in 15-degree increments to find the optimal bridge direction
    double best_angle = 0.0;
    double min_span = std::numeric_limits<double>::max();

    for (int angle_deg = 0; angle_deg < 180; angle_deg += 15) {
        double span = evaluate_angle(unsupported_area, lower_slices, static_cast<double>(angle_deg));
        if (span < min_span) {
            min_span = span;
            best_angle = static_cast<double>(angle_deg);
        }
    }

    // Refine around the best angle with 1-degree precision
    for (int delta = -14; delta <= 14; ++delta) {
        double angle = best_angle + delta;
        double span = evaluate_angle(unsupported_area, lower_slices, angle);
        if (span < min_span) {
            min_span = span;
            best_angle = angle;
        }
    }

    result.optimal_angle = best_angle;
    result.span_length = min_span;
    return result;
}

} // namespace pxl
