#!/usr/bin/env python3
"""Verify M3Lib's guard cases using native test launches reported by mcpp."""

import argparse
import json
import os
from pathlib import Path
import shutil
import signal
import subprocess
import sys
import time


ROOT = Path(__file__).resolve().parents[2]
CASES = {
    "test_arithmetic": {"arithmetic-matrix-negate-min": ["--matrix-negate-min"]},
    "test_common_math": {
        f"common-{name}": [f"--{name}"]
        for name in ("scalar-clamp-reversed", "vector-clamp-reversed", "scalar-abs-min", "vector-abs-min")
    },
    "test_division_output": {
        f"division-policy-{name}": ["--policy", name]
        for name in ("vector-null", "matrix-null", "vector-bounds", "matrix-column-bounds",
                     "matrix-row-bounds", "vector-negate-min")
    },
}


def environment(overlay):
    """mcpp.launch specifies changes to the inherited environment."""
    env = os.environ.copy()
    for key, value in overlay.items():
        if os.name == "nt":
            key = key.upper()
        if value is None:
            env.pop(key, None)
        else:
            env[key] = value
    return env


def stop_tree(process):
    # A print-launch request may also be building the test and its dependencies.
    if os.name == "nt":
        taskkill = Path(os.environ["SystemRoot"]) / "System32" / "taskkill.exe"
        try:
            subprocess.run([taskkill, "/PID", str(process.pid), "/T", "/F"],
                           stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                           timeout=10, creationflags=subprocess.CREATE_NO_WINDOW)
        finally:
            if process.poll() is None:
                process.kill()
    else:
        try:
            os.killpg(process.pid, signal.SIGKILL)
        except ProcessLookupError:
            pass


def run_process(output, name, argv, cwd, overlay, timeout):
    result = dict(argv=argv, cwd=str(cwd), started=False, timedOut=False, exitCode=None, error=None)
    options = ({"creationflags": subprocess.CREATE_NO_WINDOW} if os.name == "nt"
               else {"start_new_session": True})
    start = time.monotonic()
    stdout_log = output / f"{name}.stdout.log"
    stderr_log = output / f"{name}.stderr.log"
    with stdout_log.open("wb") as stdout, stderr_log.open("wb") as stderr:
        try:
            with subprocess.Popen(argv, cwd=cwd, env=environment(overlay),
                                  stdout=stdout, stderr=stderr, **options) as process:
                result["started"] = True
                try:
                    result["exitCode"] = process.wait(timeout=timeout)
                except subprocess.TimeoutExpired:
                    result["timedOut"] = True
                    stop_tree(process)
                    result["exitCode"] = process.wait()
                except KeyboardInterrupt:
                    stop_tree(process)
                    raise
        except (OSError, ValueError, subprocess.SubprocessError) as exc:
            result["error"] = str(exc)
    result["elapsedMs"] = round((time.monotonic() - start) * 1000)
    return result


def succeeded(result, expected):
    return (result["started"] and not result["timedOut"]
            and result["error"] is None and result["exitCode"] == expected)


def request(output, name, argv, timeout, kind):
    result = run_process(output, name, argv, ROOT, {}, timeout)
    if not succeeded(result, 0):
        reason = result["error"] or ("timeout" if result["timedOut"] else f"exit {result['exitCode']}")
        raise RuntimeError(f"{name} failed ({reason}). See {output / (name + '.stderr.log')}")
    log = output / f"{name}.stdout.log"
    try:
        doc = json.loads(log.read_bytes())
    except ValueError as exc:
        raise RuntimeError(f"Expected one JSON document in {log}") from exc
    if not isinstance(doc, dict) or doc.get("schemaVersion") != 1 or doc.get("kind") != kind:
        raise RuntimeError(f"Expected {kind} schema version 1 in {log}")
    return doc


def native_launch(doc, test):
    launch = doc.get("data")
    if doc.get("kindVersion") != 1 or not isinstance(launch, dict):
        raise RuntimeError(f"Unsupported launch document for {test}")
    argv = launch.get("argv")
    if (launch.get("test") != test or launch.get("via") is not None
            or not isinstance(argv, list) or len(argv) != 1 or not isinstance(argv[0], str)
            or not isinstance(launch.get("cwd"), str) or not launch["cwd"]):
        raise RuntimeError(f"Expected a native launch of {test} without a runner or prefilled arguments")
    env = launch.get("env")
    if env is None:
        env = {}
    if not isinstance(env, dict) or any(v is not None and not isinstance(v, str) for v in env.values()):
        raise RuntimeError(f"Invalid environment overlay for {test}")
    cwd = ROOT / launch["cwd"]
    exe = cwd / argv[0]
    if not cwd.is_dir() or not exe.is_file() or exe.suffix.lower() in (".bat", ".cmd"):
        raise RuntimeError(f"Missing or invalid native executable for {test} in {cwd}: {exe}")
    return dict(executable=str(exe), cwd=cwd, env=env, configuration=launch.get("configuration"))


