#include "Slicer.h"
#include <algorithm>
#include <limits>

Slicer::Slicer(const Model& model, double layerHeight)
    : model(model), layerHeight(layerHeight) {}


// helper: distance squared in 2D
static double dist2(const std::array<double,2>& a, const std::array<double,2>& b) {
    double dx = a[0] - b[0];
    double dy = a[1] - b[1];
    return dx*dx + dy*dy;
}

// attempt to intersect triangle with plane z = level. returns two points in XY if intersects
static bool intersectTriangle(const Triangle& tri, double level,
                              std::array<double,2>& out1,
                              std::array<double,2>& out2) {
    double zs[3] = { tri.v1[2] - level, tri.v2[2] - level, tri.v3[2] - level };
    const auto& pts = tri;
    std::vector<std::array<double,3>> inters;
    for (int i = 0; i < 3; ++i) {
        int j = (i + 1) % 3;
        if ((zs[i] < 0 && zs[j] > 0) || (zs[i] > 0 && zs[j] < 0)) {
            double t = zs[i] / (zs[i] - zs[j]);
            const std::array<double,3>& p1 = (i==0?tri.v1:(i==1?tri.v2:tri.v3));
            const std::array<double,3>& p2 = (j==0?tri.v1:(j==1?tri.v2:tri.v3));
            double x = p1[0] + t*(p2[0]-p1[0]);
            double y = p1[1] + t*(p2[1]-p1[1]);
            inters.push_back({x,y,level});
        } else if (zs[i] == 0) {
            const std::array<double,3>& p = (i==0?tri.v1:(i==1?tri.v2:tri.v3));
            inters.push_back({p[0], p[1], level});
        }
    }
    if (inters.size() >= 2) {
        out1 = {inters[0][0], inters[0][1]};
        out2 = {inters[1][0], inters[1][1]};
        return true;
    }
    return false;
}

SliceResult Slicer::slice() const {
    SliceResult result;
    // find min and max Z
    double minZ = std::numeric_limits<double>::max();
    double maxZ = std::numeric_limits<double>::lowest();
    for (const auto& tri : model.getTriangles()) {
        minZ = std::min({minZ, tri.v1[2], tri.v2[2], tri.v3[2]});
        maxZ = std::max({maxZ, tri.v1[2], tri.v2[2], tri.v3[2]});
    }
    if (minZ > maxZ) {
        result.startZ = 0.0;
        return result;
    }
    result.startZ = minZ;
    int count = static_cast<int>((maxZ - minZ) / layerHeight) + 1;
    result.layers.resize(count);

    for (int i = 0; i < count; ++i) {
        double z = minZ + i * layerHeight;
        // collect intersection segments for this plane
        using Seg = std::pair<std::array<double,2>, std::array<double,2>>;
        std::vector<Seg> segments;
        for (const auto& tri : model.getTriangles()) {
            std::array<double,2> p1, p2;
            if (intersectTriangle(tri, z, p1, p2)) {
                // avoid duplicates (degenerate)
                if (dist2(p1, p2) > 1e-12) {
                    segments.emplace_back(p1, p2);
                }
            }
        }
        // build loops from segments
        while (!segments.empty()) {
            Polygon poly;
            auto seg = segments.back();
            segments.pop_back();
            poly.push_back(seg.first);
            poly.push_back(seg.second);
            bool progress = true;
            while (progress) {
                progress = false;
                for (size_t j = 0; j < segments.size(); ) {
                    auto& s = segments[j];
                    if (dist2(poly.back(), s.first) < 1e-6) {
                        poly.push_back(s.second);
                        segments.erase(segments.begin() + j);
                        progress = true;
                    } else if (dist2(poly.back(), s.second) < 1e-6) {
                        poly.push_back(s.first);
                        segments.erase(segments.begin() + j);
                        progress = true;
                    } else if (dist2(poly.front(), s.first) < 1e-6) {
                        poly.insert(poly.begin(), s.second);
                        segments.erase(segments.begin() + j);
                        progress = true;
                    } else if (dist2(poly.front(), s.second) < 1e-6) {
                        poly.insert(poly.begin(), s.first);
                        segments.erase(segments.begin() + j);
                        progress = true;
                    } else {
                        ++j;
                    }
                }
            }
            result.layers[i].push_back(poly);
        }
    }
    return result;
}
