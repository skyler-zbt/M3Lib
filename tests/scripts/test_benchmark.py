"""Offline benchmark controls. No compiler, Xmake or reference checkout is needed."""

import contextlib
import csv
import io
import json
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch

import benchmark


def fixture(args):
    threeway = args.comparison == "threeway"
    if threeway:
        order = "order_0_M3_1_GLM_2_DX"
        sequence = ("012", "120", "201", "210", "102", "021")
        times = (6, 2, 3, 1, 5, 4)
        libraries = {"m3": 2, "glm": 1, "directxmath": 4}
    else:
        order = "order"
        sequence = ("M3-first", "GLM-first", "M3-first")
        if args.first == "glm":
            sequence = ("GLM-first", "M3-first", "GLM-first")
        times = (2, 3, 1)
        libraries = {"m3": 2, "glm": 1}
    rows, raw = [], []
    for name in benchmark.cases(threeway):
        row = {"case": name, "objects": "64", "repetitions": "1024", "samples": str(len(times))}
        for lib, scale in libraries.items():
            row[f"{lib}_min_ns"] = str(scale)
            row[f"{lib}_median_ns"] = str(scale * (3.5 if threeway else 2))
            row[f"{lib}_max_ns"] = str(scale * len(times))
            row[f"{lib}_checksum"] = "123"
            if lib != "glm":
                row[f"{lib}_max_scaled_error"] = "0"
            if lib != "m3":
                row[f"m3_over_{lib}"] = str(2 / scale)
        rows.append(row)
        for i, time in enumerate(times):
            sample = {"case": name, "sample": str(i), order: sequence[i]}
            sample.update({lib + "_ns": str(scale * time) for lib, scale in libraries.items()})
            raw.append(sample)
    return rows, raw


