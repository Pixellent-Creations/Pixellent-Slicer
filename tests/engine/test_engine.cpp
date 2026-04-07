#include <gtest/gtest.h>
#include "engine/Contour.h"
#include "engine/PerimeterGenerator.h"
#include "engine/InfillGenerator.h"
#include "engine/SliceEngine.h"
#include "engine/SolidLayerDetector.h"
#include "engine/SeamPlacer.h"
#include "engine/BridgeDetector.h"
#include "engine/AdaptiveLayerHeight.h"
#include "engine/SpecialModes.h"
#include "core/Settings.h"
#include "core/Mesh.h"

using namespace pxl;

// Helper: create a simple 10x10x10 cube mesh
static TriangleMesh make_test_cube(float size = 10.0f) {
    TriangleMesh mesh;
    float s = size / 2.0f;

    mesh.vertices = {
        Vec3f(-s, -s, -s), Vec3f( s, -s, -s), Vec3f( s,  s, -s), Vec3f(-s,  s, -s),
        Vec3f(-s, -s,  s), Vec3f( s, -s,  s), Vec3f( s,  s,  s), Vec3f(-s,  s,  s)
    };

    mesh.faces = {
        {{0, 1, 2}}, {{0, 2, 3}}, // bottom
        {{4, 6, 5}}, {{4, 7, 6}}, // top
        {{0, 5, 1}}, {{0, 4, 5}}, // front
        {{2, 7, 3}}, {{2, 6, 7}}, // back
        {{0, 3, 7}}, {{0, 7, 4}}, // left
        {{1, 5, 6}}, {{1, 6, 2}}, // right
    };

    mesh.compute_face_normals();
    return mesh;
}

// ----- Contour Tests -----

TEST(ContourTest, ExtractSinglePlane) {
    auto mesh = make_test_cube();
    mesh.place_on_bed();

    auto contours = ContourExtractor::extract(mesh, 5.0);
    EXPECT_FALSE(contours.empty());
    EXPECT_GT(contours[0].contour.size(), 2u);
}

TEST(ContourTest, ExtractAllLayers) {
    auto mesh = make_test_cube();
    mesh.place_on_bed();

    std::vector<double> heights = {1.0, 3.0, 5.0, 7.0, 9.0};
    auto all = ContourExtractor::extract_all_layers(mesh, heights);
    ASSERT_EQ(all.size(), 5u);
    for (const auto& layer : all) {
        EXPECT_FALSE(layer.empty());
    }
}

TEST(ContourTest, NoIntersection) {
    auto mesh = make_test_cube();
    mesh.place_on_bed();
    // Slice above the object
    auto contours = ContourExtractor::extract(mesh, 100.0);
    EXPECT_TRUE(contours.empty());
}

// ----- PerimeterGenerator Tests -----

TEST(PerimeterTest, GenerateWalls) {
    auto mesh = make_test_cube();
    mesh.place_on_bed();
    auto contours = ContourExtractor::extract(mesh, 5.0);

    auto settings = SettingsRegistry::instance().create_defaults();
    settings.set(setting::WALL_COUNT, 3);
    PerimeterGenerator gen(settings);

    auto result = gen.generate(contours);
    EXPECT_EQ(result.perimeters.size(), 3u);
    EXPECT_FALSE(result.infill_area.empty());
}

TEST(PerimeterTest, ZeroWalls) {
    auto mesh = make_test_cube();
    mesh.place_on_bed();
    auto contours = ContourExtractor::extract(mesh, 5.0);

    auto settings = SettingsRegistry::instance().create_defaults();
    settings.set(setting::WALL_COUNT, 0);
    PerimeterGenerator gen(settings);

    auto result = gen.generate(contours);
    EXPECT_TRUE(result.perimeters.empty());
    EXPECT_EQ(result.infill_area.size(), contours.size());
}

// ----- InfillGenerator Tests -----

