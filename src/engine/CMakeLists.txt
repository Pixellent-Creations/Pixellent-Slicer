add_library(pixellent_engine STATIC
    Contour.cpp
    PerimeterGenerator.cpp
    InfillGenerator.cpp
    SliceEngine.cpp
    SolidLayerDetector.cpp
    SupportGenerator.cpp
    BridgeDetector.cpp
    SeamPlacer.cpp
    AdaptiveLayerHeight.cpp
    SpecialModes.cpp
)

target_include_directories(pixellent_engine
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(pixellent_engine
    PUBLIC pixellent_core
    PUBLIC Clipper2
)

pixellent_set_warnings(pixellent_engine)
