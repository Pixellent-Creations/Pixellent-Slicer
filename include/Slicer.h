#pragma once

#include "Model.h"
#include <vector>
#include <array>

using Polygon = std::vector<std::array<double,2>>; // x,y loop

class Slicer {
public:
    Slicer(const Model& model, double layerHeight);
    std::vector<Polygon> slice() const;
private:
    const Model& model;
    double layerHeight;
};
