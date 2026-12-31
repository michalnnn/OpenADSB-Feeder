find_package(Threads REQUIRED)

add_library(openadsb_sdr_api INTERFACE)
target_include_directories(openadsb_sdr_api
    INTERFACE
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
target_compile_features(openadsb_sdr_api INTERFACE cxx_std_17)

add_library(openadsb_rtl_tcp_client
    src/RtlTcpClient.cpp
)
target_include_directories(openadsb_rtl_tcp_client
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
target_compile_features(openadsb_rtl_tcp_client PUBLIC cxx_std_17)
target_link_libraries(openadsb_rtl_tcp_client PUBLIC openadsb_sdr_api)
if(WIN32)
    target_link_libraries(openadsb_rtl_tcp_client PRIVATE ws2_32)
endif()

add_library(openadsb_rtl_tcp_device
    src/RtlTcpDevice.cpp
)
target_include_directories(openadsb_rtl_tcp_device
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
target_compile_features(openadsb_rtl_tcp_device PUBLIC cxx_std_17)
target_link_libraries(openadsb_rtl_tcp_device
    PUBLIC openadsb_sdr_api Threads::Threads
    PRIVATE openadsb_rtl_tcp_client
)
