#include "ProfileIO.h"
#include <nlohmann/json.hpp>
#include <fstream>

namespace pxl {

using json = nlohmann::json;

bool ProfileIO::save_printer(const PrinterProfile& p, const std::string& path) {
    json j;
    j["name"] = p.name;
    j["manufacturer"] = p.manufacturer;
    j["printer_type"] = p.printer_type;
    j["bed_width"] = p.bed_width;
    j["bed_depth"] = p.bed_depth;
    j["bed_height"] = p.bed_height;
    j["heated_bed"] = p.heated_bed;
    j["enclosed_chamber"] = p.enclosed_chamber;
    j["extruder_count"] = p.extruder_count;
    j["nozzle_diameters"] = p.nozzle_diameters;
    j["gcode_flavor"] = p.gcode_flavor;
    j["start_gcode"] = p.start_gcode;
    j["end_gcode"] = p.end_gcode;
    j["before_layer_gcode"] = p.before_layer_gcode;
    j["toolchange_gcode"] = p.toolchange_gcode;
    j["max_feedrate_x"] = p.max_feedrate_x;
    j["max_feedrate_y"] = p.max_feedrate_y;
    j["max_feedrate_z"] = p.max_feedrate_z;
    j["max_feedrate_e"] = p.max_feedrate_e;
    j["max_accel_x"] = p.max_accel_x;
    j["max_accel_y"] = p.max_accel_y;
    j["max_accel_z"] = p.max_accel_z;
    j["max_accel_e"] = p.max_accel_e;
    j["max_jerk_x"] = p.max_jerk_x;
    j["max_jerk_y"] = p.max_jerk_y;
    j["max_jerk_z"] = p.max_jerk_z;
    j["max_jerk_e"] = p.max_jerk_e;

    std::ofstream out(path);
    if (!out.is_open()) return false;
    out << j.dump(2);
    return true;
}

bool ProfileIO::load_printer(const std::string& path, PrinterProfile& p) {
    std::ifstream in(path);
    if (!in.is_open()) return false;
    json j;
    try { j = json::parse(in); } catch (...) { return false; }

    if (j.contains("name")) p.name = j["name"];
    if (j.contains("manufacturer")) p.manufacturer = j["manufacturer"];
    if (j.contains("printer_type")) p.printer_type = j["printer_type"];
    if (j.contains("bed_width")) p.bed_width = j["bed_width"];
    if (j.contains("bed_depth")) p.bed_depth = j["bed_depth"];
    if (j.contains("bed_height")) p.bed_height = j["bed_height"];
    if (j.contains("heated_bed")) p.heated_bed = j["heated_bed"];
    if (j.contains("enclosed_chamber")) p.enclosed_chamber = j["enclosed_chamber"];
    if (j.contains("extruder_count")) p.extruder_count = j["extruder_count"];
    if (j.contains("nozzle_diameters")) p.nozzle_diameters = j["nozzle_diameters"].get<std::vector<double>>();
    if (j.contains("gcode_flavor")) p.gcode_flavor = j["gcode_flavor"];
    if (j.contains("start_gcode")) p.start_gcode = j["start_gcode"];
    if (j.contains("end_gcode")) p.end_gcode = j["end_gcode"];
    if (j.contains("before_layer_gcode")) p.before_layer_gcode = j["before_layer_gcode"];
    if (j.contains("toolchange_gcode")) p.toolchange_gcode = j["toolchange_gcode"];
    if (j.contains("max_feedrate_x")) p.max_feedrate_x = j["max_feedrate_x"];
    if (j.contains("max_feedrate_y")) p.max_feedrate_y = j["max_feedrate_y"];
    if (j.contains("max_feedrate_z")) p.max_feedrate_z = j["max_feedrate_z"];
    if (j.contains("max_feedrate_e")) p.max_feedrate_e = j["max_feedrate_e"];
    if (j.contains("max_accel_x")) p.max_accel_x = j["max_accel_x"];
    if (j.contains("max_accel_y")) p.max_accel_y = j["max_accel_y"];
    if (j.contains("max_accel_z")) p.max_accel_z = j["max_accel_z"];
    if (j.contains("max_accel_e")) p.max_accel_e = j["max_accel_e"];
    if (j.contains("max_jerk_x")) p.max_jerk_x = j["max_jerk_x"];
    if (j.contains("max_jerk_y")) p.max_jerk_y = j["max_jerk_y"];
    if (j.contains("max_jerk_z")) p.max_jerk_z = j["max_jerk_z"];
    if (j.contains("max_jerk_e")) p.max_jerk_e = j["max_jerk_e"];

    return true;
}

bool ProfileIO::save_material(const MaterialProfile& m, const std::string& path) {
    json j;
    j["name"] = m.name;
    j["type"] = m.type;
    j["diameter"] = m.diameter;
    j["density"] = m.density;
    j["cost_per_kg"] = m.cost_per_kg;
    j["print_temp"] = m.print_temp;
    j["print_temp_first_layer"] = m.print_temp_first_layer;
    j["bed_temp"] = m.bed_temp;
    j["bed_temp_first_layer"] = m.bed_temp_first_layer;
    j["fan_speed"] = m.fan_speed;
    j["fan_speed_first_layers"] = m.fan_speed_first_layers;
    j["fan_disable_first_layers"] = m.fan_disable_first_layers;
    j["retract_distance"] = m.retract_distance;
    j["retract_speed"] = m.retract_speed;
    j["max_volumetric_speed"] = m.max_volumetric_speed;
    j["linear_advance_k"] = m.linear_advance_k;

    std::ofstream out(path);
    if (!out.is_open()) return false;
    out << j.dump(2);
    return true;
}

bool ProfileIO::load_material(const std::string& path, MaterialProfile& m) {
    std::ifstream in(path);
    if (!in.is_open()) return false;
    json j;
    try { j = json::parse(in); } catch (...) { return false; }

    if (j.contains("name")) m.name = j["name"];
    if (j.contains("type")) m.type = j["type"];
    if (j.contains("diameter")) m.diameter = j["diameter"];
    if (j.contains("density")) m.density = j["density"];
    if (j.contains("cost_per_kg")) m.cost_per_kg = j["cost_per_kg"];
    if (j.contains("print_temp")) m.print_temp = j["print_temp"];
    if (j.contains("print_temp_first_layer")) m.print_temp_first_layer = j["print_temp_first_layer"];
    if (j.contains("bed_temp")) m.bed_temp = j["bed_temp"];
    if (j.contains("bed_temp_first_layer")) m.bed_temp_first_layer = j["bed_temp_first_layer"];
    if (j.contains("fan_speed")) m.fan_speed = j["fan_speed"];
    if (j.contains("fan_speed_first_layers")) m.fan_speed_first_layers = j["fan_speed_first_layers"];
    if (j.contains("fan_disable_first_layers")) m.fan_disable_first_layers = j["fan_disable_first_layers"];
    if (j.contains("retract_distance")) m.retract_distance = j["retract_distance"];
    if (j.contains("retract_speed")) m.retract_speed = j["retract_speed"];
    if (j.contains("max_volumetric_speed")) m.max_volumetric_speed = j["max_volumetric_speed"];
    if (j.contains("linear_advance_k")) m.linear_advance_k = j["linear_advance_k"];

    return true;
}

bool ProfileIO::save_quality(const QualityPreset& q, const std::string& path) {
    json j;
    j["name"] = q.name;
    j["layer_height"] = q.layer_height;
    j["first_layer_height"] = q.first_layer_height;
    j["wall_count"] = q.wall_count;
    j["top_layers"] = q.top_layers;
    j["bottom_layers"] = q.bottom_layers;
    j["infill_density"] = q.infill_density;
    j["infill_pattern"] = q.infill_pattern;
    j["print_speed"] = q.print_speed;
    j["first_layer_speed"] = q.first_layer_speed;

    std::ofstream out(path);
    if (!out.is_open()) return false;
    out << j.dump(2);
    return true;
}

bool ProfileIO::load_quality(const std::string& path, QualityPreset& q) {
    std::ifstream in(path);
    if (!in.is_open()) return false;
    json j;
    try { j = json::parse(in); } catch (...) { return false; }

    if (j.contains("name")) q.name = j["name"];
    if (j.contains("layer_height")) q.layer_height = j["layer_height"];
    if (j.contains("first_layer_height")) q.first_layer_height = j["first_layer_height"];
    if (j.contains("wall_count")) q.wall_count = j["wall_count"];
    if (j.contains("top_layers")) q.top_layers = j["top_layers"];
    if (j.contains("bottom_layers")) q.bottom_layers = j["bottom_layers"];
    if (j.contains("infill_density")) q.infill_density = j["infill_density"];
    if (j.contains("infill_pattern")) q.infill_pattern = j["infill_pattern"];
    if (j.contains("print_speed")) q.print_speed = j["print_speed"];
    if (j.contains("first_layer_speed")) q.first_layer_speed = j["first_layer_speed"];

    return true;
}

} // namespace pxl
