#pragma once

#include "../core/Settings.h"

namespace pxl {

class RetractManager {
public:
    explicit RetractManager(const Settings& settings);

    struct RetractResult {
        double retract_distance;
        double retract_speed;
        double unretract_extra;
        double z_hop;
        double wipe_distance;
    };

    RetractResult compute_retract() const;
    bool is_retracted() const { return retracted_; }
    void set_retracted(bool r) { retracted_ = r; }
    bool should_retract(double travel_distance) const;

private:
    bool enabled_;
    double retract_distance_;
    double retract_speed_;
    double unretract_extra_;
    bool z_hop_enable_;
    double z_hop_height_;
    bool wipe_enable_;
    double wipe_distance_;
    double min_travel_;
    bool retracted_ = false;
};

} // namespace pxl
