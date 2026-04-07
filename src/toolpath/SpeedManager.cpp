#include "SpeedManager.h"

namespace pxl {

SpeedManager::SpeedManager(const Settings& settings) {
    print_speed_ = settings.getDouble(setting::PRINT_SPEED);
    outer_wall_speed_ = settings.getDouble(setting::OUTER_WALL_SPEED);
    inner_wall_speed_ = settings.getDouble(setting::INNER_WALL_SPEED);
    infill_speed_ = settings.getDouble(setting::INFILL_SPEED);
    solid_infill_speed_ = settings.getDouble(setting::SOLID_INFILL_SPEED);
    top_speed_ = settings.getDouble(setting::TOP_SPEED);
    travel_speed_ = settings.getDouble(setting::TRAVEL_SPEED);
    support_speed_ = settings.getDouble(setting::SUPPORT_SPEED);
    bridge_speed_ = settings.getDouble(setting::BRIDGE_SPEED);
    first_layer_speed_ = settings.getDouble(setting::FIRST_LAYER_SPEED);
    ironing_speed_ = settings.getDouble(setting::IRONING_SPEED);
}

double SpeedManager::speed_for_role(ExtrusionRole role) const {
    switch (role) {
        case ExtrusionRole::ExternalPerimeter:
        case ExtrusionRole::OverhangPerimeter:
            return outer_wall_speed_;
        case ExtrusionRole::Perimeter:
        case ExtrusionRole::InternalPerimeter:
            return inner_wall_speed_;
        case ExtrusionRole::Infill:
            return infill_speed_;
        case ExtrusionRole::SolidInfill:
        case ExtrusionRole::BottomSolidInfill:
            return solid_infill_speed_;
        case ExtrusionRole::TopSolidInfill:
            return top_speed_;
        case ExtrusionRole::BridgeInfill:
            return bridge_speed_;
        case ExtrusionRole::SupportMaterial:
        case ExtrusionRole::SupportInterface:
            return support_speed_;
        case ExtrusionRole::Skirt:
        case ExtrusionRole::Brim:
            return first_layer_speed_;
        case ExtrusionRole::Ironing:
            return ironing_speed_;
        case ExtrusionRole::Travel:
            return travel_speed_;
        case ExtrusionRole::GapFill:
            return outer_wall_speed_;
        default:
            return print_speed_;
    }
}

} // namespace pxl
