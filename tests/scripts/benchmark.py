#!/usr/bin/env python3
"""Run the Xmake regressions and a verified GLM or three-library comparison."""

import argparse
import csv
from datetime import datetime
import hashlib
import json
import math
from pathlib import Path
import platform
import shutil
from statistics import median
import subprocess
import sys
from urllib.parse import urlsplit
from uuid import uuid4


ROOT = Path(__file__).resolve().parents[2]
GLM = ROOT / "tests/third_party/glm"
DX = ROOT / "tests/third_party/DirectXMath"


def parse_options(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, allow_abbrev=False)
    parser.add_argument("comparison", choices=("glm", "threeway"))
    parser.add_argument("--count", type=int, default=4096, help="objects per batch (default 4096)")
    parser.add_argument("--samples", type=int, help="samples per case (default 7 or 12)")
    parser.add_argument("--min-sample-ms", type=float, default=12, help="calibration target (default 12 ms)")
    parser.add_argument("--cpu", type=int, default=2, help="preferred logical CPU (default 2)")
    parser.add_argument("--first", choices=("m3", "glm"), help="starting library for glm (default m3)")
    parser.add_argument("--mingw", help="MinGW installation root for Xmake")
    parser.add_argument("--jobs", type=int, help="limit parallel Xmake jobs")
    parser.add_argument("--skip-guards", action="store_true",
                        help="run only regular tests on systems with interactive abort dialogs")
    parser.add_argument("--output-directory", type=Path, help="parent directory for new reports")
    args = parser.parse_args(argv)
    if not 64 <= args.count <= 1048576:
        parser.error("--count must be in [64, 1048576]")
    if not 1 <= args.min_sample_ms <= 200:
        parser.error("--min-sample-ms must be in [1, 200]")
    if not 0 <= args.cpu <= 2147483647:
        parser.error("--cpu must be in [0, 2147483647]")
    if args.jobs is not None and args.jobs < 1:
        parser.error("--jobs must be positive")
    if args.comparison == "glm":
        args.first = args.first or "m3"
        if args.samples is None:
            args.samples = 7
        if args.samples not in range(3, 16, 2):
            parser.error("--samples must be odd and in [3, 15] for glm")
    else:
        if args.first:
            parser.error("--first only applies to glm")
        if args.samples is None:
            args.samples = 12
        if args.samples not in range(6, 61, 6):
            parser.error("--samples must be a multiple of 6 in [6, 60] for threeway")
    return args


def cases(threeway):
    for dimension in (2, 3, 4):
        for op in ("add", "subtract", "multiply", "divide", "scalar_divide",
                   "dot", "length", "distance", "normalize"):
            yield f"vec{dimension}/{op}"
    if not threeway:
        yield "vec3/add_into"
    yield from ("vec3/cross", "vec3/reflect", "vec3/refract")
    if not threeway:
        yield "vec4/chain"
    yield from ("vec4/mix", "vec4/clamp")
    if not threeway:
        yield from ("vec4/mod", "vec4/smoothstep", "vec4/sin", "vec4/atan2",
                    "vec4/pow", "vec4/exp", "vec4/log")
    yield "vec4/sqrt"
    for dimension in ((4,) if threeway else (2, 3, 4)):
        for op in ("add", "multiply", "component_multiply", "component_divide", "inverse", "try_inverse",
                   "multiply_precomputed_inverse_right", "multiply_precomputed_inverse_left",
                   "matrix_vector", "vector_matrix"):
            yield f"mat{dimension}/{op}"
    yield from ("mat4/projective_point", "mat4/direction")


def metric(row, key):
    try:
        value = float(row[key])
        if math.isfinite(value):
            return value
    except (KeyError, TypeError, ValueError):
        pass
    raise ValueError(f"Missing or invalid {key} for {row.get('case')}")


