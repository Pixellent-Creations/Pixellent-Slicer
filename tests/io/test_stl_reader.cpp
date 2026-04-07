#include <gtest/gtest.h>
#include "io/STLReader.h"
#include <fstream>

// We can test the STL reader with the cube.stl file from examples
TEST(STLReaderTest, LoadCubeSTL) {
    pxl::TriangleMesh mesh;
    // Try to load the example cube
    bool loaded = pxl::STLReader::read("../../examples/cube.stl", mesh);
    if (!loaded) {
        // Try relative to build directory
        loaded = pxl::STLReader::read("../examples/cube.stl", mesh);
    }
    if (!loaded) {
        loaded = pxl::STLReader::read("examples/cube.stl", mesh);
    }

    // Skip test if file not found (CI environments)
    if (!loaded) {
        GTEST_SKIP() << "cube.stl not found - skipping file-based test";
    }

    EXPECT_GT(mesh.face_count(), 0u);
    EXPECT_GT(mesh.vertex_count(), 0u);
    EXPECT_FALSE(mesh.empty());

    auto bb = mesh.bounding_box();
    EXPECT_TRUE(bb.valid());
    EXPECT_GT(bb.size().x(), 0);
    EXPECT_GT(bb.size().y(), 0);
    EXPECT_GT(bb.size().z(), 0);
}

TEST(STLReaderTest, NonExistentFile) {
    pxl::TriangleMesh mesh;
    bool loaded = pxl::STLReader::read("nonexistent_file.stl", mesh);
    EXPECT_FALSE(loaded);
    EXPECT_TRUE(mesh.empty());
}
