"""Exercise the installed CLI and a standalone Neovim package from an external project."""

import os
import shutil
import subprocess


def check_install(source, prefix, audit):
    commands = {"bin/strix", "bin/strix-editor"}
    definitions = prefix / "share/strix"
    files = set()

    for path in prefix.rglob("*"):
        if path.is_symlink():
            raise ValueError(f"Unexpected installed symlink {path}")
        if path.is_dir():
            continue

        name = path.relative_to(prefix).as_posix()
        files.add(name)
        content = path.read_bytes()
        audit.check(name, content)
        if name in commands:
            continue

        if definitions not in path.parents:
            raise ValueError(f"Unexpected installed file {name}")
        original = source / path.relative_to(definitions)
        if original.read_bytes() != content:
            raise ValueError(f"Installed definition differs from source at {name}")

    missing = commands - files
    if missing:
        raise ValueError(f"Missing tools {missing}")
    if not (definitions / "src/language/native.strix").is_file():
        raise ValueError("Missing native declarations")

    print(f"Checked both executables and {len(files) - len(commands)} definition files.", flush=True)


def fixture(source, root):
    project = root / "Author projects/Example"
    (project / "actors").mkdir(parents=True)
    (project / "strix.project").write_text(":: Example ^Project\n", encoding="utf-8")

    duel = source / "tests/fixtures/duel"
    shutil.copyfile(duel / "players.strix", project / "actors/players.strix")
    shutil.copyfile(duel / "duel.strix", project / "duel.strix")
    return project


def exercise(source, installed, packages, work):
    project = fixture(source, work)
    home = work / "Home"
    home.mkdir()
    env = {**os.environ, "HOME": str(home), "PATH": str(installed / "bin") + os.pathsep + os.defpath}
    for name in ("XDG_CONFIG_HOME", "XDG_DATA_HOME", "XDG_STATE_HOME", "XDG_CACHE_HOME"):
        env.pop(name, None)

    def cli(*args, query="", expected):
        result = subprocess.run(
            ["strix", *args], cwd=project / "actors", env=env, timeout=15,
            input=query + "\nquit\n", text=True, stdout=subprocess.PIPE, check=True,
        )
        if any(text not in result.stdout for text in expected):
            raise ValueError(f"Unexpected installed CLI output for {args}\n{result.stdout}")

    cli("--help", expected=["--show-project"])
    cli("--show-project", expected=["Example", "players.strix", "duel.strix", "strix.project"])
    cli(query="Hit Ada\n@Ada.Life", expected=["@Ada.Life : 5"])
    cli("--no-universe", "players.strix", query="@Ada.Life", expected=["@Ada.Life : 10"])

    contracts = installed / "share/strix"
    cli("--show-project", contracts, expected=["Contracts", "native.strix", "strata.strix"])
    native = contracts / "src/language/native.strix"
    cli(native, query="@Zones", expected=[":: Zones ^CollectionPolicy"])
    print("Relocated CLI passed project discovery, native loading and execution.", flush=True)

    index = subprocess.run(
        ["strix-editor", "duel.strix"], cwd=project, env=env, timeout=15,
        input=b"", stdout=subprocess.PIPE, check=True,
    )
    if os.fsencode(native) not in index.stdout.split(b"\x00"):
        raise ValueError("The editor on PATH did not resolve its installed definitions")

    editor = shutil.which("nvim")
    if editor:
        script = source / "tools/publication/installed.lua"
        subprocess.run(
            [editor, "--headless", "-u", "NONE", "-i", "NONE", "-n", "-l", script, packages, installed, project],
            cwd=work, env=env, check=True, timeout=40,
        )
    else:
        print("Neovim unavailable. Skipped installed editor checks.", flush=True)
