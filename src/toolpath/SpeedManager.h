#pragma once

#include "../core/Types.h"
#include "../core/Settings.h"

namespace pxl {

class SpeedManager {
public:
    explicit SpeedManager(const Settings& settings);

    double speed_for_role(ExtrusionRole role) const;
    double first_layer_speed() const { return first_layer_speed_; }
    double travel_speed() const { return travel_speed_; }
    double bridge_speed() const { return bridge_speed_; }

private:
    double print_speed_;
    double outer_wall_speed_;
    double inner_wall_speed_;
    double infill_speed_;
    double solid_infill_speed_;
    double top_speed_;
    double travel_speed_;
    double support_speed_;
    double bridge_speed_;
    double first_layer_speed_;
    double ironing_speed_;
};

} // namespace pxl
