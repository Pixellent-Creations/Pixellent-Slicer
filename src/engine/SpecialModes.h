#pragma once

#include "../core/Types.h"
#include "../core/Settings.h"
#include <vector>

namespace pxl {

struct IroningLine {
    Vec2d start;
    Vec2d end;
};

class IroningPass {
public:
    explicit IroningPass(const Settings& settings);

    Polygons generate(const ExPolygons& top_surfaces) const;
    bool enabled() const { return enabled_; }

private:
    bool enabled_;
    double flow_rate_;
    double spacing_;
    double speed_;
    double extrusion_width_;
};

class FuzzySkin {
public:
    explicit FuzzySkin(const Settings& settings);

    Polygon apply(const Polygon& polygon) const;
    bool enabled() const { return enabled_; }

private:
    bool enabled_;
    double thickness_;
    double point_distance_;
};

} // namespace pxl
