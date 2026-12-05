import datetime as dt
import unittest
from check_profiles import check, APP_ID, DRIVER_ID, DRIVER, USB, CLIENT

def profile(bundle, capabilities):
    return {
        "TeamIdentifier": ["TESTTEAM"],
        "ApplicationIdentifierPrefix": ["TESTTEAM"],
        "ProvisionedDevices": ["test-device"],
        "DeveloperCertificates": [b"test-cert"],
        "ExpirationDate": dt.datetime(2099, 1, 1),
        "Entitlements": {
            "application-identifier": "TESTTEAM." + bundle,
            "com.apple.developer.team-identifier": "TESTTEAM",
            "get-task-allow": True,
            **capabilities
        }
    }

class Tests(unittest.TestCase):
    def setUp(self):
        self.app = profile(APP_ID, {CLIENT: True})
        self.driver = profile(DRIVER_ID, {DRIVER: True, USB: [{"idVendor": 0x303A, "idProduct": 0x1001}]})

    def test_good(self):
        self.assertEqual(check(self.app, self.driver), [])

    def test_wrong_vendor(self):
        self.driver["Entitlements"][USB][0]["idVendor"] = 1
        self.assertTrue(any("USB permission" in x for x in check(self.app, self.driver)))

    def test_missing_client(self):
        self.app["Entitlements"].pop(CLIENT)
        self.assertTrue(any("communicates-with-drivers" in x for x in check(self.app, self.driver)))

    def test_wrong_device(self):
        self.driver["ProvisionedDevices"] = ["other-device"]
        self.assertTrue(any("common registered" in x for x in check(self.app, self.driver)))

    def test_expired(self):
        self.driver["ExpirationDate"] = dt.datetime(2000, 1, 1)
        self.assertTrue(any("expired" in x for x in check(self.app, self.driver)))

if __name__ == "__main__":
    unittest.main()
