# Driver probe: scope and acceptance criteria

The new C++ DriverKit extension is intentionally a separate unsigned build target.
It attempts to open only the ESP USB CDC data interface, obtain references to both expected endpoints, release them, close the interface, and register its service. It does not perform data transfers or create a user client.

## Reference USB descriptor

Espressif VID 0x303A, PID 0x1001, configuration 1:
- interface 0: CDC control, interrupt IN 0x82
- interface 1: CDC data, bulk OUT 0x01, bulk IN 0x81
- interface 2: vendor-specific JTAG (not matched)

Source: https://github.com/espressif/openocd-esp32/blob/master/doc/usb_adapters/esp_usb_jtag/303a_1001_esp_usb_jtag.txt

These values describe the reference hardware and still need to be confirmed on the actual T-Embed.

## Build and test gates

1. Compile the standalone arm64 DriverKit target on GitHub Actions.
2. Embed it in the iPad host app and configure the appropriate signing profiles.
3. Obtain Apple approval for the third-party Espressif VID/PID entitlement; permission is not guaranteed. Never commit signing secrets.
4. Install a signed development build on the iPad and enable the driver in Settings. Confirm matching despite the built-in CDC driver.
5. Add a restricted user client and surface the real hardware probe result in the app.
6. Add a bounded ROM SYNC operation only after matching and open/close are verified.

The current app remains simulation-only. The standalone driver does not exchange bootloader bytes, and the unsigned artifact is not installable on stock iPadOS.

References:
https://developer.apple.com/documentation/usbdriverkit
https://developer.apple.com/documentation/driverkit/creating-drivers-for-ipados
https://developer.apple.com/documentation/driverkit/requesting-entitlements-for-driverkit-development
https://github.com/arvedviehweger/RTL-SDR-USB-iPadOS
