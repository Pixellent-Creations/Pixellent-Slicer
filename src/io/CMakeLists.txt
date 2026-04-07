add_library(pixellent_io STATIC
    STLReader.cpp
    ProfileIO.cpp
    OBJReader.cpp
)

target_include_directories(pixellent_io
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(pixellent_io
    PUBLIC pixellent_core
)

pixellent_set_warnings(pixellent_io)
