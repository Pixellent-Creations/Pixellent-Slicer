#include "Contour.h"
#include <algorithm>
#include <cmath>

namespace pxl {

static double dist2_2d(const Vec2d& a, const Vec2d& b) {
    double dx = a.x() - b.x();
    double dy = a.y() - b.y();
    return dx * dx + dy * dy;
}

std::vector<ContourExtractor::Segment> ContourExtractor::intersect_plane(
    const TriangleMesh& mesh, double z)
{
    std::vector<Segment> segments;
    const double eps = 1e-10;

    for (const auto& face : mesh.faces) {
        Vec3d v[3];
        for (int i = 0; i < 3; ++i) {
            const auto& vf = mesh.vertices[face.v[i]];
            v[i] = Vec3d(vf.x(), vf.y(), vf.z());
        }

        // Classify vertices relative to plane
        double d[3] = { v[0].z() - z, v[1].z() - z, v[2].z() - z };

        // Count vertices above, below, and on the plane
        int above = 0, below = 0, on_plane = 0;
        for (int i = 0; i < 3; ++i) {
            if (std::abs(d[i]) < eps) { d[i] = 0; on_plane++; }
            else if (d[i] > 0) above++;
            else below++;
        }

        if (above == 3 || below == 3) continue;
        if (on_plane == 3) continue; // Degenerate: triangle lies in the plane

        // Find intersection points
        std::vector<Vec2d> pts;

        for (int i = 0; i < 3; ++i) {
            int j = (i + 1) % 3;

            if (d[i] == 0 && d[j] == 0) {
                // Edge lies on the plane
                pts.push_back(Vec2d(v[i].x(), v[i].y()));
                pts.push_back(Vec2d(v[j].x(), v[j].y()));
            } else if (d[i] == 0) {
                pts.push_back(Vec2d(v[i].x(), v[i].y()));
            } else if (d[j] == 0) {
                // Will be added when j is processed as i
            } else if ((d[i] > 0) != (d[j] > 0)) {
                // Edge crosses the plane
                double t = d[i] / (d[i] - d[j]);
                Vec3d p = v[i] + t * (v[j] - v[i]);
                pts.push_back(Vec2d(p.x(), p.y()));
            }
        }

        // Remove duplicates
        auto unique_end = std::unique(pts.begin(), pts.end(),
            [eps](const Vec2d& a, const Vec2d& b) {
                return dist2_2d(a, b) < eps * eps;
            });
        pts.erase(unique_end, pts.end());

        if (pts.size() == 2) {
            if (dist2_2d(pts[0], pts[1]) > eps * eps) {
                segments.push_back({pts[0], pts[1]});
            }
        }
    }

    return segments;
}

Polygons ContourExtractor::chain_segments(std::vector<Segment>& segments) {
    Polygons result;
    const double tolerance = 1e-6;
    const double tol2 = tolerance * tolerance;

    std::vector<bool> used(segments.size(), false);

    for (size_t start = 0; start < segments.size(); ++start) {
        if (used[start]) continue;

        Polygon poly;
        poly.push_back(Point(scale_(segments[start].a.x()), scale_(segments[start].a.y())));
        poly.push_back(Point(scale_(segments[start].b.x()), scale_(segments[start].b.y())));
        used[start] = true;

        Vec2d front = segments[start].a;
        Vec2d back = segments[start].b;

        bool found = true;
        while (found) {
            found = false;
            for (size_t i = 0; i < segments.size(); ++i) {
                if (used[i]) continue;

                if (dist2_2d(back, segments[i].a) < tol2) {
                    poly.push_back(Point(scale_(segments[i].b.x()), scale_(segments[i].b.y())));
                    back = segments[i].b;
                    used[i] = true;
                    found = true;
                } else if (dist2_2d(back, segments[i].b) < tol2) {
                    poly.push_back(Point(scale_(segments[i].a.x()), scale_(segments[i].a.y())));
                    back = segments[i].a;
                    used[i] = true;
                    found = true;
                } else if (dist2_2d(front, segments[i].b) < tol2) {
                    poly.insert(poly.begin(), Point(scale_(segments[i].a.x()), scale_(segments[i].a.y())));
                    front = segments[i].a;
                    used[i] = true;
                    found = true;
                } else if (dist2_2d(front, segments[i].a) < tol2) {
                    poly.insert(poly.begin(), Point(scale_(segments[i].b.x()), scale_(segments[i].b.y())));
                    front = segments[i].b;
                    used[i] = true;
                    found = true;
                }
            }
        }

        if (poly.size() >= 3) {
            result.push_back(std::move(poly));
        }
    }

    return result;
}

double ContourExtractor::polygon_area_signed(const Polygon& poly) {
    if (poly.size() < 3) return 0.0;

    double area = 0.0;
    size_t n = poly.size();
    for (size_t i = 0; i < n; ++i) {
        size_t j = (i + 1) % n;
        area += static_cast<double>(poly[i].x()) * static_cast<double>(poly[j].y());
        area -= static_cast<double>(poly[j].x()) * static_cast<double>(poly[i].y());
    }
    return area * 0.5;
}

ExPolygons ContourExtractor::classify_polygons(const Polygons& polys) {
    ExPolygons result;

    // Separate into outer contours (CCW, positive area) and holes (CW, negative area)
    std::vector<size_t> contour_indices;
    std::vector<size_t> hole_indices;

    for (size_t i = 0; i < polys.size(); ++i) {
        double area = polygon_area_signed(polys[i]);
        if (area > 0) {
            contour_indices.push_back(i);
        } else if (area < 0) {
            hole_indices.push_back(i);
        }
    }

    // For each outer contour, create an ExPolygon
    for (size_t ci : contour_indices) {
        ExPolygon ep;
        ep.contour = polys[ci];
        result.push_back(std::move(ep));
    }

    // Assign each hole to its containing contour using ray-casting point-in-polygon
    for (size_t hi : hole_indices) {
        if (polys[hi].empty()) continue;
        const auto& test_pt = polys[hi][0];

        bool assigned = false;
        for (auto& ep : result) {
            const auto& contour = ep.contour;
            bool inside = false;
            size_t n = contour.size();
            for (size_t i = 0, j = n - 1; i < n; j = i++) {
                auto yi = contour[i].y();
                auto yj = contour[j].y();
                auto xi = contour[i].x();
                auto xj = contour[j].x();
                if (((yi > test_pt.y()) != (yj > test_pt.y())) &&
                    (test_pt.x() < (xj - xi) * (test_pt.y() - yi) / (yj - yi) + xi)) {
                    inside = !inside;
                }
            }
            if (inside) {
                ep.holes.push_back(polys[hi]);
                assigned = true;
                break;
            }
        }
        if (!assigned && !result.empty()) {
            result[0].holes.push_back(polys[hi]);
        }
    }

    // If no contours found but we have polygons, force CCW
    if (result.empty() && !polys.empty()) {
        for (const auto& poly : polys) {
            ExPolygon ep;
            double area = polygon_area_signed(poly);
            if (area < 0) {
                // Reverse to make CCW
                ep.contour = poly;
                std::reverse(ep.contour.begin(), ep.contour.end());
            } else {
                ep.contour = poly;
            }
            result.push_back(std::move(ep));
        }
    }

    return result;
}

ExPolygons ContourExtractor::extract(const TriangleMesh& mesh, double z) {
    auto segments = intersect_plane(mesh, z);
    auto polys = chain_segments(segments);
    return classify_polygons(polys);
}

std::vector<ExPolygons> ContourExtractor::extract_all_layers(
    const TriangleMesh& mesh,
    const std::vector<double>& z_heights)
{
    std::vector<ExPolygons> result(z_heights.size());

    // TODO: Parallelize with thread pool
    for (size_t i = 0; i < z_heights.size(); ++i) {
        result[i] = extract(mesh, z_heights[i]);
    }

    return result;
}

} // namespace pxl
