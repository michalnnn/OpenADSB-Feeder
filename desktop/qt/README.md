# Qt desktop application

An initial Qt 6 Widgets desktop shell is present for Windows, Linux and macOS. It links the shared `openadsb_core` and provides Dashboard, Aircraft, Aircraft detail, Map, SDR, Station and Diagnostics screens. The SDR screen can replay a raw interleaved unsigned 8-bit I/Q file at 2 MS/s through the core pipeline; decoded aircraft populate the list, details and a latitude/longitude grid. File replay is distinct from live receiver status. Hardware reception, geographic map tiles and durable desktop station configuration are not implemented.

Capture files must contain alternating I and Q bytes with no header. Capture timestamps are relative to the first sample; no device metadata or clock calibration is inferred.

Build this optional target with Qt 6.2 or newer installed:

```sh
cmake -S . -B build/desktop -DBUILD_TESTING=ON -DOPENADSB_BUILD_QT_DESKTOP=ON
cmake --build build/desktop --config Release
```

The target has not been configured or compiled in the current environment because CMake and Qt are unavailable.
