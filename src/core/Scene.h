#pragma once

#include "Types.h"
#include "Mesh.h"
#include <vector>
#include <string>
#include <memory>
#include <unordered_map>

namespace pxl {

class Settings; // Forward declaration

class ModelObject {
public:
    std::string name;
    TriangleMesh mesh;
    Transform3d transform = Transform3d::Identity();
    std::unordered_map<std::string, std::string> setting_overrides;
    bool visible = true;
    bool locked = false;

    BoundingBox3d world_bounding_box() const;
};

class Scene {
public:
    std::vector<std::unique_ptr<ModelObject>> objects;

    ModelObject* add_object(std::unique_ptr<ModelObject> obj);
    void remove_object(size_t index);
    size_t object_count() const;
    ModelObject* get_object(size_t index);
    const ModelObject* get_object(size_t index) const;
    BoundingBox3d bounding_box() const;
    void clear();
    void arrange_objects(double bed_width, double bed_depth, double spacing = 5.0);
};

} // namespace pxl
