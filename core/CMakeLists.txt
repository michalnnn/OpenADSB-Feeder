add_library(openadsb_core
    src/aircraft_tracker.cpp
    src/cpr.cpp
    src/iq_demodulator.cpp
    src/modes.cpp
    src/receiver_pipeline.cpp
    src/station_location.cpp
)

target_include_directories(openadsb_core
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
target_compile_features(openadsb_core PUBLIC cxx_std_17)
set_target_properties(openadsb_core PROPERTIES
    CXX_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON
)

if(BUILD_TESTING AND NOT ANDROID)
    get_filename_component(OPENADSB_TEST_FIXTURE_DIR
        "${CMAKE_CURRENT_SOURCE_DIR}/../tests/core/fixtures" ABSOLUTE)
    file(TO_CMAKE_PATH "${OPENADSB_TEST_FIXTURE_DIR}" OPENADSB_TEST_FIXTURE_DIR)
    add_executable(openadsb_core_tests
        ${CMAKE_CURRENT_SOURCE_DIR}/../tests/core/station_location_tests.cpp
    )
    target_compile_definitions(openadsb_core_tests PRIVATE
        OPENADSB_TEST_DATA_DIR=\"${OPENADSB_TEST_FIXTURE_DIR}\"
    )
    target_link_libraries(openadsb_core_tests PRIVATE openadsb_core openadsb_sdr_api)
    add_test(NAME openadsb_core_tests COMMAND openadsb_core_tests)

    add_executable(openadsb_rtl_tcp_tests
        ${CMAKE_CURRENT_SOURCE_DIR}/../tests/core/rtl_tcp_client_tests.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../app/src/main/cpp/native_receiver_session.cpp
    )
    find_package(Threads REQUIRED)
    target_include_directories(openadsb_rtl_tcp_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/../app/src/main/cpp
    )
    target_link_libraries(openadsb_rtl_tcp_tests PRIVATE
        openadsb_rtl_tcp_device
        openadsb_rtl_tcp_client
        openadsb_core
        Threads::Threads
    )
    add_test(NAME openadsb_rtl_tcp_tests COMMAND openadsb_rtl_tcp_tests)

    add_executable(openadsb_rtl_tcp_probe
        ${CMAKE_CURRENT_SOURCE_DIR}/../sdr/tools/rtl_tcp_probe.cpp
    )
    target_link_libraries(openadsb_rtl_tcp_probe PRIVATE openadsb_rtl_tcp_client openadsb_core)
    add_test(NAME openadsb_rtl_tcp_probe_fixture
        COMMAND openadsb_rtl_tcp_probe --replay-u8iq
                "${OPENADSB_TEST_FIXTURE_DIR}/dump1090-modes1.bin")
endif()
