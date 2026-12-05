# Hardware installation gate

The integrated artifact is an unsigned iPad application containing the separately compiled DriverKit extension in SystemExtensions. It is not an installable IPA.

Bundle identifiers (provisional):
- org.espflash.ipad
- org.espflash.ipad.driver

Apple Developer account steps, to be done by the account holder:
1. Confirm eligibility for DriverKit and USB Transport for Espressif VID 12346 (0x303A), PID 4097 (0x1001). The device is third-party hardware; Apple may ask for evidence of authorization and approval is not guaranteed.
2. Register the two bundle identifiers (or choose unique identifiers and update both project specs and driver matching plist consistently).
3. Obtain matching app and driver provisioning profiles, and a development/distribution certificate appropriate for the installation route.
4. Use a private signing environment or GitHub Actions secrets, never public commits or chat messages for passwords, certificates/private keys or provisioning files.
5. Sign the nested driver and then the host app; validate both signatures and the embedded profiles. Export using the selected Apple distribution method.

After installing the authorized signed build, enable the driver under Settings > General > Drivers and reconnect the LilyGO. Tap Check driver connection. A successful ping proves only that a registered service can be opened and called; it does not establish ROM bootloader communication or flash capability.

References:
- https://developer.apple.com/documentation/driverkit/creating-drivers-for-ipados
- https://developer.apple.com/documentation/driverkit/requesting-entitlements-for-driverkit-development
- https://developer.apple.com/documentation/driverkit/communicating-between-a-driverkit-extension-and-a-client-app
