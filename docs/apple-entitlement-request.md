# Apple provisioning: first physical diagnostic

Status: integrated unsigned build succeeded in run 47476833781. Signing cannot proceed without an authorized Apple development team and the required capabilities.

## Before purchasing anything

Check whether you already have an Apple Developer Program membership. If not, contact Apple Developer Support to ask whether development-only DriverKit USB access is available to an independent developer working with a third-party Espressif USB VID. Do not claim ownership of the VID or affiliation with Espressif/LilyGO. Approval for third-party hardware is uncertain.

- https://developer.apple.com/system-extensions/
- https://developer.apple.com/contact/
- https://developer.apple.com/account/

## Request details

Project: ESPFlash for iPadOS
Source: https://github.com/helloandiamherenow/ESPFlash-iPad
Host: iPad Pro 11-inch (3rd generation, M1), iPadOS 16+
Peripheral: LilyGO T-Embed CC1101 Plus, ESP32-S3
USB vendor: Espressif Systems, VID 0x303A (12346)
Product ID: 0x1001 (4097)
Interface: CDC data, interface 1; reference descriptors have bulk OUT 0x01 and bulk IN 0x81.

Driver capability: DriverKit and USB Transport
Host app capability: Communicates with Drivers (iPadOS)
Provisional app bundle ID: org.espflash.ipad
Provisional driver bundle ID: org.espflash.ipad.driver

Suggested description:
I am an independent developer creating an open-source iPadOS firmware maintenance tool for my own ESP32-S3 development board. The initial version only checks the USB serial interface and driver communication; future versions would use Espressif's documented ROM download protocol to install user-selected firmware. The driver matches the specified USB VID/PID and CDC serial data interface, not the JTAG interface. I do not own Espressif's vendor ID. Can I obtain development-only DriverKit USB Transport provisioning for this third-party hardware, and is manufacturer authorization needed? The driver and host app will be signed by the same development team.

## When Apple confirms the capabilities

1. Register explicit identifiers for the app and driver; choose different unique identifiers if the provisional IDs are unavailable and update the source consistently.
2. Enable Communicates with Drivers on the app and DriverKit plus USB Transport on the driver.
3. Register the iPad and use the same development certificate for both profiles.
4. Generate an iOS App Development profile for the app and a DriverKit Development profile for the driver.
5. Keep profiles and signing keys private. The repository is public; never commit or paste these into chat.
6. On an authorized macOS signing environment, use `python3 scripts/check_profiles.py APP.mobileprovision DRIVER.provisionprofile` as a conservative preflight. A pass is not proof that codesign or installation will succeed.
7. Prepare an appropriately signed nested bundle; validate both signatures and device eligibility before attempting installation. The iPad-only delivery method is not yet verified.

Apple references:
- https://developer.apple.com/help/account/provisioning-profiles/create-a-driverkit-development-provisioning-profile
- https://developer.apple.com/documentation/driverkit/creating-drivers-for-ipados
- https://developer.apple.com/documentation/driverkit/requesting-entitlements-for-driverkit-development
- https://developer.apple.com/help/account/reference/provisioning-with-managed-capabilities
