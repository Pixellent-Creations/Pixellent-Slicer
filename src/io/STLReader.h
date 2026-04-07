#pragma once

#include "../core/Mesh.h"
#include <string>

namespace pxl {

class STLReader {
public:
    static bool read(const std::string& path, TriangleMesh& mesh);

private:
    static bool is_binary(const std::string& path);
    static bool parse_binary(const std::string& path, TriangleMesh& mesh);
    static bool parse_ascii(const std::string& path, TriangleMesh& mesh);
};

} // namespace pxl
