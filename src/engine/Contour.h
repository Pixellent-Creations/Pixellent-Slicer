#pragma once

#include "../core/Types.h"
#include "../core/Mesh.h"
#include <vector>

namespace pxl {

class ContourExtractor {
public:
    static ExPolygons extract(const TriangleMesh& mesh, double z);
    static std::vector<ExPolygons> extract_all_layers(
        const TriangleMesh& mesh,
        const std::vector<double>& z_heights);

private:
    struct Segment { Vec2d a, b; };

    static std::vector<Segment> intersect_plane(const TriangleMesh& mesh, double z);
    static Polygons chain_segments(std::vector<Segment>& segments);
    static ExPolygons classify_polygons(const Polygons& polys);
    static double polygon_area_signed(const Polygon& poly);
};

} // namespace pxl
