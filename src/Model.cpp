#include "Model.h"
#include <fstream>
#include <sstream>
#include <iostream>

bool Model::loadFromSTL(const std::string& path) {
    std::ifstream in(path);
    if (!in) return false;

    // Very basic ASCII STL parser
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
