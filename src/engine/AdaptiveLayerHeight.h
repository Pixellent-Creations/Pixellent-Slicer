#pragma once

#include "../core/Types.h"
#include "../core/Mesh.h"
#include <vector>

namespace pxl {

struct AdaptiveLayer {
    double z;
    double height;
};

class AdaptiveLayerHeight {
public:
    AdaptiveLayerHeight(double min_height, double max_height, double quality_factor);

    std::vector<AdaptiveLayer> compute(const TriangleMesh& mesh) const;

private:
    double min_height_;
    double max_height_;
    double quality_factor_;

    double curvature_at_z(const TriangleMesh& mesh, double z) const;
};

} // namespace pxl
