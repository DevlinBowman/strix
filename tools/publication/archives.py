"""Write archives with neutral ownership and verify the files by unpacking each local result."""

import gzip
import hashlib
import os
import shutil
import tarfile
from pathlib import Path
from tempfile import TemporaryDirectory


def pack(source, archive, folder):
    files = {}
    with gzip.GzipFile(filename="", fileobj=archive, mode="wb", mtime=0) as stream:
        with tarfile.open(fileobj=stream, mode="w") as package:
            for file in sorted(source.rglob("*")):
                if file.is_symlink():
                    raise ValueError(f"Refusing to package symlink {file}")
                if file.is_dir():
                    continue

                name = (Path(folder) / file.relative_to(source)).as_posix()
                entry = tarfile.TarInfo(name)
                entry.mode = 0o755 if os.access(file, os.X_OK) else 0o644
                entry.size = file.stat().st_size
                with file.open("rb") as data:
                    package.addfile(entry, data)
                files[name] = file

    return files


def package(source, archive, folder, destination):
    with archive.open("xb") as stream:
        files = pack(source, stream, folder)

    # Only unpack the exact regular files we just wrote. The caller builds
    # and runs the extracted copy to catch packaging or permission mistakes.
    with tarfile.open(archive, mode="r:gz") as bundle:
        for entry in bundle:
            original = files.pop(entry.name, None)
            if not entry.isfile() or not original:
                raise ValueError(f"Unexpected archive member {entry.name}")

            target = destination / entry.name
            target.parent.mkdir(parents=True, exist_ok=True)
            with bundle.extractfile(entry) as data, target.open("xb") as output:
                shutil.copyfileobj(data, output)

            target.chmod(entry.mode)
            if target.read_bytes() != original.read_bytes():
                raise ValueError(f"Archive mismatch for {entry.name}")

    if files:
        raise ValueError(f"Archive omitted {next(iter(files))}")
    return destination / folder


def deliver(archives, output):
    output.mkdir(parents=True, exist_ok=True)
    lines = []
    with TemporaryDirectory(dir=output) as staging:
        for archive in sorted(archives.glob("*.tar.gz")):
            shipped = Path(staging) / archive.name
            shutil.copyfile(archive, shipped)
            digest = hashlib.sha256(shipped.read_bytes()).hexdigest()
            lines.append(f"{digest}  {archive.name}\n")

        for archive in sorted(Path(staging).iterdir()):
            archive.replace(output / archive.name)
            print(output / archive.name)

        checksums = Path(staging) / "SHA256SUMS"
        checksums.write_text("".join(lines), encoding="utf-8")
        checksums.replace(output / checksums.name)
        print(output / checksums.name)
