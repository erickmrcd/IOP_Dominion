import copy
import json
from pathlib import Path
import tempfile
import unittest

from field_flasher import generate_identity
from game_profiles import firmware_settings, preset, read_profile, validate_profile, write_profile
from profile_editor import read_number


class GameProfileTests(unittest.TestCase):
    def test_variant_round_trip_and_firmware_revision(self):
        profile = preset(2)
        profile["name"] = "Dominio nocturno · final"
        profile["rules"]["tickets"] = 176
        profile["points"] = 4
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "perfil.json"
            write_profile(path, profile)
            self.assertEqual(read_profile(path), profile)
        data = json.loads(firmware_settings(profile))
        self.assertEqual(data["config"]["active_nodes"], 4)
        self.assertEqual(data["config"]["tickets"], 176)
        renamed = dict(profile, name="Otra etiqueta")
        self.assertEqual(firmware_settings(renamed), firmware_settings(profile))
        changed = copy.deepcopy(profile)
        changed["rules"]["tickets"] = 177
        self.assertNotEqual(data["revision"], json.loads(firmware_settings(changed))["revision"])

    def test_mission_preserves_leading_zeroes_and_rejects_repeated_coordinates(self):
        profile = preset(5)
        profile["rules"]["points"][0].update(coordinates="001", password="0001")
        stored = json.loads(firmware_settings(profile))
        point = stored["config"]["mission"]["points"][0]
        self.assertEqual((point["coordinates"], point["password"]), ("001", "0001"))
        profile["rules"]["points"][1]["coordinates"] = "001"
        with self.assertRaisesRegex(ValueError, "repetidas"):
            validate_profile(profile)

    def test_wrong_schema_and_out_of_range_warning(self):
        profile = preset(1)
        profile["rules"]["warning_ms"] = 36000
        with self.assertRaisesRegex(ValueError, "aviso"):
            validate_profile(profile)
        with self.assertRaisesRegex(ValueError, "versión"):
            validate_profile(dict(preset(1), version=True))
        self.assertEqual(read_number("1,125", True), 1125)
        with self.assertRaises(ValueError):
            read_number("1,1255", True)

    def test_nvs_contains_firmware_blob_alongside_device_namespace(self):
        profile = preset(5)
        with tempfile.TemporaryDirectory() as directory:
            directory = Path(directory)
            image = generate_identity(directory, 1, 1, profile).read_bytes()
            with self.assertRaisesRegex(ValueError, "mismo número"):
                generate_identity(directory, 1, 2, profile)
        self.assertEqual(len(image), 0x5000)
        self.assertIn(b"iop-device", image)
        self.assertIn(b"iop-settings", image)
        self.assertIn(firmware_settings(profile), image)
