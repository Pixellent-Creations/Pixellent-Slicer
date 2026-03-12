#pragma once

#include "Model.h"
#include <vector>
#include <array>

using Polygon = std::vector<std::array<double,2>>; // x,y loop

struct SliceResult {
    double startZ;
    // each layer may contain multiple closed polygons (loops)
    std::vector<std::vector<Polygon>> layers;
};

class Slicer {
public:
    Slicer(const Model& model, double layerHeight);
    SliceResult slice() const;
private:
    const Model& model;
    double layerHeight;
};
