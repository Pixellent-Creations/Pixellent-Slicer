#include <gtest/gtest.h>
#include "core/Settings.h"

TEST(SettingsTest, SetAndGet) {
    pxl::Settings s;
    s.set("test_double", 0.2);
    s.set("test_int", 3);
    s.set("test_bool", true);
    s.set("test_string", std::string("hello"));

    EXPECT_DOUBLE_EQ(s.getDouble("test_double"), 0.2);
    EXPECT_EQ(s.getInt("test_int"), 3);
    EXPECT_TRUE(s.getBool("test_bool"));
    EXPECT_EQ(s.getString("test_string"), "hello");
}

TEST(SettingsTest, HasKey) {
    pxl::Settings s;
    EXPECT_FALSE(s.has("nonexistent"));
    s.set("exists", 42);
    EXPECT_TRUE(s.has("exists"));
}

TEST(SettingsTest, ApplyOverrides) {
    pxl::Settings base;
    base.set("a", 1);
    base.set("b", 2);

    pxl::Settings overrides;
    overrides.set("b", 99);
    overrides.set("c", 3);

    base.apply_overrides(overrides);
    EXPECT_EQ(base.getInt("a"), 1);
    EXPECT_EQ(base.getInt("b"), 99);
    EXPECT_EQ(base.getInt("c"), 3);
}

TEST(SettingsTest, DefaultsFromRegistry) {
    auto defaults = pxl::SettingsRegistry::instance().create_defaults();
    EXPECT_DOUBLE_EQ(defaults.getDouble(pxl::setting::LAYER_HEIGHT), 0.2);
    EXPECT_EQ(defaults.getInt(pxl::setting::WALL_COUNT), 3);
    EXPECT_EQ(defaults.getInt(pxl::setting::TOP_LAYERS), 4);
    EXPECT_EQ(defaults.getInt(pxl::setting::BOTTOM_LAYERS), 4);
    EXPECT_DOUBLE_EQ(defaults.getDouble(pxl::setting::INFILL_DENSITY), 20.0);
    EXPECT_EQ(defaults.getString(pxl::setting::INFILL_PATTERN), "grid");
    EXPECT_DOUBLE_EQ(defaults.getDouble(pxl::setting::NOZZLE_DIAMETER), 0.4);
    EXPECT_DOUBLE_EQ(defaults.getDouble(pxl::setting::FILAMENT_DIAMETER), 1.75);
}

TEST(SettingsTest, JsonRoundTrip) {
    pxl::Settings s;
    s.set("layer_height", 0.15);
    s.set("wall_count", 4);
    s.set("enable_support", true);
    s.set("pattern", std::string("gyroid"));

    std::string json = s.to_json();
    auto loaded = pxl::Settings::from_json(json);

    EXPECT_DOUBLE_EQ(loaded.getDouble("layer_height"), 0.15);
    EXPECT_EQ(loaded.getInt("wall_count"), 4);
    EXPECT_TRUE(loaded.getBool("enable_support"));
    EXPECT_EQ(loaded.getString("pattern"), "gyroid");
}

TEST(SettingsRegistryTest, FindSetting) {
    auto* def = pxl::SettingsRegistry::instance().find(pxl::setting::LAYER_HEIGHT);
    ASSERT_NE(def, nullptr);
    EXPECT_EQ(def->label, "Layer Height");
    EXPECT_EQ(def->category, "Quality");
    EXPECT_EQ(def->unit, "mm");
}

TEST(SettingsRegistryTest, Categories) {
    auto cats = pxl::SettingsRegistry::instance().categories();
    EXPECT_GT(cats.size(), 5u); // Should have at least: Quality, Shell, Infill, Speed, etc.
}