def validate(rows, raw, args):
    threeway = args.comparison == "threeway"
    expected = list(cases(threeway))
    if len(rows) != len(expected) or len(raw) != len(expected) * args.samples:
        raise ValueError(f"Expected {len(expected)} cases and {args.samples} samples per case")
    if threeway:
        libraries = ("m3", "glm", "directxmath")
        order_key = "order_0_M3_1_GLM_2_DX"
        orders = ("012", "120", "201", "210", "102", "021")
    else:
        libraries = ("m3", "glm")
        order_key = "order"
        orders = ("M3-first", "GLM-first")
        if args.first == "glm":
            orders = orders[::-1]

    repetitions = {str(1 << n) for n in range(25)}
    for index, (name, row) in enumerate(zip(expected, rows)):
        reps = row.get("repetitions")
        if (row.get("case") != name or row.get("objects") != str(args.count)
                or row.get("samples") != str(args.samples)
                or reps not in repetitions):
            raise ValueError(f"Unexpected case or configuration at row {index} (expected {name})")
        batch = raw[index * args.samples:(index + 1) * args.samples]
        for j, sample in enumerate(batch):
            if (sample.get("case") != name or sample.get("sample") != str(j)
                    or sample.get(order_key) != orders[j % len(orders)]):
                raise ValueError(f"Unexpected case, index or execution order for {name} sample {j}")
        for lib in libraries:
            times = [metric(sample, f"{lib}_ns") for sample in batch]
            middle = median(times)
            if (min(times) <= 0 or metric(row, f"{lib}_min_ns") != min(times)
                    or metric(row, f"{lib}_median_ns") != middle
                    or metric(row, f"{lib}_max_ns") != max(times)):
                raise ValueError(f"Statistics disagree with raw samples for {name} ({lib})")
            metric(row, f"{lib}_checksum")
            if lib != "glm" and not 0 <= metric(row, f"{lib}_max_scaled_error") <= 64 * 2**-23:
                raise ValueError(f"Verification error for {name} ({lib})")
            if lib != "m3" and metric(row, f"m3_over_{lib}") != metric(row, "m3_median_ns") / middle:
                raise ValueError(f"Incorrect M3/{lib} ratio for {name}")


def read_rows(path):
    with path.open(newline="", encoding="utf-8-sig") as stream:
        reader = csv.DictReader(stream, strict=True)
        fields = reader.fieldnames or []
        rows = list(reader)
        if len(fields) != len(set(fields)) or any(None in row or None in row.values() for row in rows):
            raise ValueError(f"Malformed CSV in {path}")
        return rows


def public_origin(url):
    # Keep credentials, query strings and local filesystem paths out of shared reports.
    try:
        parts = urlsplit(url)
        if parts.scheme in ("http", "https") and parts.hostname and "\\" not in parts.netloc:
            return f"{parts.scheme}://{parts.netloc.rsplit('@', 1)[-1]}{parts.path}"
    except ValueError:
        pass
    return "custom" if url else "unknown"


def repository(path):
    def git(*options):
        result = subprocess.run(["git", *options], cwd=path, stdout=subprocess.PIPE,
                                stderr=subprocess.DEVNULL, encoding="utf-8", errors="replace")
        return result.stdout.rstrip() if not result.returncode else None

    if (path / ".git").exists() and shutil.which("git"):
        top = git("rev-parse", "--show-toplevel")
        if top and Path(top).resolve() == path.resolve():
            status = git("status", "--short")
            if status is None:
                raise RuntimeError(f"Cannot read Git status for {path}")
            return (git("rev-parse", "--verify", "HEAD") or "unknown",
                    public_origin(git("remote", "get-url", "origin")), status.splitlines())
    return "unknown", "unknown", []


def cpu_name():
    if sys.platform == "win32":
        import winreg
        with winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE, r"HARDWARE\DESCRIPTION\System\CentralProcessor\0") as key:
            return winreg.QueryValueEx(key, "ProcessorNameString")[0].strip()
    cpuinfo = Path("/proc/cpuinfo")
    if cpuinfo.is_file():
        for line in cpuinfo.read_text(encoding="utf-8", errors="replace").splitlines():
            key, _, value = line.partition(":")
            if key.strip() == "model name":
                return value.strip()
    return platform.processor() or platform.machine()


