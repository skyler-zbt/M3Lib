"""Offline controls for the checkout helper. Run with Python from the repository root."""

import contextlib
import io
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

from reference_checkout import prepare_reference


class CheckoutTests(unittest.TestCase):
    def setUp(self):
        workspace = tempfile.TemporaryDirectory()
        self.addCleanup(workspace.cleanup)
        self.source = Path(workspace.name) / "source"
        self.target = self.source.parent / "checkout"
        self.source.mkdir()
        subprocess.run(["git", "init", "-q", self.source], check=True)
        (self.source / "sample.h").write_text("original")
        subprocess.run(["git", "-C", self.source, "add", "sample.h"], check=True)
        subprocess.run(["git", "-C", self.source, "-c", "user.name=Fixture",
                        "-c", "user.email=fixture@example.invalid", "-c", "commit.gpgsign=false",
                        "commit", "-qm", "fixture"], check=True)
        self.head = subprocess.check_output(["git", "-C", self.source, "rev-parse", "HEAD"], text=True).strip()

    def prepare(self, *arguments):
        with patch.object(sys, "argv", ["check", "--destination", str(self.target), *arguments]):
            with contextlib.redirect_stderr(io.StringIO()):
                return prepare_reference("sample", str(self.source), self.head, ("sample.h",))

    def reject(self, *arguments):
        with self.assertRaises(SystemExit) as error:
            self.prepare(*arguments)
        self.assertEqual(error.exception.code, 2)

    def test_pin_and_empty_directory(self):
        self.target.mkdir()
        self.assertEqual(self.prepare(), 0)
        self.assertEqual(self.prepare(), 0)
        self.reject("--ref", "")
        self.reject("--ref", "0" * len(self.head))
        self.reject("--repository", str(self.source.parent))
        self.assertEqual((self.target / "sample.h").read_text(), "original")

    def test_changes_and_missing_header(self):
        self.assertEqual(self.prepare(), 0)
        header = self.target / "sample.h"
        header.write_text("edited")
        self.reject()
        self.assertEqual(self.prepare("--allow-dirty"), 0)
        self.assertEqual(header.read_text(), "edited")
        header.unlink()
        self.reject("--allow-dirty")

    def test_wrong_directory(self):
        self.target.mkdir()
        (self.target / "other").touch()
        self.reject()
        self.assertTrue((self.target / "other").exists())


if __name__ == "__main__":
    unittest.main()
