add_library(pixellent_toolpath STATIC
    ExtrusionCalculator.cpp
    RetractManager.cpp
    SpeedManager.cpp
    TimeEstimator.cpp
    MotionPlanner.cpp
)

target_include_directories(pixellent_toolpath
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(pixellent_toolpath
    PUBLIC pixellent_core
    PUBLIC pixellent_engine
)

pixellent_set_warnings(pixellent_toolpath)
