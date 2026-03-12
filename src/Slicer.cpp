#include "Slicer.h"
#include <algorithm>

Slicer::Slicer(const Model& model, double layerHeight)
    : model(model), layerHeight(layerHeight) {}

std::vector<Polygon> Slicer::slice() const {
    std::vector<Polygon> layers;
    // find max Z
    double maxZ = 0.0;
    for (auto& tri : model.getTriangles()) {
        maxZ = std::max({maxZ, tri.v1[2], tri.v2[2], tri.v3[2]});
    }
    int count = static_cast<int>(maxZ / layerHeight) + 1;
    layers.resize(count);
    // Dummy: just fill with a triangle intersection roughly
    for (int i = 0; i < count; ++i) {
        double z = i * layerHeight;
        // Implementation of true cross section omitted for brevity.
        // Here we just add a single point to each layer as placeholder.
        layers[i].push_back({0.0, 0.0});
    }
    return layers;
}
