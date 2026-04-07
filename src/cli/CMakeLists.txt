add_executable(PixellentSlicerCLI
    main_cli.cpp
)

target_link_libraries(PixellentSlicerCLI PRIVATE
    pixellent_core
    pixellent_io
    pixellent_engine
    pixellent_toolpath
    pixellent_gcode
)

pixellent_set_warnings(PixellentSlicerCLI)
