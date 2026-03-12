#pragma once

#include "Slicer.h"
#include <string>

class GCodeGenerator {
public:
    static bool writeGCode(const std::string& path, const std::vector<Polygon>& layers);
};
