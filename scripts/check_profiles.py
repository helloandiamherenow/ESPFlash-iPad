#!/usr/bin/env python3
"""Offline preflight for two Apple-signed provisioning profiles (macOS only for CMS decoding).
No secrets or device identifiers are printed. This does not sign or install an app.
"""
import argparse
import datetime as dt
import plistlib
import subprocess
import sys

APP_ID = "org.espflash.ipad"
DRIVER_ID = APP_ID + ".driver"
DRIVER = "com.apple.developer.driverkit"
USB = DRIVER + ".transport.usb"
CLIENT = DRIVER + ".communicates-with-drivers"

def decode(path):
    return plistlib.loads(subprocess.check_output(["security", "cms", "-D", "-i", path], stderr=subprocess.DEVNULL))

def check(app, driver, app_id=APP_ID, driver_id=DRIVER_ID):
    errors = []
    teams = []
    for label, profile, bundle in [("App", app, app_id), ("Driver", driver, driver_id)]:
        ent = profile.get("Entitlements", {})
        team = ent.get("com.apple.developer.team-identifier")
        if not team or team not in profile.get("TeamIdentifier", []):
            errors.append(label + ": missing or inconsistent team identifier")
        teams.append(team)
        app_identifier = ent.get("application-identifier", ent.get("com.apple.application-identifier"))
        prefixes = profile.get("ApplicationIdentifierPrefix", [])
        if app_identifier not in [prefix + "." + bundle for prefix in prefixes]:
            errors.append(label + ": explicit bundle identifier does not match")
        expiry = profile.get("ExpirationDate")
        if not isinstance(expiry, dt.datetime):
            errors.append(label + ": no valid expiry date")
        elif expiry.replace(tzinfo=dt.timezone.utc) <= dt.datetime.now(dt.timezone.utc):
            errors.append(label + ": expired provisioning profile")
        if not profile.get("ProvisionedDevices"):
            errors.append(label + ": no registered test devices; expected development provisioning")
        if ent.get("get-task-allow") is not True and ent.get("com.apple.security.get-task-allow") is not True:
            errors.append(label + ": not a development profile")
    if teams[0] != teams[1]:
        errors.append("App and driver must use the same signing team")
    if not set(app.get("ProvisionedDevices", [])) & set(driver.get("ProvisionedDevices", [])):
        errors.append("No common registered test device")
    if not set(app.get("DeveloperCertificates", [])) & set(driver.get("DeveloperCertificates", [])):
        errors.append("No common development signing certificate")
    if app.get("Entitlements", {}).get(CLIENT) is not True:
        errors.append("App: missing communicates-with-drivers entitlement")
    driver_ent = driver.get("Entitlements", {})
    if driver_ent.get(DRIVER) is not True:
        errors.append("Driver: missing DriverKit entitlement")
    devices = driver_ent.get(USB, [])
    # Conservative preflight: an entry must explicitly authorize the Espressif VID.
    # Vendor-only authorization is accepted; a product list must contain our PID.
    def permits(entry):
        if not isinstance(entry, dict) or entry.get("idVendor") != 0x303A:
            return False
        if "idProductMask" in entry:
            return False  # require manual review of masks
        if "idProduct" in entry and entry["idProduct"] != 0x1001:
            return False
        if "idProductArray" in entry and 0x1001 not in entry["idProductArray"]:
            return False
        for key, value in entry.items():
            if key in ("idVendor", "idProduct", "idProductArray"):
                continue
            if key not in {"bConfigurationValue", "bInterfaceNumber", "bInterfaceClass"}:
                return False  # conservative; additional restrictions need review
            if value != {"bConfigurationValue": 1, "bInterfaceNumber": 1, "bInterfaceClass": 10}[key]:
                return False
        return True
    if not isinstance(devices, list) or not any(permits(x) for x in devices):
        errors.append("Driver: USB permission for 303A:1001 missing or requires manual review")
    return errors

def main():
    p = argparse.ArgumentParser()
    p.add_argument("app_profile")
    p.add_argument("driver_profile")
    p.add_argument("--app-id", default=APP_ID)
    p.add_argument("--driver-id", default=DRIVER_ID)
    args = p.parse_args()
    try:
        errors = check(decode(args.app_profile), decode(args.driver_profile), args.app_id, args.driver_id)
    except (OSError, ValueError, subprocess.CalledProcessError, plistlib.InvalidFileException):
        print("Could not decode profiles. Use original Apple-issued profiles on macOS.", file=sys.stderr)
        return 2
    for error in errors:
        print("FAIL:", error)
    if errors:
        return 1
    print("PASS: profile preflight only; signature, exact entitlement coverage, installation and runtime remain unverified.")
    return 0

if __name__ == "__main__":
    sys.exit(main())
