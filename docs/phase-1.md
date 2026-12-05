# Phase 1: USB diagnostic

Target: iPad Pro 11-inch (3rd generation, M1) and LilyGO T-Embed CC1101 Plus (ESP32-S3).

## Acceptance criteria

1. Cloud Xcode runner locates the iPhoneOS and DriverKit SDKs.
2. An iPadOS app and embedded USBDriverKit extension compile.
3. The app and extension obtain appropriate signing profiles and entitlements.
4. On physical hardware, the driver matches the ESP32-S3 USB Serial/JTAG CDC interface (expected VID 0x303A, PID 0x1001; confirm on device).
5. With the board manually in ROM download mode, exchange a SLIP-framed ROM SYNC command and inspect its response. No flash erase or write in this milestone.

## Design

Use a native app and restricted DriverKit user client; claim only the serial interface, not JTAG. Verify endpoint descriptors at runtime. Use bounded I/O, explicit timeouts, and a disconnect-safe lifecycle.

## References

- https://github.com/arvedviehweger/RTL-SDR-USB-iPadOS
- https://github.com/espressif/esp-serial-flasher
- https://docs.espressif.com/projects/esptool/en/latest/esp32s3/advanced-topics/serial-protocol.html

## Limitations

Cloud builds cannot access USB hardware attached to the iPad. Signing, entitlement availability and physical hardware communication are unverified.
