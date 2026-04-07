#include <gtest/gtest.h>
#include "gcode/GCodeBuilder.h"
#include "gcode/flavors/MarlinFlavor.h"
#include "toolpath/Toolpath.h"
#include "core/Settings.h"
#include "core/Profile.h"
#include <sstream>

using namespace pxl;

TEST(GCodeFlavorTest, MarlinTemperature) {
    MarlinFlavor flavor;
    EXPECT_EQ(flavor.set_temperature(200, 0, false), "M104 S200");
    EXPECT_EQ(flavor.set_temperature(200, 0, true), "M109 S200");
}

TEST(GCodeFlavorTest, MarlinBedTemp) {
    MarlinFlavor flavor;
    EXPECT_EQ(flavor.set_bed_temperature(60, false), "M140 S60");
    EXPECT_EQ(flavor.set_bed_temperature(60, true), "M190 S60");
}

TEST(GCodeFlavorTest, MarlinFan) {
    MarlinFlavor flavor;
    EXPECT_EQ(flavor.set_fan_speed(100), "M106 S255");
    EXPECT_EQ(flavor.set_fan_speed(50), "M106 S127");
    EXPECT_EQ(flavor.fan_off(), "M107");
}

TEST(GCodeFlavorTest, MarlinPositioning) {
    MarlinFlavor flavor;
    EXPECT_EQ(flavor.set_absolute_positioning(), "G90");
    EXPECT_EQ(flavor.set_relative_extrusion(), "M83");
    EXPECT_EQ(flavor.reset_extruder(), "G92 E0");
    EXPECT_EQ(flavor.set_units_mm(), "G21");
}

TEST(GCodeFlavorTest, KlipperLinearAdvance) {
    KlipperFlavor flavor;
    EXPECT_TRUE(flavor.linear_advance(0.05).find("SET_PRESSURE_ADVANCE") != std::string::npos);
}

TEST(GCodeFlavorTest, CreateFlavor) {
    auto marlin = GCodeBuilder::create_flavor("marlin");
    EXPECT_EQ(marlin->name(), "marlin");

    auto klipper = GCodeBuilder::create_flavor("klipper");
    EXPECT_EQ(klipper->name(), "klipper");

    auto reprap = GCodeBuilder::create_flavor("reprap");
    EXPECT_EQ(reprap->name(), "reprap");

    auto smoothie = GCodeBuilder::create_flavor("smoothieware");
    EXPECT_EQ(smoothie->name(), "smoothieware");
}

TEST(GCodeBuilderTest, GenerateEmptyToolpaths) {
    auto settings = SettingsRegistry::instance().create_defaults();
    PrinterProfile printer;
    MaterialProfile material;

    auto flavor = GCodeBuilder::create_flavor("marlin");
    GCodeBuilder builder(std::move(flavor), settings, printer, material);

    std::vector<LayerToolpath> toolpaths;
    std::ostringstream out;
    builder.generate(toolpaths, out);

    std::string gcode = out.str();
    // Should still have start/end gcode
    EXPECT_TRUE(gcode.find("G21") != std::string::npos);    // Set units mm
    EXPECT_TRUE(gcode.find("G90") != std::string::npos);    // Absolute positioning
    EXPECT_TRUE(gcode.find("M83") != std::string::npos);    // Relative extrusion
    EXPECT_TRUE(gcode.find("G92 E0") != std::string::npos); // Reset extruder
}

TEST(GCodeBuilderTest, GenerateWithExtrusion) {
    auto settings = SettingsRegistry::instance().create_defaults();
    PrinterProfile printer;
    MaterialProfile material;

    auto flavor = GCodeBuilder::create_flavor("marlin");
    GCodeBuilder builder(std::move(flavor), settings, printer, material);

    LayerToolpath ltp;
    ltp.z = 0.2;
    ltp.layer_height = 0.2;

    ExtrusionPath path;
    path.role = ExtrusionRole::ExternalPerimeter;
    path.width = 0.45;
    path.height = 0.2;
    path.speed = 60.0;

    ExtrusionPoint p1, p2, p3, p4;
    p1.position = Vec2d(0, 0); p1.width = 0.45; p1.height = 0.2;
    p1.speed = 60.0; p1.role = ExtrusionRole::ExternalPerimeter;
    p2 = p1; p2.position = Vec2d(10, 0);
    p3 = p1; p3.position = Vec2d(10, 10);
    p4 = p1; p4.position = Vec2d(0, 10);

    path.points = {p1, p2, p3, p4, p1};
    ltp.moves.push_back(path);

    std::ostringstream out;
    builder.generate({ltp}, out);

    std::string gcode = out.str();
    EXPECT_TRUE(gcode.find("G1 X") != std::string::npos);
    EXPECT_TRUE(gcode.find("E") != std::string::npos);
    EXPECT_TRUE(gcode.find(";LAYER:0") != std::string::npos);
}