TEST(InfillTest, RectilinearInfill) {
    auto mesh = make_test_cube();
    mesh.place_on_bed();
    auto contours = ContourExtractor::extract(mesh, 5.0);

    auto settings = SettingsRegistry::instance().create_defaults();
    settings.set(setting::INFILL_DENSITY, 20.0);
    settings.set(setting::INFILL_PATTERN, std::string("rectilinear"));
    InfillGenerator gen(settings);

    auto lines = gen.generate(contours, 0);
    EXPECT_FALSE(lines.empty());
}

TEST(InfillTest, GridInfill) {
    auto mesh = make_test_cube();
    mesh.place_on_bed();
    auto contours = ContourExtractor::extract(mesh, 5.0);

    auto settings = SettingsRegistry::instance().create_defaults();
    settings.set(setting::INFILL_DENSITY, 20.0);
    settings.set(setting::INFILL_PATTERN, std::string("grid"));
    InfillGenerator gen(settings);

    auto lines = gen.generate(contours, 0);
    EXPECT_FALSE(lines.empty());
}

TEST(InfillTest, HoneycombInfill) {
    auto mesh = make_test_cube();
    mesh.place_on_bed();
    auto contours = ContourExtractor::extract(mesh, 5.0);

    auto settings = SettingsRegistry::instance().create_defaults();
    settings.set(setting::INFILL_DENSITY, 20.0);
    settings.set(setting::INFILL_PATTERN, std::string("honeycomb"));
    InfillGenerator gen(settings);

    auto lines = gen.generate(contours, 0);
    EXPECT_FALSE(lines.empty());
}

TEST(InfillTest, GyroidInfill) {
    auto mesh = make_test_cube();
    mesh.place_on_bed();
    auto contours = ContourExtractor::extract(mesh, 5.0);

    auto settings = SettingsRegistry::instance().create_defaults();
    settings.set(setting::INFILL_DENSITY, 20.0);
    settings.set(setting::INFILL_PATTERN, std::string("gyroid"));
    InfillGenerator gen(settings);

    auto lines = gen.generate(contours, 0);
    EXPECT_FALSE(lines.empty());
}

TEST(InfillTest, ZeroDensity) {
    auto mesh = make_test_cube();
    mesh.place_on_bed();
    auto contours = ContourExtractor::extract(mesh, 5.0);

    auto settings = SettingsRegistry::instance().create_defaults();
    settings.set(setting::INFILL_DENSITY, 0.0);
    InfillGenerator gen(settings);

    auto lines = gen.generate(contours, 0);
    EXPECT_TRUE(lines.empty());
}

// ----- SolidLayerDetector Tests -----

TEST(SolidLayerTest, DetectsTopBottom) {
    auto mesh = make_test_cube();
    mesh.place_on_bed();

    std::vector<double> heights = {1.0, 3.0, 5.0, 7.0, 9.0};
    auto all_contours = ContourExtractor::extract_all_layers(mesh, heights);

    SolidLayerDetector detector(2, 2);
    auto surfaces = detector.detect(all_contours, all_contours);

    ASSERT_EQ(surfaces.size(), 5u);
    // First layer should have bottom solid
    EXPECT_FALSE(surfaces[0].bottom_solid.empty());
    // Last layer should have top solid
    EXPECT_FALSE(surfaces[4].top_solid.empty());
}

// ----- SeamPlacer Tests -----

TEST(SeamPlacerTest, NearestSeam) {
    SeamPlacer placer("nearest");
    Polygon poly = {Point(0, 0), Point(scale_(10), 0),
                    Point(scale_(10), scale_(10)), Point(0, scale_(10))};
    Vec2d pos(9.0, 0.0);
    size_t idx = placer.choose_seam_index(poly, pos, 0);
    EXPECT_EQ(idx, 1u); // Closest to (10,0)
}

