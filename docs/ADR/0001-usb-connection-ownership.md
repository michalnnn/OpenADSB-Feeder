# ADR 0001: Android owns USB connection lifetime

Status: proposed

Kotlin obtains USB permission and owns `UsbDeviceConnection`. Its descriptor is passed to native code only while the connection remains open. Stop native operations before closing Kotlin connection. This aligns with Android's documented API intent and avoids dual ownership, but the exact behavior of the pinned libusb wrapper must be confirmed before implementation.
