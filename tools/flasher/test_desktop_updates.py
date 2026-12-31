import hashlib
import io
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch
import zipfile

from desktop_updates import ARCHIVE, EXECUTABLE, RELEASES_URL, Release, find_release, stage_release


def published(version, *, draft=False, prerelease=False):
    tag = f"desktop-v{version}"
    return {"tag_name": tag, "draft": draft, "prerelease": prerelease,
            "assets": [{"name": ARCHIVE, "size": 20, "state": "uploaded", "digest": "sha256:" + "a" * 64,
                        "browser_download_url": f"{RELEASES_URL}/download/{tag}/{ARCHIVE}"}]}


def archive_with(files):
    output = io.BytesIO()
    with zipfile.ZipFile(output, "w") as archive:
        for path, data in files.items():
            archive.writestr(path, data)
    return output.getvalue()


class DesktopUpdateTests(unittest.TestCase):
    def test_selects_highest_compatible_stable_version(self):
        releases = [published("10.0.0", draft=True), published("9.0.0", prerelease=True),
                    published("2.9.9"), published("2.10.0"), published("2.11.0"), published("2.12.0")]
        releases[-2]["assets"][0]["digest"] = None
        releases[-1]["assets"][0]["browser_download_url"] = "https://example.net/update.zip"
        self.assertEqual(find_release(releases, "2.0.0").version, "2.10.0")
        self.assertIsNone(find_release(releases, "2.10.0"))

    def test_requires_explicit_stable_metadata_and_rejects_experimental_tags(self):
        releases = [published(f"3.0.0-{stage}.1") for stage in ("alpha", "beta", "rc")]
        for flag in ("draft", "prerelease"):
            missing_flag = published("3.0.0")
            del missing_flag[flag]
            releases.append(missing_flag)
        self.assertIsNone(find_release(releases, "2.2.0"))

    def test_stages_verified_package_and_can_retry(self):
        package = archive_with({EXECUTABLE: b"exe", "source/desktop_ui.py": b"source"})
        release = Release("2.0.1", "desktop-v2.0.1", hashlib.sha256(package).hexdigest(), len(package), "")
        with tempfile.TemporaryDirectory() as directory:
            updates = Path(directory)
            with patch("desktop_updates.github_open", side_effect=lambda *_: io.BytesIO(package)):
                for _ in range(2):
                    progress = []
                    executable = stage_release(release, updates, progress.append)
                    self.assertEqual(executable.read_bytes(), b"exe")
                    self.assertEqual(progress[-1], 100)
            self.assertEqual(len(list(updates.iterdir())), 1)

    def test_bad_digest_and_unsafe_paths_never_promote_release(self):
        package = archive_with({EXECUTABLE: b"exe", "source/../write-outside.exe": b"payload"})
        with tempfile.TemporaryDirectory() as directory:
            updates = Path(directory)
            with patch("desktop_updates.github_open", side_effect=lambda *_: io.BytesIO(package)):
                for digest, message in (("x" * 64, "SHA-256"),
                                        (hashlib.sha256(package).hexdigest(), "ruta")):
                    release = Release("2.0.1", "desktop-v2.0.1", digest, len(package), "")
                    with self.assertRaisesRegex(ValueError, message):
                        stage_release(release, updates, lambda _: None)
            self.assertEqual(list(updates.iterdir()), [])