TEST(SeamPlacerTest, RearSeam) {
    SeamPlacer placer("rear");
    Polygon poly = {Point(0, 0), Point(scale_(10), 0),
                    Point(scale_(10), scale_(10)), Point(0, scale_(10))};
    size_t idx = placer.choose_seam_index(poly, Vec2d(0, 0), 0);
    // Should pick the point with highest Y
    EXPECT_TRUE(idx == 2 || idx == 3);
}

TEST(SeamPlacerTest, ReorderPolygon) {
    Polygon poly = {Point(0, 0), Point(1, 0), Point(2, 0), Point(3, 0)};
    auto reordered = SeamPlacer::reorder_polygon(poly, 2);
    ASSERT_EQ(reordered.size(), 4u);
    EXPECT_EQ(reordered[0], Point(2, 0));
    EXPECT_EQ(reordered[1], Point(3, 0));
    EXPECT_EQ(reordered[2], Point(0, 0));
    EXPECT_EQ(reordered[3], Point(1, 0));
}

// ----- AdaptiveLayerHeight Tests -----

TEST(AdaptiveLayerTest, BasicComputation) {
    auto mesh = make_test_cube();
    mesh.place_on_bed();

    AdaptiveLayerHeight adaptive(0.1, 0.3, 1.0);
    auto layers = adaptive.compute(mesh);
    EXPECT_FALSE(layers.empty());

    // All heights should be within bounds
    for (const auto& layer : layers) {
        EXPECT_GE(layer.height, 0.05); // Allow some tolerance
        EXPECT_LE(layer.height, 0.35);
    }
}

// ----- FuzzySkin Tests -----

TEST(FuzzySkinTest, Applied) {
    auto settings = SettingsRegistry::instance().create_defaults();
    settings.set(setting::ENABLE_FUZZY_SKIN, true);
    settings.set(setting::FUZZY_SKIN_THICKNESS, 0.3);
    settings.set(setting::FUZZY_SKIN_POINT_DIST, 0.8);

    FuzzySkin fuzzy(settings);
    EXPECT_TRUE(fuzzy.enabled());

    Polygon poly = {Point(0, 0), Point(scale_(10), 0),
                    Point(scale_(10), scale_(10)), Point(0, scale_(10))};
    auto result = fuzzy.apply(poly);
    // Fuzzy skin adds intermediate points
    EXPECT_GE(result.size(), poly.size());
}

TEST(FuzzySkinTest, Disabled) {
    auto settings = SettingsRegistry::instance().create_defaults();
    settings.set(setting::ENABLE_FUZZY_SKIN, false);

    FuzzySkin fuzzy(settings);
    EXPECT_FALSE(fuzzy.enabled());

    Polygon poly = {Point(0, 0), Point(scale_(10), 0), Point(scale_(10), scale_(10))};
    auto result = fuzzy.apply(poly);
    EXPECT_EQ(result.size(), poly.size());
}

// ----- SliceEngine Integration Test -----

TEST(SliceEngineTest, SliceCube) {
    auto mesh = make_test_cube();
    mesh.place_on_bed();

    auto settings = SettingsRegistry::instance().create_defaults();
    settings.set(setting::LAYER_HEIGHT, 2.0);
    settings.set(setting::INFILL_DENSITY, 20.0);

    PrinterProfile printer;
    SliceEngine engine(settings, printer);
    auto result = engine.slice(mesh);

    EXPECT_GT(result.layers.size(), 0u);

    // Interior layers should have contours (top/bottom edge layers may not)
    bool has_contour_layer = false;
    for (size_t i = 0; i < result.layers.size(); ++i) {
        if (!result.layers[i].contours.empty()) {
            has_contour_layer = true;
        }
    }
    EXPECT_TRUE(has_contour_layer);
}

TEST(SliceEngineTest, EmptyMesh) {
    TriangleMesh mesh;
    auto settings = SettingsRegistry::instance().create_defaults();
    PrinterProfile printer;

    SliceEngine engine(settings, printer);
    auto result = engine.slice(mesh);

    EXPECT_TRUE(result.layers.empty());
}
