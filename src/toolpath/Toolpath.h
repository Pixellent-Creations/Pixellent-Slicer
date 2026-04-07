#pragma once

#include "../core/Types.h"
#include <vector>
#include <variant>

namespace pxl {

struct ExtrusionPoint {
    Vec2d position;
    double width;
    double height;
    double speed;
    ExtrusionRole role;
};

struct ExtrusionPath {
    std::vector<ExtrusionPoint> points;
    ExtrusionRole role = ExtrusionRole::None;
    double width = 0.45;
    double height = 0.2;
    double speed = 60.0;
};

struct TravelMove {
    Vec2d from;
    Vec2d to;
    bool needs_retract = false;
    double z_hop = 0.0;
};

struct LayerToolpath {
    double z = 0;
    double layer_height = 0;
    std::vector<std::variant<ExtrusionPath, TravelMove>> moves;
};

} // namespace pxl
