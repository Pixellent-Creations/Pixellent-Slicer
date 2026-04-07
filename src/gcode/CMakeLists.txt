add_library(pixellent_gcode STATIC
    GCodeBuilder.cpp
)

target_include_directories(pixellent_gcode
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(pixellent_gcode
    PUBLIC pixellent_core
    PUBLIC pixellent_toolpath
)

pixellent_set_warnings(pixellent_gcode)
