#!/usr/bin/env python3
"""Fetch the current default branch of one or both reference libraries."""

import argparse
from pathlib import Path
import subprocess


THIRD_PARTY = Path(__file__).resolve().parents[1] / "third_party"
REFERENCES = {
    "glm": (
        "glm",
        "https://github.com/g-truc/glm.git",
        ("glm/glm.hpp", "glm/ext/matrix_integer.hpp", "glm/gtc/quaternion.hpp"),
    ),
    "directxmath": (
        "DirectXMath",
        "https://github.com/microsoft/DirectXMath.git",
        ("Inc/DirectXMath.h", "Inc/DirectXMathVector.inl", "Inc/DirectXMathMatrix.inl",
         "Inc/DirectXMathMisc.inl", "Inc/DirectXMathConvert.inl"),
    ),
}


def repository_id(url):
    if Path(url).is_dir():
        return Path(url).resolve()
    return url.rstrip("/").removesuffix(".git")


def prepare(repository, destination, headers):
    destination = destination.resolve()

    def git(*args):
        result = subprocess.run(["git", *args], cwd=destination, check=True,
                                stdout=subprocess.PIPE, encoding="utf-8")
        return result.stdout.strip()

    def check_clean():
        if git("status", "--porcelain", "--untracked-files=all"):
            raise ValueError(f"Local changes in {destination}. Save them before updating.")

    new = not destination.exists() or (destination.is_dir() and not any(destination.iterdir()))
    if new:
        destination.parent.mkdir(parents=True, exist_ok=True)
        subprocess.run(["git", "clone", "--depth", "1", "--no-local", "--",
                        repository, destination], check=True)

    if not (destination / ".git").exists() or Path(git("rev-parse", "--show-toplevel")).resolve() != destination:
        raise ValueError(f"Expected the root of a Git checkout at {destination}")
    if repository_id(git("config", "--get", "remote.origin.url")) != repository_id(repository):
        raise ValueError(f"Unexpected origin for {destination}. Use --repository for a mirror.")
    check_clean()
    if not new:
        # Ask the remote for HEAD every time, even for detached or shallow checkouts.
        git("fetch", "--no-tags", "origin", "HEAD")
        latest = git("rev-parse", "--verify", "FETCH_HEAD^{commit}")
        if git("rev-parse", "HEAD") != latest:
            # A local commit ahead of upstream would also make 'merge --ff-only' succeed.
            if git("rev-list", "--max-count=1", "HEAD", "--not", latest):
                raise ValueError(f"{destination} has commits outside upstream HEAD. Refusing to overwrite them.")
            files = git("ls-tree", "-r", "--name-only", latest, "--", *headers).splitlines()
            missing = set(headers).difference(files)
            if missing:
                raise ValueError(f"Missing headers at upstream HEAD: {', '.join(sorted(missing))}")
            git("merge", "--ff-only", "--no-edit", "--no-overwrite-ignore", latest)
            check_clean()
        if git("rev-parse", "HEAD") != latest:
            raise ValueError(f"Failed to update {destination} to upstream HEAD")

    for header in headers:
        path = destination / header
        if not path.is_file() or destination not in path.resolve().parents:
            raise ValueError(f"Missing or external header: {path}")
    return git("rev-parse", "--verify", "HEAD")


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, allow_abbrev=False)
    parser.add_argument("library", nargs="?", choices=REFERENCES, help="default: update both")
    parser.add_argument("--repository", help="mirror URL or local Git path for the selected library")
    parser.add_argument("--destination", type=Path, help="override the selected library's checkout path")
    args = parser.parse_args(argv)
    if not args.library and (args.repository is not None or args.destination):
        parser.error("select glm or directxmath to override the repository or destination")
    if args.repository is not None and (not args.repository.strip() or args.repository.startswith("-")):
        parser.error("invalid repository")

    for key in ([args.library] if args.library else REFERENCES):
        name, upstream, headers = REFERENCES[key]
        destination = args.destination or THIRD_PARTY / name
        try:
            head = prepare(args.repository or upstream, destination, headers)
        except subprocess.CalledProcessError as exc:
            parser.exit(1, f"{name}: Git failed with exit code {exc.returncode}.\n")
        except (OSError, ValueError) as exc:
            parser.exit(1, f"{name}: {exc}\n")
        print(f"{name}  {head}  {destination.resolve()}", flush=True)


if __name__ == "__main__":
    main()
