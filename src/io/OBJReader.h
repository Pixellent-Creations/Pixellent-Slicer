#pragma once

#include "../core/Types.h"
#include "../core/Mesh.h"
#include <vector>
#include <string>

namespace pxl {

class OBJReader {
public:
    static bool read(const std::string& filepath, TriangleMesh& mesh);
};

class ThreeMFReader {
public:
    static bool read(const std::string& filepath, TriangleMesh& mesh);
};

} // namespace pxl
