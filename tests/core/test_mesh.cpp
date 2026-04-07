#include <gtest/gtest.h>
#include "core/Mesh.h"

static pxl::TriangleMesh create_cube_mesh() {
    pxl::TriangleMesh mesh;
    // Simple cube vertices: 8 vertices, 12 triangles
    mesh.vertices = {
        {0, 0, 0}, {10, 0, 0}, {10, 10, 0}, {0, 10, 0},  // bottom
        {0, 0, 10}, {10, 0, 10}, {10, 10, 10}, {0, 10, 10}  // top
    };
    // 12 triangles (2 per face)
    mesh.faces = {
        {{0, 1, 2}}, {{0, 2, 3}},   // bottom
        {{4, 6, 5}}, {{4, 7, 6}},   // top
        {{0, 4, 5}}, {{0, 5, 1}},   // front
        {{2, 6, 7}}, {{2, 7, 3}},   // back
        {{0, 3, 7}}, {{0, 7, 4}},   // left
        {{1, 5, 6}}, {{1, 6, 2}}    // right
    };
    mesh.compute_face_normals();
    mesh.compute_vertex_normals();
    return mesh;
}

TEST(MeshTest, BasicProperties) {
    auto mesh = create_cube_mesh();
    EXPECT_EQ(mesh.face_count(), 12u);
    EXPECT_EQ(mesh.vertex_count(), 8u);
    EXPECT_FALSE(mesh.empty());
}

TEST(MeshTest, BoundingBox) {
    auto mesh = create_cube_mesh();
    auto bb = mesh.bounding_box();
    EXPECT_TRUE(bb.valid());
    EXPECT_NEAR(bb.min_pt.x(), 0.0, 1e-6);
    EXPECT_NEAR(bb.min_pt.y(), 0.0, 1e-6);
    EXPECT_NEAR(bb.min_pt.z(), 0.0, 1e-6);
    EXPECT_NEAR(bb.max_pt.x(), 10.0, 1e-6);
    EXPECT_NEAR(bb.max_pt.y(), 10.0, 1e-6);
    EXPECT_NEAR(bb.max_pt.z(), 10.0, 1e-6);
}

TEST(MeshTest, Volume) {
    auto mesh = create_cube_mesh();
    double vol = mesh.volume();
    EXPECT_NEAR(vol, 1000.0, 1.0); // 10x10x10
}

TEST(MeshTest, SurfaceArea) {
    auto mesh = create_cube_mesh();
    double area = mesh.surface_area();
    EXPECT_NEAR(area, 600.0, 1.0); // 6 faces * 100
}

TEST(MeshTest, PlaceOnBed) {
    auto mesh = create_cube_mesh();
    mesh.translate(pxl::Vec3d(0, 0, 5)); // Lift 5mm above bed
    mesh.place_on_bed();
    auto bb = mesh.bounding_box();
    EXPECT_NEAR(bb.min_pt.z(), 0.0, 1e-6);
}

TEST(MeshTest, CenterAroundOrigin) {
    auto mesh = create_cube_mesh();
    mesh.center_around_origin();
    auto bb = mesh.bounding_box();
    auto center = bb.center();
    EXPECT_NEAR(center.x(), 0.0, 1e-6);
    EXPECT_NEAR(center.y(), 0.0, 1e-6);
    EXPECT_NEAR(center.z(), 0.0, 1e-6);
}

TEST(MeshTest, FaceNormals) {
    auto mesh = create_cube_mesh();
    EXPECT_EQ(mesh.face_normals.size(), 12u);
    // All face normals should be unit length
    for (const auto& n : mesh.face_normals) {
        EXPECT_NEAR(n.norm(), 1.0f, 0.01f);
    }
}

TEST(MeshTest, Merge) {
    auto mesh1 = create_cube_mesh();
    auto mesh2 = create_cube_mesh();
    mesh2.translate(pxl::Vec3d(20, 0, 0));

    mesh1.merge(mesh2);
    EXPECT_EQ(mesh1.face_count(), 24u);
    EXPECT_EQ(mesh1.vertex_count(), 16u);
}

TEST(MeshTest, Clear) {
    auto mesh = create_cube_mesh();
    mesh.clear();
    EXPECT_TRUE(mesh.empty());
    EXPECT_EQ(mesh.face_count(), 0u);
    EXPECT_EQ(mesh.vertex_count(), 0u);
}
