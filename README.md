# Strix

[Language specification](docs/specification.md) · [Quick reference](docs/syntax.md) · [Standard library](docs/library.md) · [User’s manual](docs/manual.md) · [Coverage and open questions](docs/coverage.md)

Strix is a [fact graphing system that exposes inferred relationships as facts](docs/architecture.md).
Declare a World, explore what follows from its rules and inspect the
consequences of a change. The experimental interpreter uses C++17.

The [language design specification](docs/design/README.md) describes the
purpose, layers and intended capabilities of Strix. Its [syntax clauses](docs/design/notation.md)
explain how marks compose into declarations, expressions, questions and actions.
The [tic-tac-toe cases](docs/design/purpose.md) trace these rules through a playable World.

**[Current objective](docs/goals.md#current-objective)** — Explore how much of Strix can be
expressed through Assert, Match, Derive and Change. The [tutorial](examples/tutorial)
uses the same rule to identify damaged cards and decide which ones can be repaired.

**Readability through symbols is a core pillar of Strix.** The words name
things in your World. The [symbols](docs/symbols.md) show how you use them.
For example, `:: Damaged ? ^Guard and _.HP < ^.HP` names a filter. At the
prompt, `@Damaged` shows its definition and `? ^Damaged` lists its members.

[Follow a relationship](docs/manual.md#follow-a-relationship) from a card
to its owner with `@c4.Owner`. Ask the question in reverse with
`? _.Owner -> @North` to find all cards owned by North.

[Filter a population](docs/manual.md#ask-a-question) with `?`. On its own,
`?` returns all live individuals in the World. Add a condition to keep
the ones that satisfy it, as in `? ^Damaged and _.Owner == @North`.

[Capture external text, order values and inspect annotations](docs/annotations.md).

The [Strix symbol library](docs/symbols.md) follows each mark through
declarations, expressions and inspection. It also records SDOS precedents
and open questions about new operators.

[Strix architecture and terminology](docs/architecture.md) follows one
player from a declaration to a live decision and explains who owns each
part of that process.

[Strix language goals](docs/goals.md) maps Vocabulary, Theory, Structure and
Inference onto the current architecture and records the questions Strix should
help authors answer.

[Capabilities, gaps and goals](docs/capabilities.md) assesses what authors
can build today. It uses healing another player and drawing a card as
benchmarks for extending the language.

## Install the Strix command

Build with CMake 3.16 or later, a C++17 compiler, pkg-config, RE2 and utf8proc.
The standard library uses RE2 for patterns and utf8proc for Unicode operations.
On macOS, Homebrew provides these packages through `brew install cmake pkgconf re2 utf8proc`.
On Debian or Ubuntu, use the `pkg-config`, `libre2-dev` and `libutf8proc-dev` development packages.

From the checkout, these commands build the standalone CLI and editor helper
and install them in `$HOME/bin`. The [publication settings](cmake/Publication.cmake)
select a Release build with tests disabled. Both tools use the standard World opening.

```sh
cmake -S . -B build/publication -C cmake/Publication.cmake
cmake --build build/publication --target strix strix-editor
cmake --install build/publication --prefix "$HOME"
command -v strix
command -v strix-editor
```

If your shell cannot find the command, add `export PATH="$HOME/bin:$PATH"`
to your shell startup file and open a new shell. To update the installed
copy after editing Strix, repeat the build and install steps.

Run `strix` anywhere inside a project, or give it a directory, manifest or
member file from elsewhere. Try `strix --show-project examples/tutorial/cards.strix`
to see the boundary, Universe and World files without running any source.
`strix browse` accepts the same paths. The native contracts are embedded.
Custom Universe files and World sources stay with the project.

The [Neovim plugin](nvim) finds `strix-editor` on your PATH. You can install
the plugin separately. The helper ships its native definitions under
`share/strix` so navigation also works away from the checkout.

Run `strix --help` from any directory. At the prompt, use `:help` for the
command list, `:help manual` for the [built-in guides](docs/manual.md#find-help)
and `:help world` to discover what the loaded project defines.

## Work on Strix

The [source map](docs/architecture.md#where-this-lives-today) connects each
responsibility to its implementation and tests. The [CLI](tools/cli), [REPL](tools/repl),
[terminal inspector](tools/inspector) and [editor helper](tools/editor)
share the same session commands. The [Neovim plugin](nvim) runs the helper
as a separate process.

For live development, keep links on your PATH pointing to `build/strix`
and `build/strix-editor`. Rebuild both with
`cmake --build build --target strix strix-editor`. Use a different prefix
for a standalone installation to preserve the links.

The [Strix implementation of Strix](selfhost/README.md) is a separate project
that runs on the C++ interpreter. Try `./build/strix selfhost` to inspect
its reader and evaluator. The `selfhost_parity` test runs shared programs
through both implementations.

The [tutorial](examples/tutorial/strix.project) uses the standard interpreter
and the [Strata Universe](universes/strata.strix). The [card zone adapter](examples/card_zones)
is a separate target for embedders and the practice deck tests.

Follow the [publication checks](docs/publication.md) to test an isolated source tree,
verify a relocated install and package the tools and Neovim plugin separately.

## Try the tutorial

From the checkout, run `strix examples/tutorial` with the installed CLI.
You can also build and test locally.

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
./build/strix examples/tutorial
```

Five copies of Guard share a definition. Each has its own HP.
Enter the following commands one at a time.

```strix
? ^Damaged
:preview Repair c5
@c5.HP
Repair c5
? ^Damaged
```

The first question finds c2, c4 and c5. The preview leaves c5 at 3 HP.
Applying the repair raises it to 4. Only c2 and c4 still need repair.
The [manual](docs/manual.md#which-cards-need-repair) explains how Strix
reaches each answer.

## Browse with Strix Inspection

Enter `:browse` at the prompt to explore the current World. From the Strix
root, start a fresh session with `./build/strix browse examples/tutorial`.

Press **i** and search for **/c4** to see the card. Press **w** and
search for **/Guard** to see the definition that supplies its default HP.

**Enter** opens a list of related items. The number beside **Browse links**
counts those items. **Space** switches the right pane between the summary
and details for the current row. Use Up and Down to inspect adjacent rows
and Page Up or Page Down to scroll the details. On a row with no links,
either key shows details. On a collection command, Enter starts a preview.

The list heading identifies the source of its links. The header shows the
path you followed. Press **h** to return to the previous list.

Press **a** and open **Repair**. Select c4 and press **p** to preview
the change. **Esc** cancels and **y** applies the change.

A `*` marks a field that differs from its opening value. In the World
view, the opening request for c4 still shows 2 HP. After one repair,
`@c4.HP` shows the live value of 3.

| Key | What you can explore |
| --- | --- |
| `w` | World opens as a tree. Types contain their opening requests and subtypes. Rules and single-subject functions appear under their subjects. Use `/` for flat search results and Space for source locations. |
| `u` | The selected universe, its contracts, helpers and supplied names. |
| `i` | Instances. Browse owners, their collections and the members in collection order. Shared collections appear at the top level. Other instances are grouped by type. |
| `a` | Actions and their eligible targets. |
| `e` | Unresolved symbols, affected declarations and pending requests. |
| `c` | Collections. Open a shared or owned zone to browse its members in order. |
| `t` | Input log. Search submitted commands with `/` and open an entry with Enter or Space. |
| Tab / Shift-Tab | Next or previous section. |
| `j` / `k` or arrows | Move. Use `/` to filter by name or type. |
| Left / Right | In World and Instances, collapse or expand a branch. Left on a leaf goes to its parent. Right on an open branch selects its first child. |
| `[` / `]` | Collapse or expand all branches in the current tree. Search with `/` to find hidden rows. |
| Enter / `h` | Browse links from the selection or go back to the previous list. |
| Page Up / Page Down | Scroll details or a command result. In summary view, move through the list. |
| Space | Toggle details or the trace for a match. After a command, close its result. |
| `@` / `;` | Inspect a symbol or live instance directly, as in `@Damaged` or `; c4`. |
| `:` | Open the [Strix prompt](#inspect-and-act). Enter a complete command, including a leading colon for commands such as `:load`. |
| `?` / `q` | Show help or leave the browser. A session opened with `:browse` returns to the same prompt. |

Browsing and previewing are read-only. An explicit command such as
`Repair c4` at the prompt runs immediately. The interactive browser uses
system curses when available. Redirecting output or building without
curses gives a plain text index.

## Complete a command

Press **:** and type `ChangeC`. **Tab** completes `ChangeControl` and
shows the cards it can target. Use **Up** and **Down** to select a suggestion,
**Tab** to insert it and **Enter** to submit. **Esc** discards the edit.

At an empty prompt, **Up** recalls the previous input and **Down** starts
moving through suggestions. With fewer than two suggestions, **Up** also
recalls history. While recalling, **Up** and **Down** walk through the log
and back to your draft. Editing a recalled command returns to completion.
**Left** and **Right** still cycle suggestions.

Type `ChangeControl c4 ` with a trailing space to see the players.
Prefix the operation with `:preview ` to explore the same choices without
applying it.

## Follow a command

Preview a repair and apply it. Press **t** and search for `Repair` to
compare the preview with the applied command. Reading either entry
leaves the World alone.

The prompt and browser share the latest 256 inputs for this session,
newest first. **p** records a preview. **y** records the separate action
that ran. Canceling leaves just the preview. Searches, navigation and log
lookups stay out of the log. At the prompt, use `:log` to list entries
and `:log 2` to read the second input's saved evidence.

## Keep a subject in Inspection

Use `health : c4.HP` for a live read and `previous : @c4.HP` for the
integer at that moment. [Compare the results](docs/manual.md#keep-a-subject-or-keep-an-answer)
after a change, or try the same distinction with a selection of cards.

## Preview a change

Use `:preview ChangeControl c4 North` at the prompt. In a fresh tutorial
session `@c4.Controller` still gives South. Applying the change transfers
control to North. The owner stays the same.

## Review a decision

Use a fresh tutorial session. South starts with 5 Life and qualifies
for healing. Keep a particular request, check whether it would succeed
and inspect the result before applying it.

```strix
proposal : [Heal @South]
? proposal
proposal => @South.Life
@South.Life
! proposal
@South.Life
```

The projection gives 10 while South still has 5 Life. Applying the
request raises Life to 10. Ask `@Heal South` to see why the same request
would now fail.

## Open a project

The [project file](examples/tutorial/strix.project) names the World and
selects the Universe. Run `./build/strix examples/tutorial` from this
checkout or use `strix` inside the project after installation.

```strix
:: Tutorial ^Project
    Universe : "../../universes/strata.strix"
```

Strix resolves the Universe path relative to the project file. It can
name one file or a directory. Omit the binding to use the native contracts.

All other `.strix` files under the root form one Strix World. Strix scans
each scope recursively in sorted path order, skipping dotfiles, hidden
directories, symbolic links and nested projects. Folders do not qualify
symbols. A reference can resolve to a declaration in any file in the world.
Add a file and reopen the project to pick it up. During a session, `:load`
still adds one file to the current world.

For independent Worlds that share a directory, use a
[`strix.workspace`](tests/fixtures/strix.workspace) with a `Source` entry for
each member. Outside a directory project, Strix checks the nearest workspace.
When a directory contains several groups, pass a member file to select one.
An unlisted file opens on its own with the native contracts.

To open just one World file inside a project, run
`strix --no-universe path/to/file.strix`. Multiple explicit files also
bypass discovery. Use `--universe rules.strix` before the file list to
supply different contracts.

## Universe contracts

The [Strata linker](src/compiler/universe/link.cpp) recognizes each
contract by its two clause types. You choose the concept names, field names
and binding order. The basic behavior needs no helper functions.

| Declared field types | Meaning |
| --- | --- |
| `^Selector` and `^Predicate` | Refine the source using a Boolean expression on its subject. |
| `^Selector` and `^Mutation` | Check eligibility, then propose one or more mutations of fields on the target. |

Optional policy references retain the experimental signature conventions.
A membership policy receives source membership and a deferred Boolean
condition. A veto takes a Boolean and returns a Boolean. An adjustment
takes the current and proposed integers and returns the final value.
Each signature can occur at most once per declaration. A policy may refine
eligibility further. **Earlier policies that ignored a failed source or
target can no longer admit that subject.** The source check now happens
first, so the membership argument is always true when a policy runs.

The C++ Strata implementation supplies the clause contracts. Predicates and
proposed values use the [ordinary Strix evaluator](docs/functions.md#expressions-on-a-subject).
Use `field + amount` or `field - amount` for a relative change. Use
`field = value` to propose the result directly. For example, `Life = 1`
proposes exactly 1 for every eligible subject.
Group several mutations under one `change :` with one row per line or
separate them inline with `|`. Each expression reads the established state.
Strix validates and commits the complete proposal together.

Ordered changes use `+ change :`. Each step observes the result of the
previous step. A row can supply one action or an ordered list of actions.
For example, [RepairPair](examples/tutorial/cards.strix) tries to repair
a card twice. If either step fails, the card keeps its original HP.

### What counts as incomplete

- A name gets a symbol on first use in a declaration head, type, reference
  or table. A quoted string or a bare atom does not create a dependency.
- Expressions record the fields and types their uses require. A comparison
  like `Morale > 0` expects an integer. Expectations never create fields,
  values or instances.
  A missing or incompatible field blocks only the rules that need it.
- An opening request with unresolved references reserves its ID. It becomes
  live once the references resolve and the supplied values pass validation.
- `:load` adds a file and relinks the declarations in memory. Strix Runtime
  preserves live instances and retries pending requests. Invalid syntax,
  duplicate declarations and invalid concrete values can reject the addition.
  A failed load leaves the Strix World intact. Restart to edit or replace
  an existing definition.
- Strix Inspection shows direct references with source lines and one shortest
  path per outer user on demand. Cycles of ordinary references are allowed.
  Cyclic ancestry and circular filter definitions remain errors.

## Card identity and relationships

The [card declaration](examples/tutorial/cards.strix) requires a live
Player for each of two roles, Owner and Controller. The [opening links](examples/tutorial/links.strix)
assign those roles separately to each copy. Use `? _.Owner -> @North`
and `? _.Controller -> @North` to compare the two sets.

## Addresses and lineage

In a fresh tutorial session, try `Damage c1 1`. The copy's HP changes
independently of the definition and the other copies.

| Address | Result |
| --- | --- |
| `@c1.HP` | 3 |
| `@c1.^.HP` | 4 |
| `@c3.HP` | 4 |
| `@c1.Owner` | North |
| `? @c1.Controller -> @North` | true |

Each `^` segment follows one declared link. Membership can also depend
on current facts. `? ^Damaged` now includes c1. Use `Repair c1` and ask again.

## Read a declaration

- `:: Card _` defines a shape.
- `:: Guard ^Card` defines a reusable identity. It can add typed fields and
  supply values for inherited fields.
- `; c1 ^Guard` requests a live copy. `; _ ^Guard` asks for an ID.
  Generated IDs skip explicit IDs and existing symbols.
- A definition may leave fields open. Each instance must supply every field
  through its definition or its own bindings. Repeated keys and incompatible
  values are errors. A table override replaces the entire table.
- `^Integer` accepts signed 32-bit integers, `^String` accepts quoted text,
  `^Boolean` accepts true or false, and `^Atom` accepts a bare identifier.
- A field typed `^Deck` accepts a definition reference such as `@Starter`
  if its declared ancestry includes Deck. A dot is part of a qualified
  symbol. Only explicit category links establish membership.
- On a shape, a direct reference such as `Draw : @Draw` binds a default
  and uses the referenced identity as the field type. A function reference
  can be stored and returned without calling it.

A table describes a mapping from definitions to scalar values. Its keys are
unique. The game chooses the order of live cards separately.

```text
:: Deck _
    Counts :
        ^Card : ^Integer

:: Starter ^Deck
    Counts :
        @Guard : 5
```

Use one binding per line and whole-line `#` or `//` comments. Names are
case-sensitive. Indent nested fields under their owner.

## Inspect and act

| Input | Result |
| --- | --- |
| `:browse` | [Browse Strix Inspection](#browse-with-strix-inspection) in this running session. |
| `:log [number]` | List recent inputs or open one [recorded command](#follow-a-command). |
| `@Name` | Inspect a symbol, its source, expectations and incoming references. |
| `; id [field]` | Show a live instance or read a value such as `; c4 HP`. |
| `@c4.HP` | Read the current HP of c4. |
| `?` | List every live individual in the World once. |
| `? Name` | Find live copies by definition or filter, or list eligible targets of an action. |
| `? ^Card and _.HP < 4` | Select cards by HP. |
| `@Repair c5` | Check whether c5 is eligible for repair. |
| `? [ChangeControl _ _]` | List complete requests with possible cards and players. |
| `MissingHP c4` | Compute how much HP the card is missing. |
| `Repair c4` | Apply a repair. |
| `:new Name` | Create one copy of a fully specified definition. |
| `:help` · `:help :preview` · `:help world` | List commands, look up one command or explore this World. |
| `:relations North` | Show North’s live links. |
| `:context c4.HP` · `:context Heal North` | [Trace a field to its sources or inspect a rule against a subject](docs/manual.md#capture-the-context-of-a-subject). Revisit the captured report with `:log`. |
| `:state` | Print stored fields as loadable instance declarations. Derived states are evaluated again on load. |
| `:issues` | List unresolved symbols, unmet rule requirements and pending instances. |
| `:load file.strix` | Add declarations and opening requests to this Strix World. |
| `:preview Repair c5` | Preview one action and its effect on filter membership. |
| `quit` | End this session. |

You can load the printed instance records alongside their definitions in
place of the original opening declarations. This preserves IDs and field
values. A leading `*` on a live field is accepted when loading the record.
The loaded values become that instance's new starting point.
Session bindings, input history and the order of host-managed collections
are separate from these records.

## Where the meaning lives

The [architecture guide](docs/architecture.md) describes the ownership
boundary. For C++ hosts, these are the relevant entry points.

- The [front end](src/frontend) reads declarations, expressions and interactive
  requests. The [language core](src/language) defines values, symbols and
  expression graphs. The [compiler](src/compiler/compile.hpp) links the
  declarations into a [Program](src/language/program.hpp). `collect` builds
  the [symbol index](src/language/symbols.cpp) even for unresolved uses.
  `Catalog::link` links the resolved subset. `Catalog::compile` checks a
  closed set of data declarations strictly. [The language test](tests/language/catalog.cpp)
  uses Action as an ordinary type in a schedule and separately supplies
  Signal as a native name from the Clock Universe.
- Strix embeds the [native contracts](src/language/native.strix) at build
  time. The [linker](src/compiler/universe/link.cpp) handles native and
  authored contracts together. A field such as
  `Ability : ^Action` accepts a reference to a declared action.
- The [interpreter](src/interpreter/evaluation.hpp) evaluates linked functions.
  A pure function needs only its arguments and linked definitions. A live
  function reads through the view supplied by the runtime.
- [Strix Runtime](src/runtime/world.cpp) shares a rulebook across matches
  and keeps their instances separate. Strix Discovery and action execution
  use the same live eligibility test. Rejection and overflow leave the
  target unchanged.
- The [standard host](src/application/host.cpp) opens a World from its
  declarations and uses the common inspector. Embedders can pass their
  own opening and display together in a [HostProfile](src/application/host.hpp).

For C++ builds, see the [library targets](docs/architecture.md#build-boundaries).
Use `strix_compiler` to check a document, `strix_interpreter` for supplied graphs,
or `strix_core` to compile, run and extend a World. Include
[`compiler/compile.hpp`](src/compiler/compile.hpp) for `compile` and
[`runtime/world.hpp`](src/runtime/world.hpp) for `World`.

For interactive input without a terminal, link `strix_session` and use
[`strix::session::submit`](src/application/session/session.hpp). The
[session test](tests/application/session.cpp) shows how to read typed answers,
load more source and preview an action. These entry points and result types
now live in `strix::session`. Inspection renders the evidence they return.

## Migrating the first prototype

Replace a numeric field default on `:: Player _` with `Life : ^Integer`.
Put the value on a definition or an instance. For the old live
`:: Player North`, use `; North ^Player`. Use `:: North ^Player` for a reusable
definition. Replace `:: concept Wounded` with `:: Wounded ^Filter` and
`:: action Hit` with `:: Hit ^Action`. C++ hosts now build a program with
`compile(readFiles(paths))` and open a fresh `World(program)` per match.
