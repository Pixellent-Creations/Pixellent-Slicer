#pragma once

#include "Slicer.h"
#include <string>

class GCodeGenerator {
public:
    // layers: each layer contains zero or more polygons
    // layerHeight is used to compute Z position of each layer; startZ defaults to 0.
    static bool writeGCode(const std::string& path,
                           const std::vector<std::vector<Polygon>>& layers,
                           double layerHeight,
                           double startZ = 0.0);
};
