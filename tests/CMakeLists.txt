add_executable(pixellent_tests
    core/test_types.cpp
    core/test_mesh.cpp
    core/test_settings.cpp
    io/test_stl_reader.cpp
    toolpath/test_extrusion_calc.cpp
    toolpath/test_toolpath.cpp
    engine/test_engine.cpp
    gcode/test_gcode.cpp
)

target_include_directories(pixellent_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

target_link_libraries(pixellent_tests PRIVATE
    pixellent_core
    pixellent_io
    pixellent_engine
    pixellent_toolpath
    pixellent_gcode
    GTest::gtest_main
)

add_test(NAME pixellent_tests COMMAND pixellent_tests)
