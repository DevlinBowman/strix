# Verify a Strix release

Run the check from the Strix root with Python 3.9 or later and the
[normal build dependencies](../README.md#install-the-strix-command).
Install Neovim 0.11 or later to include the editor checks.

```sh
python3 tools/publication/verify.py
```

For a project that shares development space with private work, keep a
pattern file outside the public tree. Use one case-insensitive regular
expression per line. Empty lines and lines starting with `#` are ignored.
Run the check with that file for every candidate.

```sh
python3 tools/publication/verify.py --forbid ../private-terms.txt --jobs 4
```

The [verifier](../tools/publication/verify.py) works on the current files,
including uncommitted edits. It makes a fresh temporary directory and performs
these checks before copying the results into `build/verified` or `--output`.

1. Copy the [public inputs](../tools/publication/source.py), excluding builds,
   caches and repository metadata. Reject symlinks, unexpected source types,
   local paths, broken documentation links and supplied private patterns.
2. Unpack the source archive, configure a new build and run the registered
   CTest suite. The editor tests run headlessly when Neovim is available.
3. Configure a second tree containing only the tool inputs. It has no
   tests, examples, plugin or bootstrap project. Build with the
   [Release settings](../cmake/Publication.cmake) and install into a fresh prefix.
4. Scan installed file names and bytes, including both binaries. Check
   installed definitions against their sources. Unpack the tools and plugin
   separately and run them from an unrelated project with spaces in its path.
   Check project discovery, execution and, with Neovim, live queries and jumps
   to both authored and native definitions.

## What to distribute

| File | Contents |
| --- | --- |
| `strix-source.tar.gz` | A source snapshot including the tests, examples, separate bootstrap project and Neovim client. |
| `strix-<system>-<machine>.tar.gz` | The two installed programs and their matching `share/strix` definitions. Move `bin` and `share` together. |
| `strix.nvim.tar.gz` | The [Neovim plugin](../nvim/README.md) as a standalone package. It locates `strix-editor` on PATH. |
| `SHA256SUMS` | Digests for this run. Use `shasum -a 256 -c SHA256SUMS` from the output directory. |

The binary package needs compatible system libraries, including RE2 and
utf8proc. It does not bundle packages from the build machine. Use the
source archive to build against a different set of platform libraries.

Inspect the archive contents and check the test report before release.
A scan only identifies the supplied patterns and the built-in path checks.
Keep previous outputs separate from a new candidate. A failed check leaves
previous packages in place. The source archive contains no Git history.
Publishing a branch can expose earlier versions of deleted files.
The verifier never pushes, rewrites history or changes your installation.
