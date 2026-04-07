#include "RetractManager.h"

namespace pxl {

RetractManager::RetractManager(const Settings& settings) {
    enabled_ = settings.getBool(setting::RETRACT_ENABLE);
    retract_distance_ = settings.getDouble(setting::RETRACT_DISTANCE);
    retract_speed_ = settings.getDouble(setting::RETRACT_SPEED);
    unretract_extra_ = settings.getDouble(setting::RETRACT_EXTRA_PRIME);
    z_hop_enable_ = settings.getBool(setting::Z_HOP_ENABLE);
    z_hop_height_ = settings.getDouble(setting::Z_HOP);
    wipe_enable_ = settings.getBool(setting::WIPE_ENABLE);
    wipe_distance_ = settings.getDouble(setting::WIPE_DISTANCE);
    min_travel_ = settings.getDouble(setting::MIN_TRAVEL_FOR_RETRACT);
}

RetractManager::RetractResult RetractManager::compute_retract() const {
    return {
        retract_distance_,
        retract_speed_,
        unretract_extra_,
        z_hop_enable_ ? z_hop_height_ : 0.0,
        wipe_enable_ ? wipe_distance_ : 0.0
    };
}

bool RetractManager::should_retract(double travel_distance) const {
    if (!enabled_) return false;
    return travel_distance >= min_travel_;
}

} // namespace pxl
