cmake_minimum_required(VERSION 3.22.1)
project(OpenADSBFeeder LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)
add_subdirectory(sdr)
add_subdirectory(core)

option(OPENADSB_BUILD_QT_DESKTOP "Build the optional Qt 6 desktop application" OFF)
if(OPENADSB_BUILD_QT_DESKTOP AND NOT ANDROID)
    add_subdirectory(desktop/qt)
endif()
