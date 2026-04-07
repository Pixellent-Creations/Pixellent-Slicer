#include "Settings.h"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <set>

namespace pxl {

// Settings implementation
void Settings::set(const std::string& key, SettingValue val) {
    values_[key] = std::move(val);
}

SettingValue Settings::get(const std::string& key) const {
    auto it = values_.find(key);
    if (it != values_.end()) return it->second;
    // Fall back to registry default
    auto* def = SettingsRegistry::instance().find(key);
    if (def) return def->default_value;
    return SettingValue{};
}

double Settings::getDouble(const std::string& key) const {
    auto val = get(key);
    if (auto* d = std::get_if<double>(&val)) return *d;
    if (auto* i = std::get_if<int>(&val)) return static_cast<double>(*i);
    return 0.0;
}

int Settings::getInt(const std::string& key) const {
    auto val = get(key);
    if (auto* i = std::get_if<int>(&val)) return *i;
    if (auto* d = std::get_if<double>(&val)) return static_cast<int>(*d);
    return 0;
}

bool Settings::getBool(const std::string& key) const {
    auto val = get(key);
    if (auto* b = std::get_if<bool>(&val)) return *b;
    return false;
}

std::string Settings::getString(const std::string& key) const {
    auto val = get(key);
    if (auto* s = std::get_if<std::string>(&val)) return *s;
    return "";
}

bool Settings::has(const std::string& key) const {
    return values_.find(key) != values_.end();
}

void Settings::apply_overrides(const Settings& overrides) {
    for (const auto& [k, v] : overrides.values_) {
        values_[k] = v;
    }
}

std::string Settings::to_json() const {
    nlohmann::json j;
    for (const auto& [key, val] : values_) {
        std::visit([&j, &key](const auto& v) {
            j[key] = v;
        }, val);
    }
    return j.dump(2);
}

Settings Settings::from_json(const std::string& json_str) {
    Settings s;
    auto j = nlohmann::json::parse(json_str);
    for (auto& [key, value] : j.items()) {
        if (value.is_boolean()) {
            s.set(key, value.get<bool>());
        } else if (value.is_number_integer()) {
            s.set(key, value.get<int>());
        } else if (value.is_number_float()) {
            s.set(key, value.get<double>());
        } else if (value.is_string()) {
            s.set(key, value.get<std::string>());
        }
    }
    return s;
}

// SettingsRegistry implementation
SettingsRegistry& SettingsRegistry::instance() {
    static SettingsRegistry reg;
    return reg;
}

SettingsRegistry::SettingsRegistry() {
    register_all_defaults();
}

void SettingsRegistry::register_setting(SettingDefinition def) {
    definitions_.push_back(std::move(def));
}

const SettingDefinition* SettingsRegistry::find(const std::string& key) const {
    for (const auto& d : definitions_) {
        if (d.key == key) return &d;
    }
    return nullptr;
}

std::vector<const SettingDefinition*> SettingsRegistry::by_category(const std::string& cat) const {
    std::vector<const SettingDefinition*> result;
    for (const auto& d : definitions_) {
        if (d.category == cat) result.push_back(&d);
    }
    return result;
}

std::vector<std::string> SettingsRegistry::categories() const {
    std::set<std::string> cats;
    for (const auto& d : definitions_) {
        cats.insert(d.category);
    }
    return {cats.begin(), cats.end()};
}

Settings SettingsRegistry::create_defaults() const {
    Settings s;
    for (const auto& d : definitions_) {
        s.set(d.key, d.default_value);
    }
    return s;
}

void SettingsRegistry::register_all_defaults() {
    using namespace setting;

    // Quality
    register_setting({LAYER_HEIGHT, "Layer Height", "Height of each printed layer", "Quality",
                      0.2, 0.01, 1.0, "mm", {}, false, false});
    register_setting({FIRST_LAYER_HEIGHT, "First Layer Height", "Height of the first layer", "Quality",
                      0.3, 0.05, 1.0, "mm", {}, false, false});
    register_setting({ADAPTIVE_LAYERS, "Adaptive Layers", "Vary layer height based on model curvature", "Quality",
                      false, false, true, "", {}, true, false});

    // Shell / Walls
    register_setting({WALL_COUNT, "Wall Count", "Number of perimeter walls", "Shell",
                      3, 0, 100, "", {}, false, false});
    register_setting({OUTER_WALL_FIRST, "Outer Wall First", "Print outer wall before inner walls", "Shell",
                      false, false, true, "", {}, true, false});
    register_setting({DETECT_THIN_WALLS, "Detect Thin Walls", "Detect and fill thin wall regions", "Shell",
                      true, false, true, "", {}, true, false});
    register_setting({ENABLE_GAP_FILL, "Gap Fill", "Fill gaps between walls", "Shell",
                      true, false, true, "", {}, true, false});

    // Top / Bottom
    register_setting({TOP_LAYERS, "Top Layers", "Number of solid top layers", "Shell",
                      4, 0, 100, "", {}, false, false});
    register_setting({BOTTOM_LAYERS, "Bottom Layers", "Number of solid bottom layers", "Shell",
                      4, 0, 100, "", {}, false, false});
    register_setting({TOP_PATTERN, "Top Pattern", "Infill pattern for top surfaces", "Shell",
                      std::string("rectilinear"), std::string(""), std::string(""), "",
                      {"rectilinear", "concentric", "monotonic"}, true, false});
    register_setting({BOTTOM_PATTERN, "Bottom Pattern", "Infill pattern for bottom surfaces", "Shell",
                      std::string("rectilinear"), std::string(""), std::string(""), "",
                      {"rectilinear", "concentric", "monotonic"}, true, false});

    // Infill
    register_setting({INFILL_DENSITY, "Infill Density", "Percentage of infill density", "Infill",
                      20.0, 0.0, 100.0, "%", {}, false, false});
    register_setting({INFILL_PATTERN, "Infill Pattern", "Pattern used for sparse infill", "Infill",
                      std::string("grid"), std::string(""), std::string(""), "",
                      {"rectilinear", "grid", "triangles", "honeycomb", "gyroid", "cubic",
                       "adaptive_cubic", "lightning", "concentric", "cross", "cross3d"},
                      false, false});
    register_setting({INFILL_ANGLE, "Infill Angle", "Base angle for infill lines", "Infill",
                      45.0, 0.0, 360.0, "deg", {}, true, false});
    register_setting({INFILL_OVERLAP, "Infill Overlap", "Overlap of infill lines with perimeters", "Infill",
                      25.0, 0.0, 100.0, "%", {}, true, false});

    // Speed
    register_setting({PRINT_SPEED, "Print Speed", "Default printing speed", "Speed",
                      60.0, 1.0, 500.0, "mm/s", {}, false, false});
    register_setting({OUTER_WALL_SPEED, "Outer Wall Speed", "Speed for external perimeters", "Speed",
                      30.0, 1.0, 500.0, "mm/s", {}, false, false});
    register_setting({INNER_WALL_SPEED, "Inner Wall Speed", "Speed for internal perimeters", "Speed",
                      60.0, 1.0, 500.0, "mm/s", {}, false, false});
    register_setting({INFILL_SPEED, "Infill Speed", "Speed for sparse infill", "Speed",
                      80.0, 1.0, 500.0, "mm/s", {}, false, false});
    register_setting({SOLID_INFILL_SPEED, "Solid Infill Speed", "Speed for solid infill", "Speed",
                      60.0, 1.0, 500.0, "mm/s", {}, false, false});
    register_setting({TOP_SPEED, "Top Surface Speed", "Speed for top solid surfaces", "Speed",
                      30.0, 1.0, 500.0, "mm/s", {}, false, false});
    register_setting({TRAVEL_SPEED, "Travel Speed", "Speed for non-print travel moves", "Speed",
                      150.0, 1.0, 500.0, "mm/s", {}, false, false});
    register_setting({SUPPORT_SPEED, "Support Speed", "Speed for support structures", "Speed",
                      40.0, 1.0, 500.0, "mm/s", {}, true, false});
    register_setting({BRIDGE_SPEED, "Bridge Speed", "Speed for bridges over gaps", "Speed",
                      25.0, 1.0, 200.0, "mm/s", {}, true, false});
    register_setting({FIRST_LAYER_SPEED, "First Layer Speed", "Speed for the first layer", "Speed",
                      20.0, 1.0, 200.0, "mm/s", {}, false, false});
    register_setting({IRONING_SPEED, "Ironing Speed", "Speed for ironing top surfaces", "Speed",
                      15.0, 1.0, 100.0, "mm/s", {}, true, false});

    // Acceleration
    register_setting({PRINT_ACCELERATION, "Print Acceleration", "Acceleration during printing", "Speed",
                      0.0, 0.0, 50000.0, "mm/s2", {}, true, false});
    register_setting({TRAVEL_ACCELERATION, "Travel Acceleration", "Acceleration during travel moves", "Speed",
                      0.0, 0.0, 50000.0, "mm/s2", {}, true, false});
    register_setting({FIRST_LAYER_ACCELERATION, "First Layer Acceleration", "Acceleration for first layer", "Speed",
                      0.0, 0.0, 50000.0, "mm/s2", {}, true, false});
    register_setting({PRINT_JERK, "Print Jerk", "Jerk limit during printing", "Speed",
                      0.0, 0.0, 100.0, "mm/s", {}, true, true});

    // Temperature
    register_setting({PRINT_TEMP, "Print Temperature", "Nozzle temperature during printing", "Temperature",
                      200, 0, 500, "C", {}, false, false});
    register_setting({PRINT_TEMP_FIRST_LAYER, "First Layer Temperature", "Nozzle temp for first layer", "Temperature",
                      205, 0, 500, "C", {}, false, false});
    register_setting({BED_TEMP, "Bed Temperature", "Heated bed temperature", "Temperature",
                      60, 0, 200, "C", {}, false, false});
    register_setting({BED_TEMP_FIRST_LAYER, "First Layer Bed Temp", "Bed temperature for first layer", "Temperature",
                      65, 0, 200, "C", {}, false, false});
    register_setting({CHAMBER_TEMP, "Chamber Temperature", "Enclosed chamber temperature", "Temperature",
                      0, 0, 100, "C", {}, true, true});

    // Retraction
    register_setting({RETRACT_ENABLE, "Enable Retraction", "Retract filament on travel moves", "Retraction",
                      true, false, true, "", {}, false, false});
    register_setting({RETRACT_DISTANCE, "Retraction Distance", "Length of filament to retract", "Retraction",
                      5.0, 0.0, 20.0, "mm", {}, false, false});
    register_setting({RETRACT_SPEED, "Retraction Speed", "Speed of filament retraction", "Retraction",
                      45.0, 1.0, 200.0, "mm/s", {}, false, false});
    register_setting({RETRACT_EXTRA_PRIME, "Extra Prime Amount", "Extra filament after unretract", "Retraction",
                      0.0, -5.0, 5.0, "mm", {}, true, false});
    register_setting({Z_HOP_ENABLE, "Enable Z Hop", "Lift nozzle during travel moves", "Retraction",
                      false, false, true, "", {}, true, false});
    register_setting({Z_HOP, "Z Hop Height", "Distance to lift nozzle during travel", "Retraction",
                      0.2, 0.0, 5.0, "mm", {}, true, false});
    register_setting({WIPE_ENABLE, "Enable Wipe", "Wipe nozzle before retract", "Retraction",
                      false, false, true, "", {}, true, true});
    register_setting({WIPE_DISTANCE, "Wipe Distance", "Distance to wipe before retract", "Retraction",
                      2.0, 0.0, 20.0, "mm", {}, true, true});
    register_setting({MIN_TRAVEL_FOR_RETRACT, "Minimum Travel", "Minimum travel distance to trigger retraction", "Retraction",
                      1.5, 0.0, 50.0, "mm", {}, true, false});

    // Extrusion
    register_setting({NOZZLE_DIAMETER, "Nozzle Diameter", "Diameter of the printer nozzle", "Extrusion",
                      0.4, 0.1, 2.0, "mm", {}, false, false});
    register_setting({FILAMENT_DIAMETER, "Filament Diameter", "Diameter of the filament", "Extrusion",
                      1.75, 1.0, 3.0, "mm", {}, false, false});
    register_setting({EXTRUSION_WIDTH, "Extrusion Width", "Width of extruded lines", "Extrusion",
                      0.45, 0.1, 2.0, "mm", {}, true, false});
    register_setting({EXTRUSION_MULTIPLIER, "Extrusion Multiplier", "Global flow rate multiplier", "Extrusion",
                      1.0, 0.5, 2.0, "", {}, true, false});
    register_setting({LINEAR_ADVANCE_K, "Linear Advance K", "Pressure advance K-factor", "Extrusion",
                      0.0, 0.0, 2.0, "", {}, true, true});

    // Fan
    register_setting({FAN_SPEED, "Fan Speed", "Part cooling fan speed", "Cooling",
                      100, 0, 100, "%", {}, false, false});
    register_setting({FAN_SPEED_MIN, "Minimum Fan Speed", "Minimum fan speed", "Cooling",
                      100, 0, 100, "%", {}, true, false});
    register_setting({FAN_FIRST_LAYER, "Fan on First Layer", "Enable fan on first layer", "Cooling",
                      false, false, true, "", {}, false, false});
    register_setting({FAN_DISABLE_FIRST_LAYERS, "Disable Fan First N Layers", "Number of initial layers without fan", "Cooling",
                      1, 0, 100, "", {}, true, false});

    // Support
    register_setting({SUPPORT_ENABLE, "Enable Support", "Generate support structures", "Support",
                      false, false, true, "", {}, false, false});
    register_setting({SUPPORT_TYPE, "Support Type", "Type of support structures to generate", "Support",
                      std::string("normal"), std::string(""), std::string(""), "",
                      {"normal", "tree"}, false, false});
    register_setting({SUPPORT_ANGLE, "Support Angle", "Minimum overhang angle for support", "Support",
                      45.0, 0.0, 90.0, "deg", {}, false, false});
    register_setting({SUPPORT_DENSITY, "Support Density", "Density of support structures", "Support",
                      15.0, 0.0, 100.0, "%", {}, false, false});
    register_setting({SUPPORT_PATTERN, "Support Pattern", "Infill pattern for supports", "Support",
                      std::string("zigzag"), std::string(""), std::string(""), "",
                      {"grid", "lines", "zigzag"}, true, false});
    register_setting({SUPPORT_INTERFACE_LAYERS, "Support Interface Layers", "Dense layers at top/bottom of supports", "Support",
                      2, 0, 20, "", {}, true, false});
    register_setting({SUPPORT_Z_DISTANCE, "Support Z Distance", "Vertical gap between support and model", "Support",
                      0.2, 0.0, 2.0, "mm", {}, true, false});
    register_setting({SUPPORT_XY_DISTANCE, "Support XY Distance", "Horizontal gap between support and model", "Support",
                      0.7, 0.0, 5.0, "mm", {}, true, false});

    // Bed Adhesion
    register_setting({ADHESION_TYPE, "Bed Adhesion Type", "Type of bed adhesion (skirt, brim, raft)", "Adhesion",
                      std::string("skirt"), std::string(""), std::string(""), "",
                      {"none", "skirt", "brim", "raft"}, false, false});
    register_setting({SKIRT_LOOPS, "Skirt Loops", "Number of skirt loops around the object", "Adhesion",
                      2, 0, 20, "", {}, false, false});
    register_setting({SKIRT_DISTANCE, "Skirt Distance", "Distance of skirt from the object", "Adhesion",
                      5.0, 0.0, 50.0, "mm", {}, false, false});
    register_setting({BRIM_WIDTH, "Brim Width", "Width of the brim", "Adhesion",
                      8.0, 0.0, 50.0, "mm", {}, false, false});
    register_setting({RAFT_LAYERS, "Raft Layers", "Number of raft layers", "Adhesion",
                      3, 1, 10, "", {}, true, false});

    // Seam
    register_setting({SEAM_POSITION, "Seam Position", "Where to place layer seams", "Shell",
                      std::string("nearest"), std::string(""), std::string(""), "",
                      {"nearest", "aligned", "random", "rear", "sharpest_corner"}, true, false});

    // Special Features
    register_setting({ENABLE_IRONING, "Enable Ironing", "Smooth top surfaces with extra passes", "Special",
                      false, false, true, "", {}, true, false});
    register_setting({IRONING_FLOW, "Ironing Flow", "Extrusion flow for ironing passes", "Special",
                      10.0, 0.0, 100.0, "%", {}, true, false});
    register_setting({IRONING_SPACING, "Ironing Spacing", "Line spacing for ironing", "Special",
                      0.1, 0.01, 1.0, "mm", {}, true, true});
    register_setting({ENABLE_FUZZY_SKIN, "Enable Fuzzy Skin", "Add random texture to outer walls", "Special",
                      false, false, true, "", {}, true, false});
    register_setting({FUZZY_SKIN_THICKNESS, "Fuzzy Skin Thickness", "Maximum displacement of fuzzy skin", "Special",
                      0.3, 0.05, 2.0, "mm", {}, true, true});
    register_setting({FUZZY_SKIN_POINT_DIST, "Fuzzy Skin Point Distance", "Average distance between fuzzy skin points", "Special",
                      0.8, 0.1, 5.0, "mm", {}, true, true});
    register_setting({ENABLE_COASTING, "Enable Coasting", "Stop extrusion before end of perimeter", "Special",
                      false, false, true, "", {}, true, true});
    register_setting({COASTING_DISTANCE, "Coasting Distance", "Length to coast without extrusion", "Special",
                      0.8, 0.0, 5.0, "mm", {}, true, true});
    register_setting({COMBING_MODE, "Combing Mode", "Travel move routing to avoid crossing perimeters", "Special",
                      std::string("off"), std::string(""), std::string(""), "",
                      {"off", "all", "not_in_skin", "infill"}, true, false});

    // G-code
    register_setting({GCODE_FLAVOR, "G-code Flavor", "Firmware dialect for G-code output", "GCode",
                      std::string("marlin"), std::string(""), std::string(""), "",
                      {"marlin", "klipper", "reprap", "smoothieware"}, false, false});
    register_setting({START_GCODE, "Start G-code", "G-code commands at the start of the print", "GCode",
                      std::string("G28 ; Home all axes\nG92 E0 ; Reset extruder\nG1 Z5 F3000 ; Lift nozzle\n"),
                      std::string(""), std::string(""), "", {}, true, false});
    register_setting({END_GCODE, "End G-code", "G-code commands at the end of the print", "GCode",
                      std::string("G91 ; Relative positioning\nG1 E-2 F2700 ; Retract\nG1 Z10 F3000 ; Lift\nG90 ; Absolute positioning\nG28 X Y ; Home X Y\nM104 S0 ; Turn off hotend\nM140 S0 ; Turn off bed\nM84 ; Disable motors\n"),
                      std::string(""), std::string(""), "", {}, true, false});
    register_setting({BEFORE_LAYER_GCODE, "Before Layer G-code", "G-code inserted before each layer", "GCode",
                      std::string(""), std::string(""), std::string(""), "", {}, true, true});

    initialized_ = true;
}

} // namespace pxl
