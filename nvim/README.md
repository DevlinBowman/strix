# Strix in Neovim

Use Neovim 0.11 or later and install the Strix tools. Check that
`strix-editor` is on the PATH Neovim inherits with
`:echo exepath('strix-editor')`. To choose a particular build, set
`vim.g.strix_editor` to the helper's absolute path before opening a Strix file.

Use the plugin and helper from the same release. Put this directory on
Neovim's runtime path with your plugin manager and enable filetype plugins.
For a native package on macOS or Linux, unpack the plugin archive directly
under Neovim's package directory.

```sh
start="${XDG_DATA_HOME:-$HOME/.local/share}/nvim/site/pack/strix/start"
mkdir -p "$start"
tar -xzf strix.nvim.tar.gz -C "$start"
```

To install from source, run these commands from the plugin directory.

```sh
package="${XDG_DATA_HOME:-$HOME/.local/share}/nvim/site/pack/strix/start/strix.nvim"
mkdir -p "$package"
cp -R ftdetect ftplugin lua syntax "$package/"
```

The plugin checks the explicit override first, then PATH. Inside a Strix
source checkout it can also use `build/strix-editor` as a fallback.
Rebuilding the helper starts fresh prompt sessions on the next request.

| In a Strix buffer | Result |
| --- | --- |
| `<leader>ff` | Align bindings in each body and add a blank line between adjacent declarations. Visual mode limits edits to the selected lines. |
| `:StrixFormat` | Format the buffer or a line range. Existing blank lines and spacing around comments stay intact. |
| `gd` | Jump to the declaration under the cursor. Use `Ctrl-O` to return. |
| `K` | Preview the declaration, adjacent comments and source location. |
| `Ctrl-X Ctrl-O` | Complete a name using Neovim's built-in omni completion. |
| `grr` | List the references to that declaration in the window's location list. |
| `[d` / `]d` | Move between diagnostics in the current buffer. |
| `:StrixCheck` | Check the project now and list diagnostics across its files. |
| `<leader>sd` | Describe this file in English. In Visual mode, describe the selected block. |
| `:StrixDescribe` | Describe the buffer or a line range, such as `:12,14StrixDescribe`. |
| `:sx` | List the project's live instances. Type a Strix prompt command after `:sx` to narrow the report. |

Try `gd` on `^Wounded` in `tests/fixtures/duel/duel.strix`, then on `^Alive` in its
`is` clause. In `subject.Life`, the first word takes you to the function
parameter and the second to the field on Player.

With `nvim-cmp` installed, suggestions appear in your usual menu. Try
`^Adj` in the Pulse example, `unit.` inside Unblocked or `@Card.St` in Decks.
The helper checks unsaved buffers after a short pause. Completion retains
the last linked scope while a new expression is incomplete. A syntax error
can limit navigation until it is fixed.

## Describe source

In a `.strix` file, press `<leader>sd` or type `:sx :describe`. Both work
with a Visual selection. Selecting part of a declaration includes its full
definition so the inputs and conditions stay together. A selection can span
several declarations. Comments and blank lines are skipped.

For example, select the three lines starting at `:: Hit ^Action` in
`tests/fixtures/duel/duel.strix`. The report describes who can be hit and
how their Life changes. You can also ask for that declaration by name with
`:sx :describe @Hit`.

File and range descriptions use the project's unsaved buffers, leave the
running session alone and reuse the inspection split. Press `q` in the split
to close it.

## Inspect a project

From a Strix source or `strix.project`, type `:sx` followed by the same input
you would use at the Strix prompt. Press Tab for suggestions. For example,
in `examples/tutorial/strix.project` try these commands.

```vim
:sx :help
:sx :help world
:sx ? ^Damaged
:sx ? Heal
:sx @c4.Owner.Life
:sx ; South
:sx :preview Repair c4
```

The read-only split updates in place. Run another query from either window,
or press `q` in the report to close it. For mappings or scripts use `:Sx`,
the command that typed `:sx` expands to.

Each project has a private session. Actions change that session only.
Use `:sx :preview` before an action to see its effects without applying it.
Inspect past inputs with `:sx :log`, start over with `:sx :reset`, or end
the session with `:sx quit`. Changes to project sources, including unsaved
buffers, reopen the session and clear its history on the next request.

## Where names come from

Strix selects the project for each source file, regardless of Neovim's
working directory. Run `strix --show-project path/to/file.strix` in a shell
to see the saved selection. In Neovim, the helper also sees unsaved files
and manifest changes.

The nearest `strix.project` selects the World and its Universe. For files
outside a project, the nearest `strix.workspace` can group related files.
Paths are relative to that file.
Use one `Source` binding per world file and one `Universe` binding per
supplied file. Omit `Universe` for the default roles.

```strix
:: Pulse ^Project
    Universe : "tests/fixtures/inventory/universe.strix"
    Source : "tests/fixtures/pulse.strix"
```

With this group, `gd` on `^Adjustment` in Pulse opens its Inventory declaration.
The Inventory stock records stay in their own world. Unlisted files are
checked individually. The CLI, analysis and inspection share these groups.

A group with only `Universe` entries lets you edit a library of contracts
together. In the Strix checkout, try `gd` on `^CollectionPolicy` in
`universes/strata.strix` to reach the native declaration.

For native names like `^Integer`, `K` describes the type and `gd` opens
the definition shipped with the helper. Development builds open the
corresponding file in the source checkout.
