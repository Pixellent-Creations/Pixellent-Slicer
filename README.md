# Pixellent Slicer

A lightweight custom 3D printer slicing program written entirely in original C++ source code.

## Features

* Load simple ASCII STL models
* Slice model into layers with configurable layer height
* Generate basic G-code output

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

