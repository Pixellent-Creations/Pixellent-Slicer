#include "Model.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <cstdint>

static bool isBinarySTL(std::ifstream& in) {
    // look at file size and header
    in.seekg(0, std::ios::end);
    std::streampos fileSize = in.tellg();
    if (fileSize < 84) return false;
    in.seekg(0);
    char header[80];
    in.read(header, 80);
    uint32_t triCount;
    in.read(reinterpret_cast<char*>(&triCount), sizeof(triCount));
    std::streampos expected = 84 + static_cast<std::streampos>(triCount) * 50;
    return fileSize == expected;
}

bool Model::loadFromSTL(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;

    triangles.clear();

    if (isBinarySTL(in)) {
        in.seekg(0);
        return parseBinary(in);
    } else {
        in.clear();
        in.seekg(0);
        return parseAscii(in);
    }
}

bool Model::parseAscii(std::istream& in) {
    std::string line;
    Triangle tri;
    while (std::getline(in, line)) {
        std::istringstream iss(line);
        std::string word;
        if (!(iss >> word)) continue;
        if (word == "vertex") {
            double x, y, z;
            iss >> x >> y >> z;
            if (tri.v1 == std::array<double,3>{0,0,0}) tri.v1 = {x,y,z};
            else if (tri.v2 == std::array<double,3>{0,0,0}) tri.v2 = {x,y,z};
            else tri.v3 = {x,y,z};
        } else if (word == "endloop") {
            triangles.push_back(tri);
            tri = Triangle{};
        }
    }
    return true;
}

bool Model::parseBinary(std::istream& in) {
    // header already read maybe; reposition to start then skip 80
    char header[80];
    in.read(header, 80);
    uint32_t triCount;
    in.read(reinterpret_cast<char*>(&triCount), sizeof(triCount));

    for (uint32_t i = 0; i < triCount; ++i) {
        float normal[3];
        float v[9];
        unsigned short attr;
        in.read(reinterpret_cast<char*>(normal), 12);
        in.read(reinterpret_cast<char*>(v), 36);
        in.read(reinterpret_cast<char*>(&attr), 2);
        Triangle t;
        t.v1 = {v[0], v[1], v[2]};
        t.v2 = {v[3], v[4], v[5]};
        t.v3 = {v[6], v[7], v[8]};
        triangles.push_back(t);
    }
    return true;
}
