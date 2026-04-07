#pragma once

#include "../core/Types.h"
#include <vector>

namespace pxl {

struct BridgeResult {
    ExPolygons bridge_regions;
    double optimal_angle = 0.0;
    double span_length = 0.0;
};

class BridgeDetector {
public:
    static BridgeResult detect(
        const ExPolygons& unsupported_area,
        const ExPolygons& lower_slices);

private:
    static double evaluate_angle(
        const ExPolygons& bridge_area,
        const ExPolygons& lower_slices,
        double angle);

    static double compute_span(
        const ExPolygons& bridge_area,
        double angle);
};

} // namespace pxl
