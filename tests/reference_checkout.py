"""Prepare a local checkout for a reference suite."""

import argparse
import re
import shutil
import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory


def prepare_reference(name: str, repository: str, default_ref: str) -> int:
    parser = argparse.ArgumentParser(description=f"Prepare {name} from {repository}")
    parser.add_argument("--ref", help=f"branch, tag or full commit ID (fresh clone default: {default_ref})")
    parser.add_argument("--destination", type=Path, help=f"destination (default: tests/third_party/{name})")
    args = parser.parse_args()
    git = shutil.which("git")
    if git is None:
        parser.error("git was not found on PATH")

    selected = args.ref or default_ref
    is_commit = re.fullmatch(r"[0-9a-fA-F]{40}|[0-9a-fA-F]{64}", selected) is not None
    destination = (args.destination or Path(__file__).parent / "third_party" / name).absolute()
    try:
        if destination.exists():
            if not (destination / ".git").exists():
                parser.error(f"destination is not a Git checkout: {destination}")
            head = subprocess.check_output([git, "-C", destination, "rev-parse", "HEAD"], text=True).strip()
            if args.ref:
                if is_commit:
                    requested = selected.lower()
                else:
                    resolved = subprocess.run(
                        [git, "-C", destination, "rev-parse", "--verify", "--end-of-options", selected + "^{commit}"],
                        capture_output=True, text=True,
                    )
                    if resolved.returncode:
                        parser.error(f"{name} at {destination} is at {head}. Requested ref {selected!r} is unavailable locally.")
                    requested = resolved.stdout.strip()
                if head != requested:
                    parser.error(f"{name} at {destination} is at {head}. Requested {selected!r} resolves to {requested}.")
            print(f"Using {name} at {destination} ({head})")
            return 0

        destination.parent.mkdir(parents=True, exist_ok=True)
        with TemporaryDirectory(dir=destination.parent, prefix=f".{destination.name}-") as staging:
            checkout = Path(staging) / "repo"
            if is_commit:
                object_format = "sha256" if len(selected) == 64 else "sha1"
                subprocess.run([git, "init", "-q", f"--object-format={object_format}", checkout], check=True)
                subprocess.run([git, "-C", checkout, "remote", "add", "origin", repository], check=True)
                subprocess.run([git, "-C", checkout, "fetch", "--depth", "1", "origin", selected], check=True)
                subprocess.run([git, "-C", checkout, "checkout", "--detach", "FETCH_HEAD"], check=True)
            else:
                subprocess.run([git, "clone", "--depth", "1", "--branch", selected, "--", repository, checkout], check=True)
            head = subprocess.check_output([git, "-C", checkout, "rev-parse", "HEAD"], text=True).strip()
            if is_commit and head != selected.lower():
                parser.error(f"Expected {selected}, but Git checked out {head}")
            checkout.rename(destination)
        print(f"Prepared {name} at {destination} ({head})")
        return 0
    except subprocess.CalledProcessError as exc:
        return exc.returncode
    except OSError as exc:
        parser.exit(1, f"{exc}\n")
