#include <gtest/gtest.h>
#include "core/Types.h"

TEST(TypesTest, BoundingBoxMergePoint) {
    pxl::BoundingBox3d bb;
    bb.merge(pxl::Vec3d(1.0, 2.0, 3.0));
    bb.merge(pxl::Vec3d(-1.0, -2.0, -3.0));

    EXPECT_TRUE(bb.valid());
    EXPECT_DOUBLE_EQ(bb.min_pt.x(), -1.0);
    EXPECT_DOUBLE_EQ(bb.min_pt.y(), -2.0);
    EXPECT_DOUBLE_EQ(bb.min_pt.z(), -3.0);
    EXPECT_DOUBLE_EQ(bb.max_pt.x(), 1.0);
    EXPECT_DOUBLE_EQ(bb.max_pt.y(), 2.0);
    EXPECT_DOUBLE_EQ(bb.max_pt.z(), 3.0);
}

TEST(TypesTest, BoundingBoxCenter) {
    pxl::BoundingBox3d bb;
    bb.merge(pxl::Vec3d(0, 0, 0));
    bb.merge(pxl::Vec3d(10, 20, 30));

    auto center = bb.center();
    EXPECT_DOUBLE_EQ(center.x(), 5.0);
    EXPECT_DOUBLE_EQ(center.y(), 10.0);
    EXPECT_DOUBLE_EQ(center.z(), 15.0);
}

TEST(TypesTest, BoundingBoxSize) {
    pxl::BoundingBox3d bb;
    bb.merge(pxl::Vec3d(2, 3, 4));
    bb.merge(pxl::Vec3d(12, 8, 14));

    auto size = bb.size();
    EXPECT_DOUBLE_EQ(size.x(), 10.0);
    EXPECT_DOUBLE_EQ(size.y(), 5.0);
    EXPECT_DOUBLE_EQ(size.z(), 10.0);
}

TEST(TypesTest, ScaleUnscale) {
    double val = 12.345;
    pxl::coord_t scaled = pxl::scale_(val);
    double unscaled = pxl::unscale_(scaled);
    EXPECT_NEAR(unscaled, val, 1e-6);
}

TEST(TypesTest, ExtrusionRoleName) {
    EXPECT_STREQ(pxl::extrusion_role_name(pxl::ExtrusionRole::Perimeter), "Perimeter");
    EXPECT_STREQ(pxl::extrusion_role_name(pxl::ExtrusionRole::Infill), "Infill");
    EXPECT_STREQ(pxl::extrusion_role_name(pxl::ExtrusionRole::Travel), "Travel");
}
