#include "Scene.h"
#include <algorithm>
#include <cmath>

namespace pxl {

BoundingBox3d ModelObject::world_bounding_box() const {
    BoundingBox3d bb;
    for (const auto& v : mesh.vertices) {
        Vec3d vd(v.x(), v.y(), v.z());
        Vec3d world = transform * vd;
        bb.merge(world);
    }
    return bb;
}

ModelObject* Scene::add_object(std::unique_ptr<ModelObject> obj) {
    ModelObject* ptr = obj.get();
    objects.push_back(std::move(obj));
    return ptr;
}

void Scene::remove_object(size_t index) {
    if (index < objects.size()) {
        objects.erase(objects.begin() + static_cast<ptrdiff_t>(index));
    }
}

size_t Scene::object_count() const { return objects.size(); }

ModelObject* Scene::get_object(size_t index) {
    return index < objects.size() ? objects[index].get() : nullptr;
}

const ModelObject* Scene::get_object(size_t index) const {
    return index < objects.size() ? objects[index].get() : nullptr;
}

BoundingBox3d Scene::bounding_box() const {
    BoundingBox3d bb;
    for (const auto& obj : objects) {
        if (obj->visible) {
            bb.merge(obj->world_bounding_box());
        }
    }
    return bb;
}

void Scene::clear() {
    objects.clear();
}

void Scene::arrange_objects(double bed_width, double bed_depth, double spacing) {
    if (objects.empty()) return;

    // Simple row-based arrangement
    double current_x = spacing;
    double current_y = spacing;
    double row_height = 0.0;

    for (auto& obj : objects) {
        auto bb = obj->mesh.bounding_box();
        Vec3d obj_size = bb.size();

        // Check if object fits in current row
        if (current_x + obj_size.x() + spacing > bed_width) {
            current_x = spacing;
            current_y += row_height + spacing;
            row_height = 0.0;
        }

        // Place object
        Vec3d center = bb.center();
        obj->transform = Transform3d::Identity();
        obj->transform.translate(Vec3d(
            current_x + obj_size.x() / 2.0 - center.x(),
            current_y + obj_size.y() / 2.0 - center.y(),
            -bb.min_pt.z()
        ));

        current_x += obj_size.x() + spacing;
        row_height = std::max(row_height, obj_size.y());
    }
}

} // namespace pxl
