"""Checks that invalid packages cannot produce a flashing command."""

import hashlib
import json
from pathlib import Path
import tempfile
import unittest

from field_flasher import (SEGMENTS, POINT_IDS, flash_arguments, validate_payload,
                           generate_identity, validate_identity, parse_field_line, all_links_recent)


class PackageValidationTests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory()
        self.addCleanup(self.temporary.cleanup)
        self.directory = Path(self.temporary.name)
        self.manifest = {"profile": "field_dominion", "chip": "esp32", "identity": "nvs-v1",
                         "point_ids": list(POINT_IDS), "images": []}
        self.identity = generate_identity(self.directory, 1, 2)
        for offset, filename in SEGMENTS:
            data = (filename + " example content").encode()
            (self.directory / filename).write_bytes(data)
            self.manifest["images"].append({
                "offset": offset, "file": filename, "size": len(data),
                "sha256": hashlib.sha256(data).hexdigest(),
            })
        self.save_manifest()

    def save_manifest(self):
        (self.directory / "manifest.json").write_text(json.dumps(self.manifest), encoding="utf-8")

    def test_application_corruption_prevents_flash_even_with_same_size(self):
        firmware = self.directory / "firmware.bin"
        data = bytearray(firmware.read_bytes())
        data[0] ^= 1
        firmware.write_bytes(data)
        with self.assertRaisesRegex(ValueError, "danado"):
            flash_arguments(self.directory, "COM7", self.identity)

    def test_wrong_node_and_chip_are_rejected(self):
        for field, value in (("identity", "node2"), ("chip", "esp32s3"), ("profile", "node2_mission")):
            with self.subTest(field=field):
                original = self.manifest[field]
                self.manifest[field] = value
                self.save_manifest()
                with self.assertRaises(ValueError):
                    validate_payload(self.directory)
                self.manifest[field] = original

    def test_missing_bootloader_cannot_be_used_on_a_new_board(self):
        (self.directory / "bootloader.bin").unlink()
        with self.assertRaises(FileNotFoundError):
            flash_arguments(self.directory, "COM7", self.identity)

    def test_modified_offsets_and_paths_are_rejected_before_reading(self):
        self.manifest["images"][0]["offset"] = "0x9000"
        self.manifest["images"][0]["file"] = "../firmware.bin"
        self.save_manifest()
        with self.assertRaisesRegex(ValueError, "lista"):
            flash_arguments(self.directory, "COM7", self.identity)

    def test_flash_includes_identity_and_boot_images_without_full_erase(self):
        args = flash_arguments(self.directory, "COM19", self.identity)
        self.assertEqual(args[args.index("--port") + 1], "COM19")
        self.assertEqual(args[args.index("--chip") + 1], "esp32")
        self.assertNotIn("erase_flash", args)
        self.assertNotIn("--erase-all", args)
        self.assertEqual(args[args.index("0x9000") + 1], str(self.identity))
        for offset, filename in SEGMENTS:
            self.assertEqual(args[args.index(offset) + 1], str(self.directory / filename))

    def test_reserved_and_out_of_match_ids_cannot_be_provisioned(self):
        for identity in ((4, 4), (3, 2), (1, 0), (1, 8), (True, 2)):
            with self.subTest(identity=identity), self.assertRaises(ValueError):
                validate_identity(*identity)
        validate_identity(8, 7)

    def test_nvs_has_expected_size_and_distinct_device_identity(self):
        first = self.identity.read_bytes()
        second = generate_identity(self.directory, 2, 2).read_bytes()
        self.assertEqual(len(first), 0x5000)
        self.assertNotEqual(first, second)
        self.assertIn(b"iop-device", first)
        self.assertIn(b"node_id", first)
        self.assertIn(b"points", first)


class LinkEvidenceTests(unittest.TestCase):
    def frame(self, node, peer):
        return {"node": node, "peer": peer, "nodes": 2, "mode": 2, "revision": 1,
                "radio": 1, "rx": 5, "age": 100, "seen": 1, "health": "ON"}

    def test_tx_and_initialization_alone_never_prove_bidirectional_link(self):
        records = {(1, 2): {"frame": self.frame(1, 2), "time": 10}}
        self.assertFalse(all_links_recent(records, 2, 11))
        frame = self.frame(2, 1)
        frame["rx"] = 0
        records[(2, 1)] = {"frame": frame, "time": 10}
        self.assertFalse(all_links_recent(records, 2, 11))

    def test_both_fresh_directions_match_and_expire(self):
        records = {(a, b): {"frame": self.frame(a, b), "time": 10} for a, b in ((1, 2), (2, 1))}
        self.assertTrue(all_links_recent(records, 2, 11))
        self.assertFalse(all_links_recent(records, 2, 17))
        records[(2, 1)]["frame"]["revision"] = 2
        self.assertFalse(all_links_recent(records, 2, 11))
        records[(2, 1)]["frame"]["revision"] = 1
        records[(2, 1)]["frame"]["health"] = "OFF"
        self.assertFalse(all_links_recent(records, 2, 11))

    def test_parse_rejects_malformed_and_wrong_identity(self):
        self.assertIsNone(parse_field_line("[BT] READY"))
        self.assertIsNone(parse_field_line('[FIELD] {"node":2}'))
        frame = self.frame(1, 2)
        self.assertEqual(parse_field_line("[FIELD] " + json.dumps(frame)), frame)
        frame["peer"] = 4
        self.assertIsNone(parse_field_line("[FIELD] " + json.dumps(frame)))


if __name__ == "__main__":
    unittest.main()
