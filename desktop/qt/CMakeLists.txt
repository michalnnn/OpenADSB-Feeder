find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets)

add_executable(openadsb_desktop
    main.cpp
)
target_link_libraries(openadsb_desktop PRIVATE openadsb_core Qt6::Widgets)
target_compile_features(openadsb_desktop PRIVATE cxx_std_17)
set_target_properties(openadsb_desktop PROPERTIES CXX_EXTENSIONS OFF)
