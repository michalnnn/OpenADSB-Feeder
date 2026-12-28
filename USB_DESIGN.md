# USB and SDR platform design (proposal)

The common `ISdrBackend` contract should expose device discovery, identity/capabilities, open/configure, asynchronous IQ stream start, cancellation/stop, and typed errors. It contains no OS handle type in the portable public header. The adapter owns its platform handle and delivers sample blocks into Core. Common tuner settings can be represented in the contract; hardware-specific gain ranges, notch controls and calibration capabilities are explicit optional capabilities.

## Android adapter

1. Kotlin `UsbManager` enumerates and requests per-device permission. It owns one session-scoped `UsbDeviceConnection`.
2. After permission, Kotlin calls `openDevice()`, retains the connection and passes `getFileDescriptor()` to a narrow JNI method. The FD is valid only while its connection is open.
3. Native code must not bypass Android permission by independently enumerating/reopening the physical dongle.
4. Confirm the selected libusb/backend's exact fd ownership. If wrapping consumes/closes the descriptor, pass a `dup()` and let native close only the duplicate; Kotlin retains ownership of the original connection FD.

## Desktop adapters

- **Windows:** separate Windows backend and driver/claim behavior (e.g. a supported libusb/WinUSB route after evaluation). No Android FD contract.
- **Linux:** separate libusb/device permission and udev setup. Normal operation should not require root.
- **macOS:** separate libusb/IOKit behavior, permission, signing and packaging checks.

libusb is a candidate cross-platform transport abstraction, but do not assume one binary/backend configuration or device-opening sequence across systems. `librtlsdr` or an alternative tuner driver remains undecided pending license and V4 review.

## Stop, detach and concurrency contract

1. One Kotlin serialized session actor/mutex orders start, stop, detach and attach transitions. Desktop host uses its own serialized service state machine.
2. Native session object owns the USB backend handle, transfer objects, buffers, cancellation state and worker(s). Public API exposes an opaque session, not a raw handle.
3. Stop sets cancellation, cancels asynchronous transfers, wakes blocked waits, drains callbacks, joins worker threads, frees transfer resources and closes native-owned handles. Stop is idempotent.
4. Kotlin or desktop host closes its owning connection/handle only after native stop reports worker completion. No UI/main thread blocks during long transfer shutdown.
5. Detach/error becomes a typed event; invalidate session generation so stale callbacks are ignored. Reattach creates a fresh permission/session and fresh handles.
6. Native worker does not synchronously call UI/Kotlin while holding a native lock. Callbacks/Flow events use immutable values, bounded queues and explicit thread ownership.
7. Partial startup unwinds resources in reverse order. Shutdown races (stop while callback active) must be covered by tests.

## Verification gates

Before claiming support, test permission denied/revoked, stream stop under load, repeated stop, unplug under transfer, immediate reattach, app/service shutdown and slow host behavior. Run on actual V4 hardware and OS-specific host configurations. No USB adapter or SDR driver is implemented by this document.
