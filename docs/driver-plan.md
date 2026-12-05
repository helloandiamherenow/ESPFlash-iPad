# USBDriverKit integration (not yet implemented)

This milestone provides an offline ROM SYNC codec and unsigned app prototype.
The next target is a minimal DriverKit extension, not a firmware writer.

- Use Apple's iPadOS DriverKit client sample and the linked RTL-SDR reference to establish a real app-to-driver user client.
- Confirm the board's USB descriptors in download mode. Expected vendor/product 0x303A/0x1001; match the CDC serial data interface and inspect bulk IN/OUT endpoints, without claiming JTAG.
- Request the appropriate USB transport and DriverKit entitlements; the iPad app needs the communicates-with-drivers entitlement. See Apple documentation.
- Expose only bounded open/close/read/write methods to the app from the driver. Permit only the ROM SYNC request initially; add timeout and unplug handling.
- Use manual download mode for the first physical test. Do not erase flash, upload stubs or modify registers.
- Verify real response framing and ROM status independently of the simulated response used in the prototype.

References:
- https://developer.apple.com/documentation/driverkit/creating-drivers-for-ipados
- https://developer.apple.com/documentation/driverkit/communicating-between-a-driverkit-extension-and-a-client-app
- https://developer.apple.com/documentation/driverkit/requesting-entitlements-for-driverkit-development
- https://docs.espressif.com/projects/esptool/en/latest/esp32s3/advanced-topics/serial-protocol.html

The unsigned app artifact is not directly installable on an ordinary iPad. Signing, installation and physical USB access remain unverified. Do not infer device connectivity from the simulation.
