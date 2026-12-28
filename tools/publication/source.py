"""Stage only reviewed public components, with a smaller source set for the tool build."""

from shutil import copyfile


TOOL_INPUTS = (
    "CMakeLists.txt", "cmake", "library", "src", "strix.workspace", "universes",
    "tools/cli", "tools/editor", "tools/inspector", "tools/repl", "tools/terminal",
    "docs/library.md", "docs/manual.md", "docs/syntax.md",
)

PUBLIC_INPUTS = (
    ".gitignore", "CMakeLists.txt", "README.md", "strix.workspace",
    "cmake", "docs", "library", "nvim", "selfhost", "src", "tests", "tools", "universes",
    "examples/card_zones", "examples/tictactoe", "examples/tutorial",
)

SOURCE_TYPES = {
    ".cmake", ".cpp", ".hpp", ".in", ".lua", ".md", ".project", ".py",
    ".strix", ".txt", ".vim", ".workspace",
}


def files(path):
    if path.is_symlink():
        raise ValueError(f"Unexpected source symlink at {path}")

    if path.is_file():
        if path.name not in (".gitignore", "LICENSE", "NOTICE") and path.suffix not in SOURCE_TYPES:
            raise ValueError(f"Unrecognized file type at {path}")
        yield path
        return

    if not path.is_dir():
        raise ValueError(f"Missing source component {path}")

    for child in sorted(path.iterdir()):
        if child.name in {"build", "__pycache__", ".DS_Store", ".nvimlog"}:
            continue
        if child.name.startswith(".") and child.name != ".gitignore":
            raise ValueError(f"Unexpected hidden source at {child}")

        yield from files(child)


def stage(source, destination, inputs, audit):
    count = 0
    for component in inputs:
        entry = source / component
        if entry.resolve() != entry:
            raise ValueError(f"Unexpected source symlink at {entry}")

        for file in files(entry):
            relative = file.relative_to(source)
            target = destination / relative
            target.parent.mkdir(parents=True, exist_ok=True)
            copyfile(file, target)

            data = target.read_bytes()
            if b"\x00" in data:
                raise ValueError(f"Unexpected binary source at {relative}")
            data.decode("utf-8")

            if audit:
                audit.check(relative, data)
            count += 1

    return count


def snapshot(root, destination, audit):
    inputs = list(PUBLIC_INPUTS)
    for name in ("LICENSE", "LICENSE.md", "NOTICE", "CONTRIBUTING.md"):
        if (root / name).is_file():
            inputs.append(name)

    count = stage(root.resolve(), destination, inputs, audit)
    print(f"Checked {count} source files against {len(audit.rules)} external patterns.", flush=True)


def standalone(source, destination):
    stage(source, destination, TOOL_INPUTS, None)
