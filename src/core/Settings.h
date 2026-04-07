#pragma once

#include <string>
#include <unordered_map>
#include <variant>
#include <vector>
#include <stdexcept>

namespace pxl {

using SettingValue = std::variant<bool, int, double, std::string>;

struct SettingDefinition {
    std::string key;
    std::string label;
    std::string description;
    std::string category;
    SettingValue default_value;
    SettingValue min_value;
    SettingValue max_value;
    std::string unit;
    std::vector<std::string> enum_values;
    bool advanced = false;
    bool expert = false;
};

class Settings {
public:
    void set(const std::string& key, SettingValue val);
    SettingValue get(const std::string& key) const;
    double getDouble(const std::string& key) const;
    int getInt(const std::string& key) const;
    bool getBool(const std::string& key) const;
    std::string getString(const std::string& key) const;
    bool has(const std::string& key) const;
    void apply_overrides(const Settings& overrides);

    std::string to_json() const;
    static Settings from_json(const std::string& json);

    const std::unordered_map<std::string, SettingValue>& all() const { return values_; }

private:
    std::unordered_map<std::string, SettingValue> values_;
};

class SettingsRegistry {
public:
    static SettingsRegistry& instance();
    void register_setting(SettingDefinition def);
    const SettingDefinition* find(const std::string& key) const;
    std::vector<const SettingDefinition*> by_category(const std::string& cat) const;
    std::vector<std::string> categories() const;
    Settings create_defaults() const;
    const std::vector<SettingDefinition>& all_definitions() const { return definitions_; }

private:
    SettingsRegistry();
    void register_all_defaults();
    std::vector<SettingDefinition> definitions_;
    bool initialized_ = false;
};

// Setting key constants
namespace setting {
    // Quality
    constexpr auto LAYER_HEIGHT             = "layer_height";
    constexpr auto FIRST_LAYER_HEIGHT       = "first_layer_height";
    constexpr auto ADAPTIVE_LAYERS          = "adaptive_layers";
    constexpr auto ADAPTIVE_LAYERS_QUALITY  = "adaptive_layers_quality";

    // Shell / Walls
    constexpr auto WALL_COUNT               = "wall_count";
    constexpr auto WALL_THICKNESS           = "wall_thickness";
    constexpr auto OUTER_WALL_FIRST         = "outer_wall_first";
    constexpr auto DETECT_THIN_WALLS        = "detect_thin_walls";
    constexpr auto ENABLE_GAP_FILL          = "enable_gap_fill";

    // Top / Bottom
    constexpr auto TOP_LAYERS               = "top_layers";
    constexpr auto BOTTOM_LAYERS            = "bottom_layers";
    constexpr auto TOP_PATTERN              = "top_pattern";
    constexpr auto BOTTOM_PATTERN           = "bottom_pattern";

    // Infill
    constexpr auto INFILL_DENSITY           = "infill_density";
    constexpr auto INFILL_PATTERN           = "infill_pattern";
    constexpr auto INFILL_ANGLE             = "infill_angle";
    constexpr auto INFILL_OVERLAP           = "infill_overlap";

    // Speed
    constexpr auto PRINT_SPEED              = "print_speed";
    constexpr auto OUTER_WALL_SPEED         = "outer_wall_speed";
    constexpr auto INNER_WALL_SPEED         = "inner_wall_speed";
    constexpr auto INFILL_SPEED             = "infill_speed";
    constexpr auto SOLID_INFILL_SPEED       = "solid_infill_speed";
    constexpr auto TOP_SPEED                = "top_speed";
    constexpr auto TRAVEL_SPEED             = "travel_speed";
    constexpr auto SUPPORT_SPEED            = "support_speed";
    constexpr auto BRIDGE_SPEED             = "bridge_speed";
    constexpr auto FIRST_LAYER_SPEED        = "first_layer_speed";
    constexpr auto IRONING_SPEED            = "ironing_speed";

    // Acceleration
    constexpr auto PRINT_ACCELERATION       = "print_acceleration";
    constexpr auto TRAVEL_ACCELERATION      = "travel_acceleration";
    constexpr auto FIRST_LAYER_ACCELERATION = "first_layer_acceleration";
    constexpr auto PRINT_JERK               = "print_jerk";

