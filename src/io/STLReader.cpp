#include "STLReader.h"
#include <fstream>
#include <sstream>
#include <cstdint>
#include <algorithm>
#include <cctype>

namespace pxl {

bool STLReader::read(const std::string& path, TriangleMesh& mesh) {
    mesh.clear();

    if (is_binary(path)) {
        if (!parse_binary(path, mesh)) return false;
    } else {
        if (!parse_ascii(path, mesh)) return false;
    }

    mesh.compute_face_normals();
    mesh.compute_vertex_normals();
    return !mesh.empty();
}

bool STLReader::is_binary(const std::string& path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file.is_open()) return false;

    auto file_size = static_cast<size_t>(file.tellg());
    if (file_size < 84) return false;

    file.seekg(80);
    uint32_t tri_count = 0;
    file.read(reinterpret_cast<char*>(&tri_count), 4);

    size_t expected = 84 + static_cast<size_t>(tri_count) * 50;
    return file_size == expected;
}

bool STLReader::parse_binary(const std::string& path, TriangleMesh& mesh) {
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) return false;

    // Skip 80-byte header
    file.seekg(80);

    uint32_t tri_count = 0;
    file.read(reinterpret_cast<char*>(&tri_count), 4);

    mesh.vertices.reserve(tri_count * 3);
    mesh.faces.reserve(tri_count);

    for (uint32_t i = 0; i < tri_count; ++i) {
        // Read normal (12 bytes) - stored but we recompute later
        float normal[3];
        file.read(reinterpret_cast<char*>(normal), 12);

        // Read 3 vertices (36 bytes)
        float verts[9];
        file.read(reinterpret_cast<char*>(verts), 36);

        uint32_t base = static_cast<uint32_t>(mesh.vertices.size());
        mesh.vertices.push_back(Vec3f(verts[0], verts[1], verts[2]));
        mesh.vertices.push_back(Vec3f(verts[3], verts[4], verts[5]));
        mesh.vertices.push_back(Vec3f(verts[6], verts[7], verts[8]));

        TriangleIndices f;
        f.v[0] = base;
        f.v[1] = base + 1;
        f.v[2] = base + 2;
        mesh.faces.push_back(f);

        // Skip attribute byte count (2 bytes)
        uint16_t attr;
        file.read(reinterpret_cast<char*>(&attr), 2);

        if (file.fail()) return false;
    }

    return true;
}

bool STLReader::parse_ascii(const std::string& path, TriangleMesh& mesh) {
    std::ifstream file(path);
    if (!file.is_open()) return false;

    std::string line;
    Vec3f verts[3];
    int vert_idx = 0;

    while (std::getline(file, line)) {
        // Trim leading whitespace
        size_t start = line.find_first_not_of(" \t\r\n");
        if (start == std::string::npos) continue;
        line = line.substr(start);

        // Convert to lowercase for keyword comparison
        std::string lower_line = line;
        std::transform(lower_line.begin(), lower_line.end(), lower_line.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

        if (lower_line.rfind("facet normal", 0) == 0) {
            vert_idx = 0;
        } else if (lower_line.rfind("vertex", 0) == 0) {
            std::istringstream iss(line.substr(6));
            float x, y, z;
            if (iss >> x >> y >> z) {
                if (vert_idx < 3) {
                    verts[vert_idx] = Vec3f(x, y, z);
                    vert_idx++;
                }
            }
        } else if (lower_line.rfind("endfacet", 0) == 0) {
            if (vert_idx == 3) {
                uint32_t base = static_cast<uint32_t>(mesh.vertices.size());
                mesh.vertices.push_back(verts[0]);
                mesh.vertices.push_back(verts[1]);
                mesh.vertices.push_back(verts[2]);

                TriangleIndices f;
                f.v[0] = base;
                f.v[1] = base + 1;
                f.v[2] = base + 2;
                mesh.faces.push_back(f);
            }
            vert_idx = 0;
        }
    }

    return true;
}

} // namespace pxl
