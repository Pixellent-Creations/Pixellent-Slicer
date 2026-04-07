#pragma once

#include <string>
#include <sstream>

namespace pxl {

class GCodeFlavor {
public:
    virtual ~GCodeFlavor() = default;
    virtual std::string name() const = 0;

    virtual std::string set_temperature(int temp, int extruder, bool wait) = 0;
    virtual std::string set_bed_temperature(int temp, bool wait) = 0;
    virtual std::string set_fan_speed(int percent) = 0;
    virtual std::string fan_off() = 0;
    virtual std::string home_axes(bool x, bool y, bool z) = 0;
    virtual std::string set_absolute_positioning() = 0;
    virtual std::string set_relative_extrusion() = 0;
    virtual std::string reset_extruder() = 0;
    virtual std::string set_units_mm() = 0;
    virtual std::string set_acceleration(double accel) = 0;
    virtual std::string linear_advance(double k) = 0;
    virtual std::string comment(const std::string& text) = 0;
    virtual std::string layer_change(int layer, double z) = 0;
};

} // namespace pxl
