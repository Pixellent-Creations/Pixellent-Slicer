#pragma once

#include "../core/Types.h"
#include "../core/Settings.h"
#include <vector>
#include <memory>
#include <string>

namespace pxl {

class InfillPattern {
public:
    virtual ~InfillPattern() = default;
    virtual Polygons generate(
        const ExPolygons& region,
        double density,
        double line_spacing,
        double angle,
        int layer_index
    ) const = 0;
    virtual std::string name() const = 0;
};

class RectilinearInfill : public InfillPattern {
public:
    Polygons generate(const ExPolygons& region, double density,
                      double line_spacing, double angle, int layer_index) const override;
    std::string name() const override { return "rectilinear"; }
};

class GridInfill : public InfillPattern {
public:
    Polygons generate(const ExPolygons& region, double density,
                      double line_spacing, double angle, int layer_index) const override;
    std::string name() const override { return "grid"; }
};

class ConcentricInfill : public InfillPattern {
public:
    Polygons generate(const ExPolygons& region, double density,
                      double line_spacing, double angle, int layer_index) const override;
    std::string name() const override { return "concentric"; }
};

class TriangleInfill : public InfillPattern {
public:
    Polygons generate(const ExPolygons& region, double density,
                      double line_spacing, double angle, int layer_index) const override;
    std::string name() const override { return "triangles"; }
};

class HoneycombInfill : public InfillPattern {
public:
    Polygons generate(const ExPolygons& region, double density,
                      double line_spacing, double angle, int layer_index) const override;
    std::string name() const override { return "honeycomb"; }
};

class GyroidInfill : public InfillPattern {
public:
    Polygons generate(const ExPolygons& region, double density,
                      double line_spacing, double angle, int layer_index) const override;
    std::string name() const override { return "gyroid"; }
};

class CubicInfill : public InfillPattern {
public:
    Polygons generate(const ExPolygons& region, double density,
                      double line_spacing, double angle, int layer_index) const override;
    std::string name() const override { return "cubic"; }
};

class LightningInfill : public InfillPattern {
public:
    Polygons generate(const ExPolygons& region, double density,
                      double line_spacing, double angle, int layer_index) const override;
    std::string name() const override { return "lightning"; }
};

class InfillGenerator {
public:
    explicit InfillGenerator(const Settings& settings);
    Polygons generate(const ExPolygons& region, int layer_index) const;

private:
    std::unique_ptr<InfillPattern> pattern_;
    double density_;
    double extrusion_width_;
    double infill_angle_;
};

} // namespace pxl
