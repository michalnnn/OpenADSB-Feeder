cmake_minimum_required(VERSION 3.22.1)
project(openadsb_native LANGUAGES CXX)
add_library(openadsb_native SHARED native_bridge.cpp)
target_compile_features(openadsb_native PRIVATE cxx_std_17)
