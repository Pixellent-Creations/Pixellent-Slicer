cmake_minimum_required(VERSION 3.21)
project(PixellentSlicer VERSION 0.3.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Static link MinGW runtime to avoid DLL issues
if(MINGW)
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -static")
endif()

option(PIXELLENT_BUILD_GUI "Build the Qt GUI application" OFF)
option(PIXELLENT_BUILD_CLI "Build the CLI application" ON)
option(PIXELLENT_BUILD_TESTS "Build unit tests" ON)
option(PIXELLENT_ENABLE_STEP "Enable STEP/IGES import (requires OpenCASCADE)" OFF)
option(PIXELLENT_ENABLE_SLA "Enable SLA/DLP engine" OFF)

include(cmake/Dependencies.cmake)
include(cmake/CompilerWarnings.cmake)

add_subdirectory(src/core)
add_subdirectory(src/io)
add_subdirectory(src/engine)
add_subdirectory(src/toolpath)
add_subdirectory(src/gcode)

if(PIXELLENT_ENABLE_SLA)
    add_subdirectory(src/sla)
endif()

if(PIXELLENT_BUILD_GUI)
    add_subdirectory(src/gui)
endif()

if(PIXELLENT_BUILD_CLI)
    add_subdirectory(src/cli)
endif()

if(PIXELLENT_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
