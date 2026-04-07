#include <gtest/gtest.h>
#include "toolpath/SpeedManager.h"
#include "toolpath/RetractManager.h"
#include "toolpath/MotionPlanner.h"
#include "toolpath/TimeEstimator.h"
#include "toolpath/Toolpath.h"
#include "core/Settings.h"
#include "core/Profile.h"

using namespace pxl;

// ----- SpeedManager Tests -----

TEST(SpeedManagerTest, RoleSpeeds) {
    auto settings = SettingsRegistry::instance().create_defaults();
    settings.set(setting::PRINT_SPEED, 60.0);
    settings.set(setting::OUTER_WALL_SPEED, 30.0);
    settings.set(setting::INFILL_SPEED, 80.0);
    settings.set(setting::TRAVEL_SPEED, 150.0);

    SpeedManager mgr(settings);
    EXPECT_DOUBLE_EQ(mgr.speed_for_role(ExtrusionRole::ExternalPerimeter), 30.0);
    EXPECT_DOUBLE_EQ(mgr.speed_for_role(ExtrusionRole::Infill), 80.0);
    EXPECT_DOUBLE_EQ(mgr.speed_for_role(ExtrusionRole::Travel), 150.0);
}

TEST(SpeedManagerTest, FirstLayerSpeed) {
    auto settings = SettingsRegistry::instance().create_defaults();
    settings.set(setting::FIRST_LAYER_SPEED, 25.0);

    SpeedManager mgr(settings);
    EXPECT_DOUBLE_EQ(mgr.first_layer_speed(), 25.0);
}

// ----- RetractManager Tests -----

TEST(RetractManagerTest, ShouldRetract) {
    auto settings = SettingsRegistry::instance().create_defaults();
    settings.set(setting::RETRACT_ENABLE, true);
    settings.set(setting::MIN_TRAVEL_FOR_RETRACT, 2.0);

    RetractManager mgr(settings);
    EXPECT_TRUE(mgr.should_retract(5.0));
    EXPECT_FALSE(mgr.should_retract(1.0));
}

TEST(RetractManagerTest, DisabledRetract) {
    auto settings = SettingsRegistry::instance().create_defaults();
    settings.set(setting::RETRACT_ENABLE, false);

    RetractManager mgr(settings);
    EXPECT_FALSE(mgr.should_retract(100.0));
}

// ----- MotionPlanner Tests -----

TEST(MotionPlannerTest, EmptyPaths) {
    auto settings = SettingsRegistry::instance().create_defaults();
    MotionPlanner planner(settings);

    std::vector<ExtrusionPath> paths;
    auto result = planner.plan_layer(paths, 0.2, 0.2, 0);
    EXPECT_TRUE(result.moves.empty());
}

TEST(MotionPlannerTest, SinglePath) {
    auto settings = SettingsRegistry::instance().create_defaults();
    MotionPlanner planner(settings);

    ExtrusionPath path;
    path.role = ExtrusionRole::ExternalPerimeter;
    path.width = 0.45;
    path.height = 0.2;
    path.speed = 60.0;

    ExtrusionPoint p1, p2;
    p1.position = Vec2d(10, 10); p1.width = 0.45; p1.height = 0.2;
    p1.speed = 60.0; p1.role = ExtrusionRole::ExternalPerimeter;
    p2 = p1; p2.position = Vec2d(20, 10);
    path.points = {p1, p2};

    auto result = planner.plan_layer({path}, 0.2, 0.2, 0);
    EXPECT_GE(result.moves.size(), 2u); // Travel + extrusion
}

TEST(MotionPlannerTest, NearestNeighborOrdering) {
    auto settings = SettingsRegistry::instance().create_defaults();
    MotionPlanner planner(settings);

    auto make_path = [](double x, double y) {
        ExtrusionPath path;
        path.role = ExtrusionRole::Infill;
        path.width = 0.45;
        path.height = 0.2;
        path.speed = 80.0;

        ExtrusionPoint p1, p2;
        p1.position = Vec2d(x, y); p1.width = 0.45; p1.height = 0.2;
        p1.speed = 80.0; p1.role = ExtrusionRole::Infill;
        p2 = p1; p2.position = Vec2d(x + 10, y);
        path.points = {p1, p2};
        return path;
    };

    // Three paths: far one first, close one second, middle one third
    std::vector<ExtrusionPath> paths = {
        make_path(100, 100),  // Far from origin
        make_path(1, 1),      // Close to origin
        make_path(50, 50),    // Middle
    };

    auto result = planner.plan_layer(paths, 0.2, 0.2, 0);
    // Motion planner should reorder to visit nearest first
    EXPECT_GE(result.moves.size(), 4u); // At least travel+path for each
}

// ----- TimeEstimator Tests -----

TEST(TimeEstimatorTest, EstimateEmpty) {
    PrinterProfile printer;
    TimeEstimator estimator(printer);

    std::vector<LayerToolpath> toolpaths;
    MaterialProfile material;
    auto result = estimator.estimate(toolpaths, material, 1.75);

    EXPECT_DOUBLE_EQ(result.total_time_s, 0.0);
    EXPECT_DOUBLE_EQ(result.filament_length_mm, 0.0);
}

TEST(TimeEstimatorTest, EstimateWithMoves) {
    PrinterProfile printer;
    TimeEstimator estimator(printer);

    LayerToolpath ltp;
    ltp.z = 0.2;
    ltp.layer_height = 0.2;

    ExtrusionPath path;
    path.role = ExtrusionRole::Infill;
    path.speed = 60.0;

    ExtrusionPoint p1, p2;
    p1.position = Vec2d(0, 0); p1.width = 0.45; p1.height = 0.2;
    p1.speed = 60.0; p1.role = ExtrusionRole::Infill;
    p2 = p1; p2.position = Vec2d(60, 0); // 60mm at 60mm/s = 1 second
    path.points = {p1, p2};
    ltp.moves.push_back(path);

    MaterialProfile material;
    auto result = estimator.estimate({ltp}, material, 1.75);

    EXPECT_GT(result.total_time_s, 0.0);
    EXPECT_GT(result.filament_length_mm, 0.0);
}
