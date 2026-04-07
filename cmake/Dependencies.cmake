include(FetchContent)

# Disable Clipper2 tests/examples/utils to avoid conflicts and build issues
set(CLIPPER2_TESTS OFF CACHE BOOL "" FORCE)
set(CLIPPER2_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CLIPPER2_UTILS OFF CACHE BOOL "" FORCE)

# Clipper2 - polygon boolean operations and offsetting
FetchContent_Declare(clipper2
    GIT_REPOSITORY https://github.com/AngusJohnson/Clipper2.git
    GIT_TAG        Clipper2_1.4.0
    SOURCE_SUBDIR  CPP
)

# nlohmann/json - profile/settings serialization
set(JSON_BuildTests OFF CACHE BOOL "" FORCE)
FetchContent_Declare(nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG        v3.11.3
)

# spdlog - logging
set(SPDLOG_BUILD_EXAMPLE OFF CACHE BOOL "" FORCE)
set(SPDLOG_BUILD_TESTS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(spdlog
    GIT_REPOSITORY https://github.com/gabime/spdlog.git
    GIT_TAG        v1.13.0
)

# Eigen3 - header-only linear algebra (don't add_subdirectory, just populate)
FetchContent_Declare(eigen
    GIT_REPOSITORY https://gitlab.com/libeigen/eigen.git
    GIT_TAG        3.4.0
)

# Google Test (only for tests)
if(PIXELLENT_BUILD_TESTS)
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_Declare(googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG        v1.14.0
    )
endif()

# Populate everything - but handle Eigen specially
FetchContent_MakeAvailable(clipper2 nlohmann_json spdlog)

# For Eigen, just populate (don't add_subdirectory to avoid all its tests/docs)
cmake_policy(SET CMP0169 OLD)
FetchContent_GetProperties(eigen)
if(NOT eigen_POPULATED)
    FetchContent_Populate(eigen)
endif()
cmake_policy(SET CMP0169 NEW)

# Make Eigen3 available as header-only target
if(NOT TARGET Eigen3::Eigen)
    add_library(Eigen3::Eigen INTERFACE IMPORTED)
    set_target_properties(Eigen3::Eigen PROPERTIES
        INTERFACE_INCLUDE_DIRECTORIES "${eigen_SOURCE_DIR}"
    )
endif()

if(PIXELLENT_BUILD_TESTS)
    FetchContent_MakeAvailable(googletest)
endif()

# Qt6 (system-installed, only for GUI)
if(PIXELLENT_BUILD_GUI)
    find_package(Qt6 REQUIRED COMPONENTS
        Core Widgets OpenGL OpenGLWidgets Network LinguistTools)
    qt_standard_project_setup()
endif()
