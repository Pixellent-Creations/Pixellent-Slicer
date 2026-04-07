#pragma once

#include "../core/Types.h"
#include <vector>

namespace pxl {

enum class SurfaceType {
    Internal,
    BottomSolid,
    TopSolid,
    Bridge,
    InternalSolid
};

struct ClassifiedSurface {
    ExPolygons region;
    SurfaceType type = SurfaceType::Internal;
};

struct LayerSurfaces {
    std::vector<ClassifiedSurface> surfaces;
    ExPolygons top_solid;
    ExPolygons bottom_solid;
    ExPolygons internal_solid;
    ExPolygons bridge;
    ExPolygons sparse_infill;
};

class SolidLayerDetector {
public:
    SolidLayerDetector(int top_layers, int bottom_layers);

    std::vector<LayerSurfaces> detect(
        const std::vector<ExPolygons>& layer_contours,
        const std::vector<ExPolygons>& layer_infill_areas) const;

private:
    int top_layers_;
    int bottom_layers_;

    static ExPolygons polygon_difference(const ExPolygons& subject, const ExPolygons& clip);
    static ExPolygons polygon_intersection(const ExPolygons& subject, const ExPolygons& clip);
    static ExPolygons polygon_union(const ExPolygons& a, const ExPolygons& b);
};

} // namespace pxl
