"""Prepare a local checkout for a reference suite."""

import argparse
import re
import shutil
import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory


def _clone_commit(git: str, repository: str, commit: str, destination: Path) -> None:
    options = subprocess.run([git, "clone", "-h"], stdout=subprocess.PIPE, stderr=subprocess.STDOUT).stdout
    if b"--revision" in options or b"--[no-]revision" in options:
        subprocess.run([git, "clone", "--depth", "1", "--revision", commit, "--", repository, destination], check=True)
        return

    # On older Git, fetch the pinned commit before creating the working tree.
    with TemporaryDirectory(dir=destination.parent) as staging:
        object_format = "sha256" if len(commit) == 64 else "sha1"
        subprocess.run([git, "init", "-q", "--bare", f"--object-format={object_format}", staging], check=True)
        subprocess.run([git, "-C", staging, "fetch", "--depth", "1", "--", repository, commit], check=True)
        subprocess.run([git, "-C", staging, "update-ref", "--no-deref", "HEAD", commit], check=True)
        subprocess.run([git, "clone", "--no-local", "--depth", "1", "--", staging, destination], check=True)
        subprocess.run([git, "-C", destination, "remote", "set-url", "origin", repository], check=True)


def prepare_reference(name: str, repository: str, default_ref: str, headers: tuple[str, ...]) -> int:
    parser = argparse.ArgumentParser(description=f"Prepare {name} from {repository}")
    parser.add_argument("--ref", default=default_ref, help=f"branch, tag or full commit ID (default: {default_ref})")
    parser.add_argument("--repository", default=repository, help="explicit Git mirror URL or local path")
    parser.add_argument("--allow-dirty", action="store_true", help="accept and report local changes")
    parser.add_argument("--destination", type=Path, help=f"destination (default: tests/third_party/{name})")
    args = parser.parse_args()
    git = shutil.which("git")
    if git is None:
        parser.error("git was not found on PATH")
    selected = args.ref
    if not selected.strip() or selected.startswith("-"):
        parser.error("expected a nonempty --ref that does not start with '-'")
    if not args.repository.strip() or args.repository.startswith("-"):
        parser.error("invalid repository")
    is_commit = re.fullmatch(r"[0-9a-fA-F]{40}|[0-9a-fA-F]{64}", selected) is not None
    destination = (args.destination or Path(__file__).parent / "third_party" / name).resolve()

    def query(*options: str) -> str:
        return subprocess.check_output([git, "-C", destination, *options], text=True).strip()

    try:
        source = args.repository
        if Path(source).is_dir():
            source = str(Path(source).resolve())
        reuse = destination.exists() and (not destination.is_dir() or any(destination.iterdir()))
        if not reuse:
            destination.parent.mkdir(parents=True, exist_ok=True)
            if is_commit:
                _clone_commit(git, source, selected.lower(), destination)
            else:
                subprocess.run([git, "clone", "--depth", "1", "--branch", selected,
                                "--", source, destination], check=True)
        if not (destination / ".git").exists() or Path(query("rev-parse", "--show-toplevel")).resolve() != destination:
            parser.error(f"expected the root of a Git checkout: {destination}")
        origin = query("config", "--get", "remote.origin.url")
        if origin.rstrip("/").removesuffix(".git") != source.rstrip("/").removesuffix(".git"):
            parser.error(f"unexpected origin for {name}. Use --repository for an intentional mirror.")
        head = query("rev-parse", "HEAD")
        if is_commit:
            requested = selected.lower()
        else:
            try:
                requested = query("rev-parse", "--verify", "--end-of-options", selected + "^{commit}")
            except subprocess.CalledProcessError:
                parser.error(f"requested ref {selected!r} unavailable locally")
        if head != requested:
            parser.error(f"{name} at {destination} is at {head}. Requested {selected!r} resolves to {requested}.")
        for header in headers:
            path = destination / header
            if not path.is_file() or destination not in path.resolve().parents:
                parser.error(f"missing or external header: {path}")
        dirty = bool(query("status", "--porcelain", "--untracked-files=all"))
        if dirty and not args.allow_dirty:
            parser.error(f"local changes in {destination}. Use --allow-dirty to keep and test them.")
        print(f"{'Using' if reuse else 'Prepared'} {name} at {destination} ({head}, "
              f"{'mirror' if args.repository != repository else 'upstream'}, {'dirty' if dirty else 'clean'})")
        return 0
    except subprocess.CalledProcessError as exc:
        return exc.returncode
    except OSError as exc:
        parser.exit(1, f"{exc}\n")
