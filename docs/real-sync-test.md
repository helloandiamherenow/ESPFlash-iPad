# Physical ROM SYNC test

This revision adds selector 1 to the DriverKit user client. It accepts no caller-supplied command bytes. The driver opens CDC data interface 1, drains old input with bounded reads, sends only the fixed 46-byte SLIP-encoded ROM SYNC packet, collects up to 512 bytes, and closes the interface. The Swift app validates captured frames separately from its simulated test. Driver IPC version is now 2.

## Prerequisites

- Signed iPad app and nested driver, both with Apple-authorized profiles.
- Driver enabled in Settings and a data-capable USB-C cable.
- Actual T-Embed CC1101 Plus in ROM download mode, using its documented BOOT/reset procedure. Do not use this test in normal application mode.
- No other application using the peripheral.

## Test

1. Connect the board in download mode.
2. Open ESPFlash, tap Check driver connection. Record result and OS status.
3. Confirm download mode using the toggle, then tap Send real ROM SYNC.
4. Copy the raw RX bytes and outcome to the test report.
5. Repeat after disconnect/reconnect and verify no unexpected reset, flash write, or crash.

A valid ROM SYNC response demonstrates a working diagnostic communication path, not confirmed chip identity, firmware compatibility or ability to flash. Failure can result from USB matching, built-in driver competition, missing CDC control line setup, boot mode, timeouts, or entitlement issues. The implementation uses synchronous bounded bulk transfers and has not been tested on physical hardware. The driver does not issue control-line changes or reset commands. The hardware test must validate cleanup on unplug and response handling.

Protocol: https://docs.espressif.com/projects/esptool/en/latest/esp32s3/advanced-topics/serial-protocol.html
USB API: https://developer.apple.com/documentation/usbdriverkit/iousbhostpipe/io

No FLASH_BEGIN, FLASH_DATA, FLASH_END, erase, arbitrary register writes, or stub upload are implemented. The unsigned CI artifact is not installable on stock iPadOS.
