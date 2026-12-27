"""Exercise fresh clones and updates against local repositories without network access."""

import contextlib
import io
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch

import fetch


def git(directory, *args):
    result = subprocess.run(["git", "-c", "user.name=Fixture", "-c", "user.email=test@example.invalid",
                             "-c", "commit.gpgsign=false", *args],
                            cwd=directory, check=True, stdout=subprocess.PIPE, encoding="utf-8")
    return result.stdout.strip()


class FetchTests(unittest.TestCase):
    def setUp(self):
        build = Path(__file__).resolve().parents[2] / "build"
        build.mkdir(exist_ok=True)
        workspace = tempfile.TemporaryDirectory(prefix="reference controls ", dir=build)
        self.addCleanup(workspace.cleanup)
        self.source = Path(workspace.name) / "upstream"
        self.target = self.source.parent / "checkout"
        self.source.mkdir()
        git(self.source, "init", "-q")
        git(self.source, "symbolic-ref", "HEAD", "refs/heads/trunk")
        self.first = self.commit(self.source, "first")

    def commit(self, path, value):
        (path / "sample.h").write_text(value, encoding="utf-8")
        git(path, "add", "sample.h")
        git(path, "commit", "-qm", value)
        return git(path, "rev-parse", "HEAD")

    def prepare(self):
        return fetch.prepare(str(self.source), self.target, ("sample.h",))

    def test_fresh_repeat_and_new_default_branch(self):
        self.target.mkdir()
        self.assertEqual(self.prepare(), self.first)
        self.assertEqual(self.prepare(), self.first)
        second = self.commit(self.source, "second")
        self.assertEqual(self.prepare(), second)
        git(self.source, "checkout", "-qb", "next")
        latest = self.commit(self.source, "third")
        self.assertEqual(self.prepare(), latest)
        self.assertEqual((self.target / "sample.h").read_text(), "third")

    def test_detached_checkout_from_previous_helper(self):
        self.prepare()
        git(self.target, "checkout", "-q", "--detach")
        latest = self.commit(self.source, "new")
        self.assertEqual(self.prepare(), latest)
        self.assertEqual(git(self.target, "rev-parse", "--abbrev-ref", "HEAD"), "HEAD")

    def test_local_work_and_commits_survive(self):
        self.prepare()
        header = self.target / "sample.h"
        header.write_text("edited")
        with self.assertRaisesRegex(ValueError, "Local changes"):
            self.prepare()
        self.assertEqual(header.read_text(), "edited")
        local = self.commit(self.target, "local")
        with self.assertRaisesRegex(ValueError, "outside upstream"):
            self.prepare()
        self.commit(self.source, "different")
        with self.assertRaisesRegex(ValueError, "outside upstream"):
            self.prepare()
        self.assertEqual(git(self.target, "rev-parse", "HEAD"), local)
        self.assertEqual(header.read_text(), "local")

    def test_ignored_file_survives_upstream_collision(self):
        self.prepare()
        (self.target / ".git/info/exclude").write_text("extra.h\n")
        (self.target / "extra.h").write_text("local")
        (self.source / "extra.h").write_text("upstream")
        git(self.source, "add", "extra.h")
        self.commit(self.source, "new")
        with self.assertRaises(subprocess.CalledProcessError):
            self.prepare()
        self.assertEqual((self.target / "extra.h").read_text(), "local")
        self.assertEqual(git(self.target, "rev-parse", "HEAD"), self.first)

    def test_missing_upstream_header_leaves_checkout_usable(self):
        self.prepare()
        git(self.source, "mv", "sample.h", "renamed.h")
        git(self.source, "commit", "-qm", "rename")
        with self.assertRaisesRegex(ValueError, "Missing headers"):
            self.prepare()
        self.assertEqual(git(self.target, "rev-parse", "HEAD"), self.first)
        self.assertEqual((self.target / "sample.h").read_text(), "first")

    def test_wrong_root_origin_and_missing_header(self):
        self.target.mkdir()
        other = self.target / "unrelated"
        other.touch()
        with self.assertRaisesRegex(ValueError, "root of a Git checkout"):
            self.prepare()
        self.assertTrue(other.exists())
        other.unlink()
        self.prepare()
        with self.assertRaisesRegex(ValueError, "Unexpected origin"):
            fetch.prepare(str(self.target.parent), self.target, ("sample.h",))
        with self.assertRaisesRegex(ValueError, "Missing or external header"):
            fetch.prepare(str(self.source), self.target, ("missing.h",))

    def test_default_fetches_both_and_rejects_pins(self):
        with patch.object(fetch, "prepare", return_value=self.first) as prepare, \
                contextlib.redirect_stdout(io.StringIO()), contextlib.redirect_stderr(io.StringIO()):
            fetch.main([])
            self.assertEqual([call.args[1].name for call in prepare.call_args_list], ["glm", "DirectXMath"])
            for args in (["--destination", "somewhere"], ["glm", "--ref", self.first]):
                with self.assertRaises(SystemExit):
                    fetch.main(args)


if __name__ == "__main__":
    unittest.main()
