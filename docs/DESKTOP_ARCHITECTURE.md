# Desktop architecture

## Processes and components

A desktop process hosts one `ApplicationServices` instance, one SDR session, one OpenADSB Core and one aircraft state model. It exposes that same service instance to two presentation surfaces:

1. **Qt 6 desktop UI** calls the in-process application facade for map/list, receiver settings/status, statistics, logs, network settings and feeder configuration.
2. **Local web host** serves the browser UI and REST/WebSocket API from the same process/services. It must not create a second receiver or decoder.

```text
┌────────────────────── desktop process ─────────────────────────┐
│ Qt UI ─────┐                                                    │
│            ├─ ApplicationServices ─ Core ─ SDR adapter ─ RTL-SDR│
│ HTTP/WS ───┘             │                                      │
│                    aircraft state/events                        │
└─────────────────────────────────────────────────────────────────┘
```

## Qt boundary

Qt types stay in `desktop/qt`. The UI depends on public service/core headers and event DTOs, not decoder internals. Core builds and tests without Qt. Qt is an optional presentation target in CMake. No Qt signal, QObject, QNetwork or GUI type appears in `core/include`.

Use a versioned source-level C++ API. Do not promise binary ABI across compiler/toolkit versions unless a later C ABI boundary is explicitly defined.

## Platform lifecycle

Desktop app startup loads config, starts diagnostics and enumerates through the host's SDR adapter. UI close asks the service to stop; it cancels transfers, joins workers, closes device handles, flushes settings and exits. USB detach becomes a typed service event, not an exception escaping into a Qt widget.

The Windows/Linux/macOS USB adapter is selected at build or runtime behind `ISdrBackend`; each backend owns native driver/handle lifecycle. Android `UsbDeviceConnection` logic is not shared with desktop.

## Build packaging

CMake builds Core and desktop services; a Qt 6 CMake target builds UI. Use Qt kits matching each OS compiler. Windows uses a supported MSVC kit, Linux uses a declared GCC/Clang baseline, and macOS uses Xcode/Clang. Windows 10 needs a Qt release that still supports it (Qt 6.12 docs mark 6.12 as the last Windows 10-supported series); reassess before selecting a newer Qt release.

Installer/signing/package formats and plugin deployment are later decisions. Do not vendor Qt or SDR binaries in this architecture stage.
