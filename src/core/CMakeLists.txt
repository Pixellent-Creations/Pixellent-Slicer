add_library(pixellent_core STATIC
    Mesh.cpp
    Scene.cpp
    Settings.cpp
    Logger.cpp
)

target_include_directories(pixellent_core
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(pixellent_core
    PUBLIC Eigen3::Eigen
    PUBLIC nlohmann_json::nlohmann_json
    PRIVATE spdlog::spdlog
)

pixellent_set_warnings(pixellent_core)