def verify(args, output):
    options = ["--profile", args.profile, "--strict", "--print-launch"]
    if args.toolchain:
        options.extend(["--toolchain", args.toolchain])
    if args.target:
        options.extend(["--target", args.target])
    if args.offline:
        options.append("--offline")

    timeout = args.launch_timeout_seconds
    protocol = request(output, "protocol", [args.mcpp, "--protocol-version"], timeout, "mcpp.protocol")
    if (not isinstance(protocol.get("features"), list) or "test-launch" not in protocol["features"]
            or not isinstance(protocol.get("kinds"), dict) or protocol["kinds"].get("mcpp.launch") != 1
            or not isinstance(protocol.get("mcpp"), dict)):
        raise RuntimeError("mcpp must advertise test-launch and mcpp.launch version 1")
    launches = {}
    builds = {}
    for test in CASES:
        name = f"{test}-launch"
        doc = request(output, name, [args.mcpp, "test", test, *options], timeout, "mcpp.launch")
        launch = launches[test] = native_launch(doc, test)
        log = output / f"{name}.stderr.log"
        lines = log.read_text(encoding="utf-8", errors="replace").splitlines()
        report = [line for line in lines if "Using toolchain" in line or line.lstrip().startswith("Target ")]
        builds[test] = dict(executable=launch["executable"], configuration=launch["configuration"],
                            compilerLog=log.name, toolchainReport=list(dict.fromkeys(report)))

    def check(test, name, arguments, expected):
        launch = launches[test]
        result = run_process(output, name, [launch["executable"], *arguments], launch["cwd"],
                             launch["env"], args.guard_timeout_seconds)
        passed = succeeded(result, expected)
        result.update(name=name, test=test, expectedExitCode=expected, passed=passed)
        print(f"{'PASS' if passed else 'FAIL'} {name}: exit {result['exitCode']}, expected {expected}")
        return result

    # The fixtures reject unknown arguments with 2 and return 0 only on SIGABRT.
    # Verify startup and argument routing before invoking any guard.
    controls = [check(test, f"{test}-invalid-argument-control", ["--mcpp-guard-invalid-argument"], 2)
                for test in CASES]
    cases = []
    if all(control["passed"] for control in controls):
        for test, entries in CASES.items():
            for name, arguments in entries.items():
                cases.append(check(test, name, arguments, 0))
    expected = sum(map(len, CASES.values()))
    passed = sum(case["passed"] for case in cases)
    summary = dict(
        profile=args.profile, mcpp=args.mcpp, launchOptions=options, builds=builds,
        toolchain=args.toolchain, offlineEnvironment=os.getenv("MCPP_OFFLINE"),
        mcppVersion=protocol["mcpp"].get("version"),
        expectedGuardCount=expected, runGuardCount=len(cases), passedGuardCount=passed,
        failedGuardCount=len(cases) - passed, controls=controls, cases=cases,
    )
    path = output / "summary.json"
    path.write_text(json.dumps(summary, indent=2) + "\n", encoding="utf-8")
    if passed != expected:
        raise RuntimeError(f"Guard verification failed. Inspect {path}")
    print(f"Guard verification: {passed} passed ({args.profile}). Logs: {output}")


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, allow_abbrev=False)
    parser.add_argument("--mcpp", default="mcpp", help="native mcpp executable (default: mcpp on PATH)")
    parser.add_argument("--profile", default="dev", help="mcpp profile (default: dev)")
    parser.add_argument("--toolchain", default=os.getenv("MCPP_TOOLCHAIN"), help="defaults to MCPP_TOOLCHAIN")
    parser.add_argument("--target", help="native target triple passed to mcpp test")
    parser.add_argument("--offline", action="store_true", help="pass --offline to mcpp test")
    parser.add_argument("--output-directory", type=Path, default=Path("build/mcpp-validation/guards"),
                        help="base directory for per-profile logs, relative to the project root")
    parser.add_argument("--guard-timeout-seconds", type=int, default=30, help="per control or guard (default: 30)")
    parser.add_argument("--launch-timeout-seconds", type=int, default=300, help="per mcpp call (default: 300)")
    args = parser.parse_args(argv)
    if not 1 <= args.guard_timeout_seconds <= 3600 or not 1 <= args.launch_timeout_seconds <= 7200:
        parser.error("guard timeout must be 1–3600 seconds and launch timeout must be 1–7200 seconds")
    if not args.profile or args.profile == ".." or Path(args.profile).name != args.profile:
        parser.error("profile must be a single directory name")
    mcpp = shutil.which(args.mcpp)
    if not mcpp or Path(mcpp).suffix.lower() in (".bat", ".cmd"):
        parser.error("expected a native mcpp executable on PATH or via --mcpp")
    args.mcpp = os.path.abspath(mcpp)
    output = ROOT / args.output_directory / args.profile
    try:
        output.mkdir(parents=True, exist_ok=True)
        # A failed launch must not leave an older successful summary next to new logs.
        (output / "summary.json").unlink(missing_ok=True)
        verify(args, output)
    except (OSError, RuntimeError) as exc:
        parser.exit(1, f"{exc}\n")


if __name__ == "__main__":
    sys.exit(main())
