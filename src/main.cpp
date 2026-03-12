#include "Model.h"
#include "Slicer.h"
#include "GCodeGenerator.h"
#include <iostream>

int main(int argc, char* argv[]) {
    if (argc != 4) {
        std::cerr << "Usage: " << argv[0] << " <input.stl> <output.gcode> <layer_height_mm>\n";
        return 1;
    }

    std::string input = argv[1];
    std::string output = argv[2];
    double layerHeight = std::stod(argv[3]);

    Model model;
    if (!model.loadFromSTL(input)) {
        std::cerr << "Failed to load STL file\n";
        return 1;
    }

    Slicer slicer(model, layerHeight);
    auto result = slicer.slice();

    if (!GCodeGenerator::writeGCode(output, result.layers, layerHeight, result.startZ)) {
        std::cerr << "Failed to write G-code\n";
        return 1;
    }

    std::cout << "Slicing complete. Output written to " << output << "\n";
    return 0;
}
