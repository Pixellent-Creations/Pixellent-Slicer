#include "OBJReader.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>

namespace pxl {

bool OBJReader::read(const std::string& filepath, TriangleMesh& mesh) {
    std::ifstream file(filepath);
    if (!file.is_open()) return false;

    mesh.clear();

    std::vector<Vec3f> vertices;
    std::vector<TriangleIndices> faces;

    std::string line;
    while (std::getline(file, line)) {
        // Remove leading whitespace
        size_t start = line.find_first_not_of(" \t");
        if (start == std::string::npos) continue;
        line = line.substr(start);

        if (line.empty() || line[0] == '#') continue;

        std::istringstream iss(line);
        std::string keyword;
        iss >> keyword;

        if (keyword == "v") {
            float x, y, z;
            if (iss >> x >> y >> z) {
                vertices.push_back(Vec3f(x, y, z));
            }
        } else if (keyword == "f") {
            // Parse face - handle f v, f v/vt, f v/vt/vn, f v//vn
            std::vector<uint32_t> face_verts;
            std::string token;
            while (iss >> token) {
                // Extract vertex index (before first '/')
                size_t slash = token.find('/');
                std::string idx_str = (slash != std::string::npos) ? token.substr(0, slash) : token;
                try {
                    int idx = std::stoi(idx_str);
                    // OBJ indices are 1-based, can be negative (relative)
                    if (idx < 0) {
                        idx = static_cast<int>(vertices.size()) + idx + 1;
                    }
                    if (idx > 0) {
                        face_verts.push_back(static_cast<uint32_t>(idx - 1));
                    }
                } catch (...) {
                    continue;
                }
            }

            // Triangulate faces with more than 3 vertices (fan triangulation)
            for (size_t i = 2; i < face_verts.size(); ++i) {
                TriangleIndices tri;
                tri.v[0] = face_verts[0];
                tri.v[1] = face_verts[i - 1];
                tri.v[2] = face_verts[i];

                // Validate indices
                if (tri.v[0] < vertices.size() &&
                    tri.v[1] < vertices.size() &&
                    tri.v[2] < vertices.size()) {
                    faces.push_back(tri);
                }
            }
        }
    }

    if (vertices.empty() || faces.empty()) return false;

    mesh.vertices = std::move(vertices);
    mesh.faces = std::move(faces);
    mesh.compute_face_normals();
    mesh.compute_vertex_normals();

    return true;
}

// Minimal 3MF reader - reads the 3D model XML from a zip-like structure
// Full 3MF support requires a ZIP library; this reads uncompressed 3MF-like XML
bool ThreeMFReader::read(const std::string& filepath, TriangleMesh& mesh) {
    // 3MF is a ZIP containing XML files - full support requires libzip/miniz
    // For now, provide a stub that returns false so the architecture is in place
    // TODO: Integrate miniz for proper 3MF ZIP extraction
    (void)filepath;
    (void)mesh;
    return false;
}

} // namespace pxl
