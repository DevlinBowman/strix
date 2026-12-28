"""Build from a clean public snapshot and deliver only packages that pass the installation checks."""

import argparse
import platform
import shutil
import subprocess
import sys
from pathlib import Path
from tempfile import TemporaryDirectory

sys.dont_write_bytecode = True

from archives import deliver, package
from audit import Audit, check_links
from installed import check_install, exercise
from source import snapshot, standalone


ROOT = Path(__file__).resolve().parents[2]


def run(*args, cwd):
    result = subprocess.run(args, cwd=cwd, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    if result.returncode:
        print(result.stdout, file=sys.stderr)
        result.check_returncode()

    return result.stdout


def build(source, output, jobs, *options):
    generator = ["-G", "Ninja"] if shutil.which("ninja") else []
    run("cmake", "-S", source, "-B", output, *generator, *options, cwd=source)
    run("cmake", "--build", output, "--parallel", jobs, "--config", "Release", cwd=source)


def verify(work, args):
    audit = Audit([ROOT, Path.home(), work], args.forbid)
    archives = work / "archives"
    archives.mkdir()

    staged = work / "snapshot"
    snapshot(ROOT, staged, audit)
    check_links(staged)
    source = package(staged, archives / "strix-source.tar.gz", "strix", work / "checkout")

    print("Building and testing the unpacked source archive.", flush=True)
    tests = work / "test-build"
    build(source, tests, args.jobs, "-DBUILD_TESTING=ON")
    result = run("ctest", "-C", "Release", "-j", args.jobs, "--output-on-failure", cwd=tests)
    summary = next((line for line in result.splitlines() if "100% tests passed" in line), None)
    if not summary:
        raise ValueError(result)
    print(summary, flush=True)

    print("Building just the standard tools from a separate minimal tree.", flush=True)
    minimal = work / "standalone"
    standalone(staged, minimal)
    release = work / "release-build"
    build(minimal, release, args.jobs, "-C", minimal / "cmake/Publication.cmake")

    prefix = work / "stage"
    run("cmake", "--install", release, "--config", "Release", "--prefix", prefix, cwd=work)
    check_install(minimal, prefix, audit)

    platform_id = f"{platform.system().lower()}-{platform.machine().lower()}"
    tools = archives / f"strix-{platform_id}.tar.gz"
    installed = package(prefix, tools, "strix", work / "Relocated tools")
    packages = work / "Editor packages"
    package(staged / "nvim", archives / "strix.nvim.tar.gz", "strix.nvim", packages / "pack/strix/start")

    exercise(source, installed, packages, work)
    deliver(archives, args.output.resolve())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--forbid", type=Path, help="External file of private patterns, one per line")
    parser.add_argument("--jobs", type=int, default=4, help="Concurrent build and test jobs")
    parser.add_argument("--output", type=Path, default=ROOT / "build/verified", help="Package directory")
    args = parser.parse_args()
    if args.jobs < 1:
        parser.error("--jobs must be positive")
    args.jobs = str(args.jobs)

    with TemporaryDirectory(prefix="strix-check-") as work:
        verify(Path(work).resolve(), args)


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, subprocess.SubprocessError) as error:
        sys.exit(f"Publication verification failed. {error}")
