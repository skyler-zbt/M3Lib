"""Guard runner tests with benign child processes and simulated mcpp launches."""

import contextlib
import io
import json
import os
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

import guards


class GuardTests(unittest.TestCase):
    def setUp(self):
        build = guards.ROOT / "build"
        build.mkdir(exist_ok=True)
        workspace = tempfile.TemporaryDirectory(prefix="mock guards ", dir=build)
        self.addCleanup(workspace.cleanup)
        self.output = Path(workspace.name)

    def test_native_process(self):
        code = ("import os, sys; print(sys.argv[1], os.environ['EXTRA'], os.environ['KEEP']); "
                "print('REMOVE' in os.environ, file=sys.stderr); sys.exit(2)")
        with patch.dict(os.environ, {"KEEP": "present", "REMOVE": "hidden"}):
            result = guards.run_process(self.output, "probe", [sys.executable, "-B", "-c", code, "A & B"],
                                        self.output, {"EXTRA": "added", "REMOVE": None}, 10)
        self.assertTrue(guards.succeeded(result, 2))
        self.assertEqual((self.output / "probe.stdout.log").read_text().strip(), "A & B added present")
        self.assertEqual((self.output / "probe.stderr.log").read_text().strip(), "False")

    def test_start_failure_and_timeout(self):
        missing = guards.run_process(self.output, "absent", [str(self.output / "missing")], self.output, {}, 1)
        self.assertFalse(missing["started"])
        self.assertFalse(guards.succeeded(missing, 0))
        argv = [sys.executable, "-B", "-c", "import time; time.sleep(2)"]
        late = guards.run_process(self.output, "late", argv, self.output, {}, 0.05)
        self.assertTrue(late["timedOut"])
        self.assertFalse(guards.succeeded(late, 0))

    def test_malformed_protocol(self):
        for text in ('{} {}', '[]', '{"schemaVersion":2,"kind":"mcpp.protocol"}',
                     '{"schemaVersion":1,"kind":"mcpp.launch"}'):
            with self.subTest(text=text), self.assertRaises(RuntimeError):
                guards.request(self.output, "bad", [sys.executable, "-B", "-c", f"print({text!r})"],
                               10, "mcpp.protocol")

    def test_reject_non_native_launch(self):
        data = dict(test="suite", argv=[sys.executable], cwd=str(self.output))
        for change in [dict(test="other"), dict(via="runner"), dict(argv=[sys.executable, "extra"]),
                       dict(argv=["missing"]), dict(env={"KEY": []})]:
            with self.subTest(change=change), self.assertRaises(RuntimeError):
                guards.native_launch(dict(kindVersion=1, data={**data, **change}), "suite")

    def simulated_run(self, control_code=2, case_code=0):
        def fake_process(output, name, argv, cwd, overlay, timeout):
            exit_code = 0
            if name == "protocol":
                doc = dict(schemaVersion=1, kind="mcpp.protocol", features=["test-launch"],
                           kinds={"mcpp.launch": 1}, mcpp={"version": "test"})
            elif name.endswith("-launch"):
                self.assertEqual(argv[1:], ["test", name[:-7], "--profile", "release", "--strict",
                                            "--print-launch", "--toolchain", "fake", "--target",
                                            "x86_64-windows-gnu", "--offline"])
                doc = dict(schemaVersion=1, kind="mcpp.launch", kindVersion=1,
                           data=dict(test=argv[2], argv=[sys.executable], cwd=str(self.output),
                                     env={"TEST": argv[2]}))
            else:
                self.assertEqual(cwd, self.output)
                self.assertIn(overlay["TEST"], guards.CASES)
                exit_code = control_code if argv[1] == "--mcpp-guard-invalid-argument" else case_code
                doc = {}
            (output / f"{name}.stdout.log").write_text(json.dumps(doc))
            (output / f"{name}.stderr.log").write_text("Using toolchain fake\n")
            return dict(started=True, exitCode=exit_code, timedOut=False, error=None, argv=argv)

        args = ["--mcpp", sys.executable, "--output-directory", str(self.output),
                "--profile", "release", "--toolchain", "fake", "--target", "x86_64-windows-gnu", "--offline"]
        with patch.object(guards, "run_process", side_effect=fake_process), \
                contextlib.redirect_stdout(io.StringIO()), contextlib.redirect_stderr(io.StringIO()):
            if control_code == 2 and case_code == 0:
                guards.main(args)
            else:
                with self.assertRaises(SystemExit) as failed:
                    guards.main(args)
                self.assertEqual(failed.exception.code, 1)
        return json.loads((self.output / "release" / "summary.json").read_bytes())

    def test_controls_gate_all_guards(self):
        blocked = self.simulated_run(control_code=0)
        self.assertEqual(len(blocked["controls"]), 3)
        self.assertEqual(blocked["runGuardCount"], 0)
        self.assertEqual(self.simulated_run(case_code=3)["failedGuardCount"], 11)
        summary = self.simulated_run()
        self.assertEqual(summary["passedGuardCount"], 11)
        self.assertEqual(summary["cases"][-1]["argv"][1:], ["--policy", "vector-negate-min"])

    def test_failed_launch_invalidates_previous_summary(self):
        self.simulated_run()
        with patch.object(guards, "request", side_effect=RuntimeError("launch failed")), \
                contextlib.redirect_stderr(io.StringIO()), self.assertRaises(SystemExit):
            guards.main(["--mcpp", sys.executable, "--output-directory", str(self.output), "--profile", "release"])
        self.assertFalse((self.output / "release/summary.json").exists())


if __name__ == "__main__":
    unittest.main()
