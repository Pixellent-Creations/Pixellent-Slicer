# Pixellent Slicer

A lightweight custom 3D printer slicing program written entirely in original C++ source code.

## Features

* Load ASCII and binary STL models
* Slice model into layers with configurable layer height using proper cross‑section loops
* Generate basic G-code output (multiple polygons per layer)

## Building

```sh
mkdir build
cd build
cmake ..
cmake --build .
```

## Usage

```
PixellentSlicer <input.stl> <output.gcode> <layer_height_mm>
```

### Example

```sh
# slice the included cube example
PixellentSlicer examples/cube.stl out.gcode 0.1
```