def sha256(path):
    digest = hashlib.sha256()
    with path.open("rb") as source:
        for block in iter(lambda: source.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest().upper()


def source_files():
    yield ROOT / "xmake.lua"
    yield ROOT / "mcpp.toml"
    yield ROOT / "tests/xmake.lua"
    for folder in ("m3", "tests/support", "tests/regression", "tests/imports", "tests/benchmarks", "tests/scripts"):
        for path in (ROOT / folder).rglob("*"):
            if path.suffix in (".cpp", ".cppm", ".hpp", ".lua", ".py", ".toml") and path.is_file():
                yield path
    for folder in (GLM / "glm", DX / "Inc"):
        yield from (path for path in folder.rglob("*") if path.is_file())


def compile_details(output, target):
    database = json.loads((output / "compile_commands.json").read_text(encoding="utf-8-sig"))
    sources = [target + ".cpp", "benchmark_platform.cpp", "glm_reference.cppm", "reference_checks.cppm"]
    if target == "benchmark_threeway":
        sources.append("directxmath_reference.cppm")
    commands = []
    for source in sources:
        entries = [entry for entry in database if Path(entry["file"]).name == source]
        if not entries and source.endswith(".cpp"):
            raise RuntimeError(f"Missing compile command for {source}")
        # Some Xmake versions repeat module commands for every importing test.
        matching = [entry for entry in entries if f"/{target}/" in
                    (entry.get("command") or " ".join(entry.get("arguments", []))).replace("\\", "/")]
        commands.extend(matching or entries)
    compiler = "unknown"
    if commands[0].get("arguments"):
        tool = commands[0]["arguments"][0]
        options = [] if Path(tool).name.lower() in ("cl", "cl.exe") else ["--version"]
        try:
            result = subprocess.run([tool, *options], cwd=ROOT, stdout=subprocess.PIPE,
                                    stderr=subprocess.STDOUT, encoding="utf-8", errors="replace")
            if result.returncode == 0 and result.stdout.strip():
                compiler = result.stdout.strip().splitlines()[0]
        except OSError:
            pass  # Xmake may use a compiler available only inside its toolchain environment.
    return commands, compiler


def xmake(log, *arguments):
    # Xmake otherwise searches parent directories for an already configured project.
    action, *options = arguments
    with log.open("wb") as stream:
        result = subprocess.run(["xmake", action, "-P", ".", *options], cwd=ROOT,
                                stdout=stream, stderr=subprocess.STDOUT)
    if result.returncode:
        print("\n".join(log.read_text(encoding="utf-8", errors="replace").splitlines()[-45:]), file=sys.stderr)
        raise RuntimeError(f"Xmake failed. See {log}")


def prepare(output, target, args):
    jobs = [f"-j{args.jobs}"] if args.jobs else []
    options = ["--toolchain=mingw", f"--mingw={args.mingw}"] if args.mingw else []
    modes = ("release",) if args.comparison == "threeway" else ("debug", "release")
    for mode in modes:
        xmake(output / f"{mode}-config.log", "f", "-m", mode, *options)
        if mode == "release":
            xmake(output / "benchmark-build.log", "build", "-v", "-r", "--all", *jobs)
        log = output / f"{mode}-tests.log"
        groups = ["--group=regular"] if args.skip_guards else []
        xmake(log, "test", "-v", *jobs, *groups)
        for line in log.read_text(encoding="utf-8", errors="replace").splitlines():
            if "checks," in line or "tests passed" in line:
                print(line)
    xmake(output / "compile-commands.log", "project", "-k", "compile_commands", "-t", target, str(output))
    metadata = output / "target.json"
    with metadata.open("wb") as stream:
        subprocess.run(["xmake", "show", "-P", ".", "-t", target, "--format=json"],
                       cwd=ROOT, stdout=stream, check=True)
    executable = ROOT / json.loads(metadata.read_text(encoding="utf-8-sig"))["targetfile"]
    if not executable.is_file():
        raise RuntimeError(f"Missing benchmark executable {executable}")
    return executable


def summary(rows, args, cpu, compiler):
    threeway = args.comparison == "threeway"
    lines = [
        "# M3 / GLM / DirectXMath" if threeway else "# M3 / GLM",
        "",
        f"{cpu} · {compiler}",
        "",
        "Regressions: regular only (guards skipped)." if args.skip_guards else "Regressions: regular and guards.",
        "",
        f"Each time is the median nanoseconds per object for batches of {args.count} objects over {args.samples} samples.",
        "A ratio above 1 means M3 took longer. See tests/benchmarks/README.md for inputs and measurement limits.",
        "In try_inverse rows only M3 performs checked inversion. Reference libraries time ordinary inversion.",
        "",
    ]
    if threeway:
        lines.extend(["| Case | M3 ns | GLM ns | DirectXMath ns | M3/GLM | M3/DirectXMath |",
                      "|---|---:|---:|---:|---:|---:|"])
    else:
        lines.extend(["| Case | M3 ns | GLM ns | M3/GLM |", "|---|---:|---:|---:|"])
    libraries = ("m3", "glm", "directxmath") if threeway else ("m3", "glm")
    for row in rows:
        cells = [row["case"]]
        cells.extend(f"{metric(row, lib + '_median_ns'):.3f}" for lib in libraries)
        cells.extend(f"{metric(row, 'm3_over_' + lib):.2f}" for lib in libraries[1:])
        lines.append("| " + " | ".join(cells) + " |")
    return "\n".join(lines) + "\n"


def run(args):
    for header in (GLM / "glm/glm.hpp", DX / "Inc/DirectXMath.h", DX / "Inc/DirectXMathVector.inl"):
        if not header.is_file():
            raise RuntimeError(f"Missing {header}. Run python tests/scripts/fetch.py first.")
    target = "benchmark_" + args.comparison
    parent = args.output_directory or Path("build") / (args.comparison + "-comparison")
    output = ROOT / parent / f"{datetime.now():%Y%m%d-%H%M%S}-{uuid4().hex}"
    output.mkdir(parents=True)
    print(f"Saving {target} run in {output}", flush=True)
    executable = prepare(output, target, args)
    commands, compiler = compile_details(output, target)
    options = ["--count", str(args.count), "--samples", str(args.samples), "--cpu", str(args.cpu),
               "--min-ms", str(args.min_sample_ms), "--raw-output", "samples.csv"]
    if args.first:
        options.extend(["--first", args.first])
    diagnostics = output / "benchmark-environment.txt"
    results = output / "results.csv"
    with results.open("wb") as stdout, diagnostics.open("wb") as stderr:
        # A relative sample path also works when the report directory needs Unicode on Windows.
        result = subprocess.run([executable, *options], cwd=output, stdout=stdout, stderr=stderr)
    environment = diagnostics.read_text(encoding="utf-8", errors="replace")
    if result.returncode:
        raise RuntimeError(f"Benchmark failed with exit code {result.returncode}.\n{environment}")
    rows = read_rows(results)
    validate(rows, read_rows(output / "samples.csv"), args)
    cpu = cpu_name()
    report = {
        "timestamp": datetime.now().astimezone().isoformat(),
        "cpu": cpu,
        "os": platform.platform(),
        "compiler": compiler,
        "benchmark_environment": environment.splitlines(),
        "benchmark_arguments": options,
        "benchmark_sha256": sha256(executable),
        "compile_commands": commands,
        "source_sha256": [{"path": path.relative_to(ROOT).as_posix(), "sha256": sha256(path)}
                          for path in sorted(source_files())],
        "count": args.count,
        "samples": args.samples,
        "minimum_sample_ms": args.min_sample_ms,
        "guards_skipped": args.skip_guards,
        "performance_cases": len(rows),
    }
    for name, path in (("m3", ROOT), ("glm", GLM), ("directxmath", DX)):
        head, origin, status = repository(path)
        report[name + "_git_head"] = head
        report[name + "_worktree_status"] = status
        if name != "m3":
            report[name + "_origin"] = origin
    (output / "environment.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    temporary = output / "summary.tmp"
    temporary.write_text(summary(rows, args, cpu, compiler), encoding="utf-8")
    temporary.replace(output / "summary.md")
    print(f"Completed {len(rows)} performance cases in {output}")


if __name__ == "__main__":
    try:
        run(parse_options())
    except (OSError, RuntimeError, ValueError, KeyError, csv.Error, subprocess.CalledProcessError) as error:
        sys.exit(f"Error: {error}")
