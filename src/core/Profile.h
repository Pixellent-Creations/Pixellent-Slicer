#pragma once

#include <string>
#include <vector>

namespace pxl {

class Settings; // Forward declaration

struct PrinterProfile {
    std::string name;
    std::string manufacturer;
    std::string printer_type = "fdm"; // "fdm", "sla", "sls"

    // Build volume
    double bed_width = 220.0;
    double bed_depth = 220.0;
    double bed_height = 250.0;
    bool heated_bed = true;
    bool enclosed_chamber = false;

    // Extruder
    int extruder_count = 1;
    std::vector<double> nozzle_diameters = {0.4};

    // Firmware
    std::string gcode_flavor = "marlin";

    // G-code templates
    std::string start_gcode = "G28 ; Home all axes\nG92 E0 ; Reset extruder\nG1 Z5 F3000 ; Lift nozzle\n";
    std::string end_gcode = "G91\nG1 E-2 F2700\nG1 Z10 F3000\nG90\nG28 X Y\nM104 S0\nM140 S0\nM84\n";
    std::string before_layer_gcode;
    std::string toolchange_gcode;

    // Machine limits
    double max_feedrate_x = 500.0;
    double max_feedrate_y = 500.0;
    double max_feedrate_z = 10.0;
    double max_feedrate_e = 120.0;
    double max_accel_x = 9000.0;
    double max_accel_y = 9000.0;
    double max_accel_z = 500.0;
    double max_accel_e = 10000.0;
    double max_jerk_x = 10.0;
    double max_jerk_y = 10.0;
    double max_jerk_z = 0.2;
    double max_jerk_e = 5.0;
};

struct MaterialProfile {
    std::string name;
    std::string type = "PLA"; // PLA, ABS, PETG, TPU, Nylon, etc.
    double diameter = 1.75;
    double density = 1.24; // g/cm^3
    double cost_per_kg = 25.0;
    double print_temp = 200.0;
    double print_temp_first_layer = 205.0;
    double bed_temp = 60.0;
    double bed_temp_first_layer = 65.0;
    double fan_speed = 100.0;
    double fan_speed_first_layers = 0.0;
    int fan_disable_first_layers = 1;
    double retract_distance = 5.0;
    double retract_speed = 45.0;
    double max_volumetric_speed = 15.0;
    double linear_advance_k = 0.0;
};

struct QualityPreset {
    std::string name;
    double layer_height = 0.2;
    double first_layer_height = 0.3;
    int wall_count = 3;
    int top_layers = 4;
    int bottom_layers = 4;
    double infill_density = 20.0;
    std::string infill_pattern = "grid";
    double print_speed = 60.0;
    double first_layer_speed = 20.0;
};

} // namespace pxl
