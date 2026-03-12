#pragma once

#include <vector>
#include <array>
#include <string>

struct Triangle {
    std::array<double,3> v1;
    std::array<double,3> v2;
    std::array<double,3> v3;
};

class Model {
public:
    bool loadFromSTL(const std::string& path);
    const std::vector<Triangle>& getTriangles() const { return triangles; }
private:
    std::vector<Triangle> triangles;
    bool parseAscii(std::istream& in);
    bool parseBinary(std::istream& in);
};
