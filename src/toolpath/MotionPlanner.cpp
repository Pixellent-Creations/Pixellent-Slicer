#include "MotionPlanner.h"
#include <algorithm>
#include <cmath>
#include <numeric>

namespace pxl {

MotionPlanner::MotionPlanner(const Settings& settings)
    : seam_placer_(settings.getString(setting::SEAM_POSITION))
{
    min_travel_for_retract_ = settings.getDouble(setting::MIN_TRAVEL_FOR_RETRACT);
    travel_speed_ = settings.getDouble(setting::TRAVEL_SPEED);
    retract_enabled_ = settings.getBool(setting::RETRACT_ENABLE);
    combing_mode_ = settings.getString(setting::COMBING_MODE);
}

TravelMove MotionPlanner::create_travel(const Vec2d& from, const Vec2d& to) const {
    TravelMove travel;
    travel.from = from;
    travel.to = to;
    double dist = (to - from).norm();
    travel.needs_retract = retract_enabled_ && dist > min_travel_for_retract_;
    return travel;
}

std::vector<size_t> MotionPlanner::optimize_path_order(
    const std::vector<ExtrusionPath>& paths,
    const Vec2d& start_pos) const
{
    std::vector<size_t> order;
    if (paths.empty()) return order;

    std::vector<bool> used(paths.size(), false);
    Vec2d current = start_pos;

    for (size_t step = 0; step < paths.size(); ++step) {
        double best_dist = std::numeric_limits<double>::max();
        size_t best_idx = 0;

        for (size_t i = 0; i < paths.size(); ++i) {
            if (used[i] || paths[i].points.empty()) continue;

            // Check distance to start of path
            double dist_start = (paths[i].points.front().position - current).squaredNorm();
            // Check distance to end (for reversible paths like infill)
            double dist_end = (paths[i].points.back().position - current).squaredNorm();
            double dist = std::min(dist_start, dist_end);

            if (dist < best_dist) {
                best_dist = dist;
                best_idx = i;
            }
        }

        order.push_back(best_idx);
        used[best_idx] = true;

        if (!paths[best_idx].points.empty()) {
            // Determine if we approach from start or end
            double dist_start = (paths[best_idx].points.front().position - current).squaredNorm();
            double dist_end = (paths[best_idx].points.back().position - current).squaredNorm();
            current = (dist_start <= dist_end) ?
                paths[best_idx].points.back().position :
                paths[best_idx].points.front().position;
        }
    }

    return order;
}

LayerToolpath MotionPlanner::plan_layer(
    const std::vector<ExtrusionPath>& paths,
    double z, double layer_height,
    int layer_index) const
{
    LayerToolpath ltp;
    ltp.z = z;
    ltp.layer_height = layer_height;

    if (paths.empty()) return ltp;

    Vec2d current_pos(0, 0);

    // Optimize path order using nearest-neighbor heuristic
    auto order = optimize_path_order(paths, current_pos);

    for (size_t idx : order) {
        const auto& path = paths[idx];
        if (path.points.empty()) continue;

        // Determine if we should reverse the path
        ExtrusionPath ordered_path = path;
        double dist_start = (path.points.front().position - current_pos).squaredNorm();
        double dist_end = (path.points.back().position - current_pos).squaredNorm();

        if (dist_end < dist_start && path.role == ExtrusionRole::Infill) {
            // Reverse infill paths for shorter travel
            std::reverse(ordered_path.points.begin(), ordered_path.points.end());
        }

        // Add travel move
        if (!ordered_path.points.empty()) {
            auto travel = create_travel(current_pos, ordered_path.points.front().position);
            ltp.moves.push_back(travel);
            current_pos = ordered_path.points.back().position;
        }

        ltp.moves.push_back(std::move(ordered_path));
    }

    return ltp;
}

} // namespace pxl
