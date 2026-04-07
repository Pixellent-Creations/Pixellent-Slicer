#pragma once

#include "../GCodeFlavor.h"
#include <sstream>
#include <iomanip>

namespace pxl {

class MarlinFlavor : public GCodeFlavor {
public:
    std::string name() const override { return "marlin"; }

    std::string set_temperature(int temp, int extruder, bool wait) override {
        std::ostringstream ss;
        ss << (wait ? "M109" : "M104") << " S" << temp;
        if (extruder > 0) ss << " T" << extruder;
        return ss.str();
    }

    std::string set_bed_temperature(int temp, bool wait) override {
        std::ostringstream ss;
        ss << (wait ? "M190" : "M140") << " S" << temp;
        return ss.str();
    }

    std::string set_fan_speed(int percent) override {
        int pwm = percent * 255 / 100;
        return "M106 S" + std::to_string(pwm);
    }

    std::string fan_off() override { return "M107"; }

    std::string home_axes(bool x, bool y, bool z) override {
        std::string cmd = "G28";
        if (x && y && z) return cmd;
        if (x) cmd += " X";
        if (y) cmd += " Y";
        if (z) cmd += " Z";
        return cmd;
    }

    std::string set_absolute_positioning() override { return "G90"; }
    std::string set_relative_extrusion() override { return "M83"; }
    std::string reset_extruder() override { return "G92 E0"; }
    std::string set_units_mm() override { return "G21"; }

    std::string set_acceleration(double accel) override {
        std::ostringstream ss;
        ss << "M204 S" << std::fixed << std::setprecision(0) << accel;
        return ss.str();
    }

    std::string linear_advance(double k) override {
        std::ostringstream ss;
        ss << "M900 K" << std::fixed << std::setprecision(3) << k;
        return ss.str();
    }

    std::string comment(const std::string& text) override {
        return "; " + text;
    }

    std::string layer_change(int layer, double z) override {
        std::ostringstream ss;
        ss << ";LAYER:" << layer;
        return ss.str();
    }
};

class KlipperFlavor : public MarlinFlavor {
public:
    std::string name() const override { return "klipper"; }

    std::string set_acceleration(double accel) override {
        std::ostringstream ss;
        ss << "SET_VELOCITY_LIMIT ACCEL=" << std::fixed << std::setprecision(0) << accel;
        return ss.str();
    }

    std::string linear_advance(double k) override {
        std::ostringstream ss;
        ss << "SET_PRESSURE_ADVANCE ADVANCE=" << std::fixed << std::setprecision(4) << k;
        return ss.str();
    }
};

class RepRapFlavor : public MarlinFlavor {
public:
    std::string name() const override { return "reprap"; }

    std::string set_fan_speed(int percent) override {
        std::ostringstream ss;
        ss << "M106 S" << std::fixed << std::setprecision(2) << (percent / 100.0);
        return ss.str();
    }
};

class SmoothiewareFlavor : public MarlinFlavor {
public:
    std::string name() const override { return "smoothieware"; }
};

} // namespace pxl
