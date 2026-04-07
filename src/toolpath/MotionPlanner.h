#pragma once

#include "../core/Types.h"
#include "../core/Settings.h"
#include "Toolpath.h"
#include "../engine/SeamPlacer.h"
#include <vector>
#include <string>

namespace pxl {

class MotionPlanner {
public:
    explicit MotionPlanner(const Settings& settings);

    LayerToolpath plan_layer(
        const std::vector<ExtrusionPath>& paths,
        double z, double layer_height,
        int layer_index) const;

private:
    double min_travel_for_retract_;
    double travel_speed_;
    bool retract_enabled_;
    std::string combing_mode_;
    SeamPlacer seam_placer_;

    std::vector<size_t> optimize_path_order(
        const std::vector<ExtrusionPath>& paths,
        const Vec2d& start_pos) const;

    TravelMove create_travel(const Vec2d& from, const Vec2d& to) const;
};

} // namespace pxl
