#pragma once

#include "../core/Settings.h"
#include "../core/Profile.h"
#include "GCodeFlavor.h"
#include "../toolpath/Toolpath.h"
#include "../toolpath/ExtrusionCalculator.h"
#include <vector>
#include <ostream>
#include <string>
#include <memory>

namespace pxl {

class GCodeBuilder {
public:
    GCodeBuilder(std::unique_ptr<GCodeFlavor> flavor,
                 const Settings& settings,
                 const PrinterProfile& printer,
                 const MaterialProfile& material);

    void generate(const std::vector<LayerToolpath>& toolpaths, std::ostream& out);

    static std::unique_ptr<GCodeFlavor> create_flavor(const std::string& name);

private:
    void emit_start_gcode(std::ostream& out);
    void emit_end_gcode(std::ostream& out);
    void emit_layer(const LayerToolpath& layer, int layer_index, std::ostream& out);
    void emit_extrusion(const ExtrusionPath& path, std::ostream& out);
    void emit_travel(const TravelMove& travel, double z, std::ostream& out);
    void emit_retract(std::ostream& out);
    void emit_unretract(std::ostream& out);
    void emit_line(std::ostream& out, const std::string& line);

    std::string substitute_variables(const std::string& template_str) const;

    std::unique_ptr<GCodeFlavor> flavor_;
    Settings settings_;
    PrinterProfile printer_;
    MaterialProfile material_;
    ExtrusionCalculator extrusion_calc_;

    double current_e_ = 0.0;
    Vec2d current_xy_{0, 0};
    double current_z_ = 0.0;
    double current_f_ = 0.0;
    bool retracted_ = false;
};

} // namespace pxl
