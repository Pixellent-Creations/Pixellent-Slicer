#include <gtest/gtest.h>
#include "toolpath/ExtrusionCalculator.h"

TEST(ExtrusionCalcTest, EPerMm) {
    // Standard setup: 0.4mm nozzle, 1.75mm filament, 0.2mm layer, 0.45mm width
    pxl::ExtrusionCalculator calc(0.4, 1.75, 0.2, 0.45, 1.0);

    double e = calc.extrusion_for_distance(10.0);
    EXPECT_GT(e, 0.0);
    EXPECT_LT(e, 10.0); // E should be less than XY distance

    // Double the distance should double the E
    double e2 = calc.extrusion_for_distance(20.0);
    EXPECT_NEAR(e2, e * 2.0, 1e-10);
}

TEST(ExtrusionCalcTest, CrossSection) {
    pxl::ExtrusionCalculator calc(0.4, 1.75, 0.2, 0.45, 1.0);
    double area = calc.cross_section_area();
    EXPECT_GT(area, 0.0);
    // Should be approximately 0.2 * 0.45 = 0.09 mm^2 (simplified)
    EXPECT_GT(area, 0.05);
    EXPECT_LT(area, 0.15);
}

TEST(ExtrusionCalcTest, FlowMultiplier) {
    pxl::ExtrusionCalculator calc1(0.4, 1.75, 0.2, 0.45, 1.0);
    pxl::ExtrusionCalculator calc2(0.4, 1.75, 0.2, 0.45, 1.1);

    double e1 = calc1.extrusion_for_distance(10.0);
    double e2 = calc2.extrusion_for_distance(10.0);
    EXPECT_GT(e2, e1); // 10% more flow
    EXPECT_NEAR(e2 / e1, 1.1, 0.01);
}