class BenchmarkTests(unittest.TestCase):
    def setUp(self):
        build = benchmark.ROOT / "build"
        build.mkdir(exist_ok=True)
        workspace = tempfile.TemporaryDirectory(prefix="benchmark controls ", dir=build)
        self.addCleanup(workspace.cleanup)
        self.root = Path(workspace.name)

    def test_cli(self):
        self.assertEqual(benchmark.parse_options(["glm"]).samples, 7)
        self.assertEqual(benchmark.parse_options(["threeway"]).samples, 12)
        for command in ("glm --samples 4", "threeway --samples 7", "threeway --first glm",
                        "glm --count 63", "glm --min-sample-ms nan", "glm --cpu -1", "glm --jobs 0"):
            with self.subTest(command=command), self.assertRaises(SystemExit) as failure:
                with contextlib.redirect_stderr(io.StringIO()):
                    benchmark.parse_options(command.split())
            self.assertEqual(failure.exception.code, 2)

    def test_case_lists_orders_and_medians(self):
        for options, count in (("glm --samples 3", 74), ("glm --samples 3 --first glm", 74),
                               ("threeway --samples 6", 45)):
            with self.subTest(options=options):
                args = benchmark.parse_options([*options.split(), "--count", "64"])
                rows, raw = fixture(args)
                self.assertEqual(len({row["case"] for row in rows}), count)
                benchmark.validate(rows, raw, args)
                summary = benchmark.summary(rows, args, "CPU", "Compiler")
                self.assertIn("| mat4/direction |", summary)
                self.assertEqual("M3/DirectXMath" in summary, count == 45)

    def test_corrupt_report(self):
        args = benchmark.parse_options(["threeway", "--count", "64", "--samples", "6"])
        rows, raw = fixture(args)
        with self.assertRaises(ValueError):
            benchmark.validate(rows, raw[:-1], args)
        for record, field, value in (
            (rows[0], "case", "wrong"), (rows[0], "repetitions", "3"),
            (rows[0], "objects", "128"), (rows[0], "samples", "12"),
            (rows[0], "m3_median_ns", "6"), (rows[0], "directxmath_checksum", "nan"),
            (rows[0], "m3_over_glm", "1"), (rows[0], "directxmath_max_scaled_error", "0.01"),
            (raw[0], "order_0_M3_1_GLM_2_DX", "120"), (raw[0], "sample", "1"),
            (raw[0], "m3_ns", "inf"), (raw[0], "glm_ns", "0"),
        ):
            with self.subTest(field=field):
                original = record[field]
                record[field] = value
                with self.assertRaises(ValueError):
                    benchmark.validate(rows, raw, args)
                record[field] = original

    def test_csv_shape(self):
        path = self.root / "samples.csv"
        for content in ("a,a\n1,2", "a,b\n1", "a,b\n1,2,3"):
            path.write_text(content, encoding="utf-8")
            with self.assertRaises(ValueError):
                benchmark.read_rows(path)

    def test_report_publication(self):
        args = benchmark.parse_options(["glm", "--samples", "3", "--count", "64", "--first", "glm"])
        glm, dx = self.root / "glm", self.root / "dx"
        executable = self.root / "benchmark_glm"
        for path in (executable, self.root / "xmake.lua", self.root / "mcpp.toml", self.root / "tests/xmake.lua",
                     glm / "glm/glm.hpp", dx / "Inc/DirectXMath.h", dx / "Inc/DirectXMathVector.inl"):
            path.parent.mkdir(exist_ok=True, parents=True)
            path.touch()
        rows, raw = fixture(args)
        modes = []

        def encode(records):
            stream = io.StringIO()
            writer = csv.DictWriter(stream, fieldnames=records[0].keys())
            writer.writeheader()
            writer.writerows(records)
            return stream.getvalue().encode("utf-8")

        def fake_process(argv, *, cwd, stdout, stderr=None, check=False):
            if argv[0] == executable:
                self.assertEqual(argv[-2:], ["--first", "glm"])
                (cwd / argv[argv.index("--raw-output") + 1]).write_bytes(encode(raw))
                stdout.write(encode(rows))
                stderr.write(b"objects=64\n")
            else:
                self.assertEqual(argv[0], "xmake")
                self.assertEqual(argv[2:4], ["-P", "."])
                self.assertEqual(cwd, self.root)
                if argv[1] == "f":
                    modes.append(argv[argv.index("-m") + 1])
                elif argv[1] == "test":
                    self.assertEqual("--group=regular" in argv, args.skip_guards)
                elif argv[1] == "project":
                    commands = [{"file": f"tests/benchmarks/{name}.cpp", "command": "c++"}
                                for name in ("benchmark_glm", "benchmark_platform")]
                    (Path(argv[-1]) / "compile_commands.json").write_text(json.dumps(commands), encoding="utf-8")
                elif argv[1] == "show":
                    stdout.write(b'{"targetfile":"benchmark_glm"}')
            return subprocess.CompletedProcess(argv, 0)

        with patch.multiple(benchmark, ROOT=self.root, GLM=glm, DX=dx), \
                patch.object(subprocess, "run", fake_process), \
                patch.object(benchmark.platform, "platform", return_value="Test OS"), \
                patch.object(benchmark, "cpu_name", return_value="Test CPU"), \
                contextlib.redirect_stdout(io.StringIO()):
            benchmark.run(args)
            self.assertEqual(modes, ["debug", "release"])
            args.skip_guards = True
            raw[0]["order"] = "M3-first"
            with self.assertRaisesRegex(ValueError, "execution order"):
                benchmark.run(args)
        reports = self.root / "build/glm-comparison"
        self.assertEqual(len(list(reports.glob("*/results.csv"))), 2)
        summary, = reports.glob("*/summary.md")
        info = json.loads((summary.parent / "environment.json").read_text(encoding="utf-8"))
        self.assertEqual(info["performance_cases"], 74)
        self.assertFalse(info["guards_skipped"])
        self.assertEqual(info["benchmark_environment"], ["objects=64"])

    def test_redact_origins(self):
        url = "https://user:private@example.org:8080/repo.git?token=secret#part"
        self.assertEqual(benchmark.public_origin(url), "https://example.org:8080/repo.git")
        self.assertEqual(benchmark.public_origin("file:///home/user/repo.git"), "custom")
        self.assertEqual(benchmark.public_origin("git@example.org:private/repo"), "custom")


if __name__ == "__main__":
    unittest.main()
