# OpenADSB Core public API proposal

This defines a future source-level API, not code. It must remain independent of Android, Windows, macOS, Linux, Qt, JNI, USB and sockets.

## API responsibilities

- Accept IQ sample blocks from an `ISampleSource` / caller-owned view with sample rate, center frequency, monotonic timestamp and overrun indication.
- Process blocks into typed Mode S frames and decoded domain events.
- Validate supported frame CRC and decode DF17/DF18, ICAO address, callsign and supported message fields.
- Maintain aircraft state and provide immutable snapshots/updates, including CPR state/results after the CPR feature is implemented.
- Report counters, signal/sample quality inputs, errors and lifecycle state.

The core does not discover USB devices, request permission, open sockets, persist app configuration, render maps or own platform handles.

## Proposed header model

Illustrative names only; no implementation is added:

```cpp
namespace openadsb {
struct CoreConfig;
struct IqBlockView;       // non-owning, duration of call only
struct ModeSFrame;
struct AircraftSnapshot;
struct CoreEvent;
enum class CoreStatus;
enum class CoreError;

class ICoreObserver {
public:
    virtual ~ICoreObserver() = default;
    virtual void onEvent(const CoreEvent& event) = 0;
};

class Core {
public:
    explicit Core(const CoreConfig& config);
    Core(Core&&) noexcept;
    Core& operator=(Core&&) noexcept;
    ~Core();
    Core(const Core&) = delete;
    Core& operator=(const Core&) = delete;

    CoreStatus process(const IqBlockView& block);
    std::vector<AircraftSnapshot> aircraftSnapshot() const;
    CoreStats stats() const;
    void reset();
};
}
```

Production API should avoid callback lifetime ambiguity: either document synchronous observer calls and prohibit reentrant destruction, or return queued events/pull snapshots. Sample views are borrowed only during `process`; core copies only what it must retain. All times use a documented monotonic/UTC distinction; units are explicit SI or named protocol units. Invalid/unknown values use validity flags/optional fields, never fabricated zero coordinates.

## Versioning and thread model

- Use versioned public headers and semantic API major versions. C++ source compatibility is the commitment; do not promise C++ binary ABI compatibility across MSVC/GCC/Clang or standard library versions.
- Core object has one serialized `process` writer unless the implementation later documents parallel support. Snapshot/event reads are synchronized and return owned immutable values.
- Core does not spawn hidden unbounded threads. If a worker is introduced, start/stop/join semantics and callback thread are explicit.
- A future JNI façade uses opaque handles and primitive/byte-array transfers, catches all C++ exceptions at the boundary, and never exposes C++ object pointers to Kotlin. An optional C ABI can be added if external binary plugins become a real requirement.

## Test seams

Feed recorded/synthetic IQ blocks from tests without USB hardware. Test CRC/DF decoding and CPR with independently sourced/public vectors. Test ordered events, malformed input, overruns, stop/reset and snapshot ownership. No test vectors or decoder dependencies are added in this architecture stage.