    // Temperature
    constexpr auto PRINT_TEMP               = "print_temperature";
    constexpr auto PRINT_TEMP_FIRST_LAYER   = "print_temp_first_layer";
    constexpr auto BED_TEMP                 = "bed_temperature";
    constexpr auto BED_TEMP_FIRST_LAYER     = "bed_temp_first_layer";
    constexpr auto CHAMBER_TEMP             = "chamber_temperature";

    // Retraction
    constexpr auto RETRACT_ENABLE           = "retract_enable";
    constexpr auto RETRACT_DISTANCE         = "retract_distance";
    constexpr auto RETRACT_SPEED            = "retract_speed";
    constexpr auto RETRACT_EXTRA_PRIME      = "retract_extra_prime";
    constexpr auto Z_HOP                    = "z_hop_height";
    constexpr auto Z_HOP_ENABLE             = "z_hop_enable";
    constexpr auto WIPE_ENABLE              = "wipe_enable";
    constexpr auto WIPE_DISTANCE            = "wipe_distance";
    constexpr auto MIN_TRAVEL_FOR_RETRACT   = "min_travel_for_retract";

    // Extrusion
    constexpr auto NOZZLE_DIAMETER          = "nozzle_diameter";
    constexpr auto FILAMENT_DIAMETER        = "filament_diameter";
    constexpr auto EXTRUSION_WIDTH          = "extrusion_width";
    constexpr auto EXTRUSION_MULTIPLIER     = "extrusion_multiplier";
    constexpr auto LINEAR_ADVANCE_K         = "linear_advance_k";

    // Fan
    constexpr auto FAN_SPEED                = "fan_speed";
    constexpr auto FAN_SPEED_MIN            = "fan_speed_min";
    constexpr auto FAN_FIRST_LAYER          = "fan_first_layer";
    constexpr auto FAN_DISABLE_FIRST_LAYERS = "fan_disable_first_layers";

    // Support
    constexpr auto SUPPORT_ENABLE           = "support_enable";
    constexpr auto SUPPORT_TYPE             = "support_type";
    constexpr auto SUPPORT_ANGLE            = "support_angle";
    constexpr auto SUPPORT_DENSITY          = "support_density";
    constexpr auto SUPPORT_PATTERN          = "support_pattern";
    constexpr auto SUPPORT_INTERFACE_LAYERS = "support_interface_layers";
    constexpr auto SUPPORT_Z_DISTANCE       = "support_z_distance";
    constexpr auto SUPPORT_XY_DISTANCE      = "support_xy_distance";

    // Bed Adhesion
    constexpr auto ADHESION_TYPE            = "adhesion_type";
    constexpr auto SKIRT_LOOPS              = "skirt_loops";
    constexpr auto SKIRT_DISTANCE           = "skirt_distance";
    constexpr auto BRIM_WIDTH               = "brim_width";
    constexpr auto RAFT_LAYERS              = "raft_layers";

    // Seam
    constexpr auto SEAM_POSITION            = "seam_position";

    // Special Features
    constexpr auto ENABLE_IRONING           = "enable_ironing";
    constexpr auto IRONING_FLOW             = "ironing_flow";
    constexpr auto IRONING_SPACING          = "ironing_spacing";
    constexpr auto ENABLE_FUZZY_SKIN        = "enable_fuzzy_skin";
    constexpr auto FUZZY_SKIN_THICKNESS     = "fuzzy_skin_thickness";
    constexpr auto FUZZY_SKIN_POINT_DIST    = "fuzzy_skin_point_distance";
    constexpr auto ENABLE_COASTING          = "enable_coasting";
    constexpr auto COASTING_DISTANCE        = "coasting_distance";
    constexpr auto COMBING_MODE             = "combing_mode";

    // G-code
    constexpr auto GCODE_FLAVOR             = "gcode_flavor";
    constexpr auto START_GCODE              = "start_gcode";
    constexpr auto END_GCODE                = "end_gcode";
    constexpr auto BEFORE_LAYER_GCODE       = "before_layer_gcode";

} // namespace setting

} // namespace pxl
