#!/usr/bin/env python3
"""Regression tests for Tools/publish_aax_dev.py."""
from __future__ import annotations

import hashlib
import json
import sys
import tempfile
import unittest
import zipfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import publish_aax_dev as pad  # noqa: E402

VERSION = "1.7.0-beta.1"
SHA = "6cc51ec2fc415d9a4349d0a6a2161414a0221826"


def make_package(root: Path, platform: str, **overrides) -> Path:
    receipt = {
        "schema": "spectralforge.chimera.aax-development.v1",
        "platform": platform,
        "version": VERSION,
        "source_sha": SHA,
        "pace_signed": False,
        "normal_host_accepted": False,
        "release_approved": False,
    }
    receipt.update(overrides)
    folder = root / f"AAX-UNSIGNED-DEVELOPMENT-{platform}-{SHA}" / "dist-aax"
    folder.mkdir(parents=True)
    path = folder / f"SpectralForge-Chimera-{VERSION}-{SHA[:10]}-{platform}-AAX-UNSIGNED-DEVELOPMENT.zip"
    with zipfile.ZipFile(path, "w") as archive:
        archive.writestr(pad.RECEIPT, json.dumps(receipt))
        archive.writestr("README.txt", "UNSIGNED")
    digest = hashlib.sha256(path.read_bytes()).hexdigest()
    path.with_name(path.name + ".sha256").write_text(f"{digest}  {path.name}\n", encoding="utf-8")
    return path


class PublishAaxDevTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name)

    def tearDown(self):
        self.tmp.cleanup()

    def test_accepts_matching_unsigned_packages(self):
        for platform in pad.PLATFORMS:
            make_package(self.root, platform)
        found = pad.verify(self.root, VERSION, SHA)
        self.assertEqual([p.name.split("-")[5] for p in found], list(pad.PLATFORMS))

    def test_rejects_signed_or_approved_receipt(self):
        for key in ("pace_signed", "release_approved", "normal_host_accepted"):
            with self.subTest(key=key), tempfile.TemporaryDirectory() as other:
                root = Path(other)
                make_package(root, "windows", **{key: True})
                make_package(root, "macos")
                with self.assertRaises(pad.CheckError):
                    pad.verify(root, VERSION, SHA)

    def test_rejects_other_source(self):
        make_package(self.root, "windows", source_sha="0" * 40)
        make_package(self.root, "macos")
        with self.assertRaises(pad.CheckError):
            pad.verify(self.root, VERSION, SHA)

    def test_rejects_checksum_mismatch(self):
        path = make_package(self.root, "windows")
        make_package(self.root, "macos")
        path.with_name(path.name + ".sha256").write_text(f"{'0' * 64}  {path.name}\n", encoding="utf-8")
        with self.assertRaises(pad.CheckError):
            pad.verify(self.root, VERSION, SHA)

    def test_rejects_malformed_receipt_and_sidecar(self):
        path = make_package(self.root, "windows")
        make_package(self.root, "macos")
        with zipfile.ZipFile(path, "w") as archive:
            archive.writestr(pad.RECEIPT, b"\xff not json")
        digest = hashlib.sha256(path.read_bytes()).hexdigest()
        sidecar = path.with_name(path.name + ".sha256")
        sidecar.write_text(f"{digest}  {path.name}\n", encoding="utf-8")
        with self.assertRaisesRegex(pad.CheckError, "malformed"):
            pad.verify(self.root, VERSION, SHA)
        sidecar.write_bytes(b"\xff\xfe")
        with self.assertRaisesRegex(pad.CheckError, "malformed"):
            pad.verify(self.root, VERSION, SHA)
        path.write_bytes(b"not a zip")
        sidecar.write_text(f"{hashlib.sha256(b'not a zip').hexdigest()}  {path.name}\n", encoding="utf-8")
        with self.assertRaisesRegex(pad.CheckError, "readable zip"):
            pad.verify(self.root, VERSION, SHA)

    def test_rejects_missing_platform(self):
        make_package(self.root, "windows")
        with self.assertRaises(pad.CheckError):
            pad.verify(self.root, VERSION, SHA)

    def test_rejects_bad_inputs(self):
        with self.assertRaises(pad.CheckError):
            pad.notes("1.7.0", SHA)
        with self.assertRaises(pad.CheckError):
            pad.notes(VERSION, SHA[:10])

    def test_notes_state_the_limits(self):
        text = pad.notes(VERSION, SHA)
        self.assertIn("not PACE-signed", text)
        self.assertIn("Pro Tools Developer", text)
        self.assertIn(SHA, text)
        self.assertIn(f"/releases/tag/v{VERSION})", text)
        self.assertEqual(pad.tag_for(VERSION), "v1.7.0-beta.1-aax-dev")


if __name__ == "__main__":
    unittest.main()
