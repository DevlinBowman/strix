# Strix architecture and terminology

**What Strix is**

A fact graphing system that exposes inferred relationships as facts.

**What Strix enables**

The emergence of complex systems through the composition of relatively simple declarations.

Within a bounded Universe of known relationships and rules, the interpreter
can infer facts from declarations and from other facts. Authors can use
those facts in further declarations and trace them back to the identities,
rules and values that established them.

[Relationships and open questions](relationships.md) defines the language
contract. `:` binds a name to a value or subject. `->` establishes a directed
relationship. A definition makes its declarations requirements for its
realizations. A single match establishes facts within that match. Discovery
tracks what a use needs without promoting one observation to a general rule.

In [the duel](../tests/fixtures/duel/duel.strix), `Hit Ada` changes one field. Ada's
`Life` falls from 10 to 5. She now qualifies as `Wounded`, so `Heal` becomes
available. Nobody has to set a wounded flag, add Ada to a list or tell
`Heal` about her.

**One Strix World can play out many ways.** Its declarations and the
contracts of its universe determine which changes are possible. Each run
follows one path through those possibilities. The aim is to explain each
step using the same names and relationships the author wrote.

[Readability through symbols](goals.md#readability-through-symbols) also protects the distinction between inspecting a decision and acting on it. At the prompt, `@Heal Ada` checks whether Ada can be healed. `Heal Ada` attempts the change. The names stay in place so the reader can see exactly which decision they are about to act on.

## Four perspectives on the same Strix World

These are the author's views of a World. For code ownership and refactoring, use the [eight architectural responsibilities](specification.md#14-architectural-responsibilities) and [rule ownership](specification.md#15-who-supplies-a-rule) in the language specification. For example, one Inspection view can display the reader's source, Discovery's explanation and Runtime's current answer.

| Perspective | What it tells the author | In the duel |
| --- | --- | --- |
| **Strix Declaration** | What did I specify? | `:: Player _` defines the structure. The opening declaration `; Ada ^Player` supplies 10 Life. |
| **Strix Interpretation** | What do my declarations mean together? | `Heal` requires `Wounded`, which requires `Alive`. Both tests apply to the same player. |
| **Strix Runtime State** | What is true right now? | After the hit, the same `; Ada` has 5 Life. Her opening declaration still says 10. |
| **Strix Inspection** | How can I see the evidence? | `@Heal` shows the requirements, `; Ada` shows her values and `@Heal Ada` explains the decision. |

These perspectives are available together. Strix Discovery can explain
an incomplete declaration, establish a consequence before any instances
exist or identify which requirement a live subject fails. The author
never has to restate the rule for each question.

## Names and ownership

Use **Strix** for capabilities of the language and the universe's own
name for the meanings it supplies. Keep the author's names for the
particular things in a Strix World.

| Term | Responsibility |
| --- | --- |
| **Strix** | The language and general machinery for representing, interpreting and executing declarations. |
| **Strix World** | The author's collection of declarations considered together under a selected universe. The duel is one such design. |
| **Strix Declaration** | A statement of the design, such as a definition, a function or a request for an opening instance. |
| **Strix Interpretation** | The process of resolving references and applying the selected universe's contracts to the declarations. |
| **Strix Semantic Model** | The shared representation of symbols, identities, relationships, expressions, types and requirements, including where they came from. |
| **Strix Discovery** | Establishes what follows from the Strix Semantic Model and the applicable contracts. It explains requirements, identifies gaps and distinguishes guarantees, possibilities and open questions. |
| **Strix Compiler** | Resolves declarations into a Program with a shared rulebook and deferred opening requests. |
| **Strix Interpreter** | Evaluates a linked expression with supplied arguments and read access. |
| **Strix Runtime** | Realizes opening requests, supplies live reads to the interpreter and applies checked changes. |
| **Strix Runtime State** | The instances, values and relationships present at a particular moment in one run. Two matches can share definitions while each keeps its own instance IDs and values. |
| **Strix Inspection** | A read-only view of declarations, discoveries and live or proposed values in the author's vocabulary. |
| **Strata Universe** | A set of contracts that adds `Exclusion`, `Loss` and `Gain` to Strix's native `Filter`, `Action` and `Invariant`. |
| **Strata Semantic Contract** | What the Strata Universe requires, permits and guarantees for one concept. For example, `Loss` floors a reduction at zero and prevents it from increasing the quantity. |

**Where would a change belong?** Changing the wound threshold belongs
to the duel. The Strata Universe defines how to settle a loss. Strix
preserves subject identity when filtering. Following a reference,
evaluating a comparison and explaining
which requirement failed are general Strix capabilities. That division
holds whether the implementation is written in Strix or C++.

## What Strix Discovery can establish

Follow the references in the duel from the action back to its subject.

```text
Heal.target → Wounded.is → Alive.is → Player
```

With `--no-universe`, `@Player` still shows that path. The
[native Filter contract](../src/language/native.strix) guarantees that
both tests concern **one player**. Strix Discovery follows `Life > 0`
and `Life < FullLife` to that player's fields. Each player supplies their
own threshold. Bea starts at 5 of 10 Life, so she qualifies as wounded
before any change to her opening values.

The [compact declaration](subjects.md#name-a-filter)
`:: Wounded ? ^Alive and _.Life < _.FullLife` preserves that path.
The reader puts `^Alive` in `is` and `_.Life < _.FullLife` in `where`.
Discovery follows the same prerequisite and field reads in either spelling.
Inspection retains the question as written.

| Question | Command | Answer |
| --- | --- | --- |
| What must hold for any successful `Heal`? | `@Heal` | The player must be alive and below their declared full Life. Heal then adds 5. |
| Can I heal Ada at the start? | `@Heal Ada` | No. At 10 Life she passes `Alive` and fails `Wounded`. |
| What would happen if I hit her? | `:preview Hit Ada` | At 5 Life she would qualify. Her current Life remains 10 until the action runs. |
| Why does healing fail after two hits? | `Heal Ada` | The live record shows `* Life : 0`. The check in `Alive` fails, blocking `Wounded` and `Heal`. |

Strix Runtime uses the same eligibility test for a preview and for
execution. After `Hit Ada`, `@Heal Ada` changes from false to true.
Her ID and the meaning of `Wounded` stay the same.

[`Rulebook::selection`](../src/language/rules/selection.cpp) follows `Heal.target`
to `Wounded`, then `Wounded.is` to `Alive` and its shared `is` to `Player`.
Strix Inspection indents the declarations along those links. The runtime
stores this as one ordered path and checks it from the model toward the
request. At 0 Life the filter selects Critical, so the request for Alive
fails. Strix skips Wounded's comparison and Heal's change.

[`Rulebook::lineage`](../src/discovery/rules/lineage.cpp) follows that selection
path to find what a membership guarantees before any instances exist.
For alternatives, only shared ancestors are guaranteed. A live function
parameter keeps its required membership alongside the schema used for
field inference. [`World::relationships`](../src/runtime/relationships.cpp)
reports a subject's declared lineage and current memberships together.
Each incoming relationship keeps the source rule, its authored subject
key and the target instance. Only membership rules contribute to lineage.
For example, `@Wounded is -> @Ada` contributes `^Wounded`, while
`@Heal target -> @Ada` makes an action available.

The Strata Universe interprets a filter with named tests as a decision with
one outcome per eligible subject. Its header can name a derived property
such as `Vitality` or use `_` for an anonymous decision. Strix Runtime
reads the selected outcome through the same evaluation used for membership.
Only stored values go into `:state`. Strix tracks each named state, its
users and the shared declaration. [Strix Discovery](../src/discovery/rules/partitions.cpp)
checks the boundaries of exact integer intervals over a single field
on a direct model. A known overlap or gap leaves the rule incomplete,
with a witness value. A fallback covers gaps only. Other predicates
and custom policies keep their coverage open until evaluation.

One [selection run](../src/runtime/selection/selection.cpp) checks the states together
and retains the selected name. The ordered `where` and `else` form can stop
at its first match. A list such as `^Alive | ^Critical` asks whether the
subject qualifies through either name. Both consume the same decision.
Strix Inspection shows the actual conditions and the evidence collected.
Previews keep current and projected checks separate. A write checks the
affected states whose coverage remains open before changing the instance.

For a named decision, Strata publishes the subject model and result role
as a read-only [property](../src/interpreter/functions/resolve.cpp). Discovery
uses that contract to check `subject.Vitality`. The model's stored schema
stays unchanged. During evaluation, [Strata](../src/runtime/selection/predicates.cpp)
answers the read in the active selection run, including a projected run.
A host can call [`World::observe`](../src/runtime/evaluation.cpp) to keep
the result, field reads and membership decisions together. Two calls can return the
same `Alive` declaration and still explain it with different players and
different Life values.

In a predicate, `^Name` asks for membership on that same subject. The
ordinary expression evaluator requests the Boolean input only when it
needs it. Strata evaluates the selector in the current run. The decision
retains that nested path separately because a false result can satisfy
an enclosing `not`.

[`Eligibility`](../src/runtime/world.hpp) retains the rulebook and the
instances consulted by that decision. The evaluator records each
requirement's outcome on its step, along with the predicate result and
the fields it actually read. A policy can decide membership without
evaluating its predicate. A blocked step has no predicate result or reads.
The trace uses that evidence even if the world changes afterwards.

**A symbol exists from its first reference.** In [Sentry](../tests/fixtures/discovery/sentry.strix),
`Suppress` targets an undefined `Operative`. Strix Discovery can already
trace that use through `Sentry.Ability` and infer that `Morale` must be an
integer. Adding the definition lets Strix check that expectation. Until
then the dependent action remains incomplete and unrelated actions can run.

## Where this lives today

Start with the responsibility you want to change. Each source directory
has a CMake file listing the code it contributes to the build.

| Responsibility | Where to work | Where to check it |
| --- | --- | --- |
| [Text front end](../src/frontend) | Document reading, expression grouping, request syntax and source locations | [Spacing](../tests/frontend/spacing.cpp) and [interactive input](../tests/application/session.cpp) |
| [Language core](../src/language) | Symbols, values, expression graphs, shared operations and rule contracts | [Catalog and expressions](../tests/language) |
| [Compiler](../src/compiler) | Resolve names, bind and type expressions, link Universes and build a Program | [Compile without a World](../tests/compiler/program.cpp) |
| [Interpreter](../src/interpreter) | Evaluate linked expressions with a supplied read view | [Evaluate a graph without the compiler](../tests/interpreter/evaluation.cpp) |
| [Runtime](../src/runtime) | Live instances, selection, staged changes and publication | [World and preview](../tests/runtime) |
| [Discovery](../src/discovery) | Requirements, bounds, relationship searches and candidate operations | [Inference](../tests/discovery) and [action matching](../tests/integration/operations) |
| [Inspection](../src/inspection) | Source descriptions, reports, evidence and readings | [Inspection and browser checks](../tests/inspection) |
| [Application](../src/application) | Projects, host selection, sessions, history and completion | [Project and session checks](../tests/application) and [editor checks](../tests/editor) |

The [standard library](../library/standard) supplies the same registry to the parser,
evaluator and tools. [Strata](../universes/strata.strix) supplies authored Universe
policies. A [HostProfile](../src/application/host.hpp) pairs opening a World
with displaying its instances. Both tools use the standard profile. A separate
application can supply its own profile and link optional adapters such as the
[card zone adapter](../examples/card_zones) used by the practice deck.

### Build boundaries

Use the smallest CMake target that supports the work a host needs to do.

| Target | What it supplies |
| --- | --- |
| `strix_language` | The reader, shared model, value operations and standard library. The reader also loads the embedded diagnostic vocabulary. |
| `strix_interpreter` | [Evaluation](../src/interpreter/evaluation.hpp) of a supplied function graph. It links only the shared language foundation. |
| `strix_discovery` | Static requirements, bounds, lineage and consequences. Searches that need a live World build with the runtime. |
| `strix_expression_compiler` | The binder and type checks used by both source declarations and [inline requests](../src/compiler/expressions/inline.cpp). |
| `strix_compiler` | [Compilation](../src/compiler/compile.hpp) of a document into a [Program](../src/language/program.hpp). Linking uses the interpreter to read range endpoints and evaluate authored policy classifiers. |
| `strix_runtime` | A [World](../src/runtime/world.hpp) for a supplied Program. It uses the expression compiler for live queries and opening bindings. |
| `strix_core` | The compiler and runtime together, including [extension of a live World](../src/application/extension.cpp). |
| `strix_inspection` | Descriptions, annotations and evidence for the tools. |
| `strix_session` | [Typed session requests and results](../src/application/session/session.hpp) without a terminal. |
| `strix_project` | [Project and workspace selection](../src/application/project) without opening a World. |
| `strix_application` | Session commands, help, text reports, completion and input history. |
| `strix_host` | [The standard opening and display](../src/application/host.cpp) and the host interface for embedders. |
| `strix_cli` | [Argument handling and program loading](../tools/cli/load.cpp). |
| `strix_console` | [Terminal orchestration](../tools/cli/terminal.cpp) for a supplied host. |
| `strix_editor` | [The headless editor protocol](../tools/editor/driver.cpp), project indexing and sessions. |
| `strix_terminal` | [Plain or styled report output](../tools/terminal/output.cpp) shared by terminal tools. |
| `strix_repl` | The [line prompt](../tools/repl/prompt.cpp) with a callback to open another view. |
| `strix_inspector` | The [terminal browser](../tools/inspector) and its plain-text fallback. |

The [project resolver](../src/application/project/discovery.cpp) owns directory
and workspace membership. The CLI and editor pass it an entry path. The editor
also supplies unsaved buffers. The resulting project identifies the manifest,
ordered sources and Universe files before compilation. The editor helper uses
that identity to keep a separate World and history for each project.

The [CLI](../tools/cli) connects the [REPL](../tools/repl)
to the [terminal inspector](../tools/inspector). Switching views preserves the
World and input log. Only the inspector uses Curses. The [editor helper](../tools/editor)
uses the same session commands through a separate
[protocol](../nvim/lua/strix/protocol.lua). The [install instructions](../README.md#install-the-strix-command)
cover both executables.

Configure with `-DSTRIX_EXPERIMENTAL_CORE=ON` to enable
[observation of host-driven sequences](../src/runtime/operations/sequence.cpp).
The [sequence test](../tests/integration/operations/sequence.cpp) follows
the intermediate states of a duel and checks that a late refusal rolls
back the entire sequence. The ordinary tests run in both configurations.

### Following a request

For `Hit Ada`, the [compiler](../src/compiler/rules/mutations.cpp) checks that
the action can write the chosen field. The [interpreter](../src/interpreter/functions/evaluate.cpp)
computes the proposed value from Ada's current fields. The [runtime](../src/runtime/selection/actions.cpp)
applies the settlement policy and [checks the change](../src/runtime/preview.cpp).
Preview stops before publication. The [REPL and browser test](../tests/integration/repl.cmake)
follows an accepted action across both views of the same session.

- The [Strix symbol index](../src/language/symbols.hpp) records uses,
  source locations and expectations. The [Strix catalog](../src/language/catalog.hpp)
  holds linked definitions, ancestry and field values. These and the
  [expressions](../src/language/functions) form the Strix Semantic Model.
- The [Strata linker](../src/compiler/universe/link.cpp) recognizes
  clause types. Its internal [`Role`](../src/language/universe/roles.hpp) records
  whether the contract tests membership or proposes a change, and which
  fields supply the subject, expression and optional policies.
  [Strata.PolicyRole](../src/language/universe/policies.strix) classifies each
  attached function from its linked input and result types. An author can
  [run the same rule](bootstrap.md) on a function returned by a question.
  Every world starts with the embedded native contracts. Explicit universe
  declarations replace matching defaults and can add new roles.
- Strix Discovery currently combines [general expression analysis](../src/discovery/expressions/bounds.cpp)
  with [selection paths](../src/language/rules/selection.cpp) and
  [consequence analysis](../src/discovery/rules/consequences.cpp). The
  [rulebook](../src/language/rules/rules.hpp) connects these to the original definitions.
  With `--no-universe` the same linker evaluates only the native contracts.
- The C++ [`World`](../src/runtime/world.hpp) implements Strix Runtime
  operations and holds Strix Runtime State. It retains each opening
  request's source alongside the ID it received. An instance retains a
  field's original value while the current value differs. The `*` in a
  live record reflects this difference, including for generated instances.
- [Strix Inspection](../src/inspection) follows those IDs, the original
  symbol references and the same selection paths used in play. A rule
  shows its eligible subjects. An instance shows its current memberships
  and the actions that accept it. The
  [terminal browser](../tools/inspector) and [prompt](../tools/repl/prompt.cpp)
  share the [trace](../src/inspection/reports/trace.cpp) of a live check.
  The full declarations provide context around the highlighted reads.
  Skipped predicates stay unevaluated. Applying a preview sends the
  action and subject ID back to Strix Runtime for a fresh check.

The prompt, browser and editor share a [command dispatcher](../src/application/session/commands.cpp). It submits Strix text to [`session::submit`](../src/application/session/session.hpp). The [source reader](../src/frontend/read.cpp) accepts a document or a single interactive request. Bindings, output and bare input use [the same request grammar](../src/frontend/requests.cpp). The [expression parser](../src/frontend/expressions) handles value syntax and action operands. The compiler links the resulting graphs before the interpreter evaluates them. Add syntax there and test it through the [headless session](../tests/application/session.cpp).

The application handles commands such as `:load` and `:preview`, presentation, completion and history. `:load` installs a document through the session and publishes changes only after its output succeeds. In single-line interactive input, `; id [field]` inspects an existing instance. Use a source document to declare instances. A bare `#items` is a request, while a whole line beginning with `#` in a file remains a comment.

An address resolves to a particular identity. In the [lineage example](../tests/fixtures/lineage.strix),
`@Ada_2.Life` observes a mutable field, while `@Ada_2.^.Life` follows the
copy's declared lineage to Ada. A predicate reading another instance can
change when that instance changes. Strix Discovery follows those references
through function calls. Strix Runtime checks the affected subjects against
the projected world, and Inspection identifies them in the preview.

## From an action request to its effect

A [change](../src/runtime/world.hpp) retains the admission decision, the
destination field, its previous value, the mutation's actual reads, the
proposed value and the result after any policy. The decision retains the
rulebook that supplied the action, its binding names and the policy
function. A host can follow `change.mutation()` to the original binding
and `change.policy()` to the result function, if one ran. The C++ fields
`before`, `proposed` and `after` hold `Scalar` values. Read a Boolean with
`std::get<bool>`, an integer with `std::get<Number>` or a live destination
with `std::get<InstanceId>`. Only an integer
change supports `delta()`.
[Inspection](../src/inspection/reports/preview.cpp) uses that evidence even
after the World changes. It never runs the action again to explain it.

For a host, `world.preview("Take", {"pen"}).change` describes a forecast.
`world.apply("Take", {"pen"})` checks again and returns the change only
after writing it. Keep the returned value to explain that invocation.
In [Inventory](../tests/fixtures/inventory/stock.strix), Count starts at 2 and
the proposal is −3. The [policy](../tests/fixtures/inventory/universe.strix)
returns 0. The signed difference `change.delta()` is −2. This lets the
host determine how many units were actually taken without repeating the
rule. A refused or invalid change still raises an error before writing.

## Following a relationship in both directions

**Stable lineage means being able to trace a relationship both ways.**
An author should be able to start at a declaration and see what depends
on it, or start at a live result and see which identities, rules and
values explain it.

A [question](subjects.md#filter-a-population) can start with every live
individual, a named selection or a relationship. Inline conditions use the
same Boolean expressions and membership checks as named filters. The
[population evaluator](../src/runtime/subjects/populations.cpp) keeps those
conditions live until capture. A fully bound comparison can be answered
even when the World contains no instances.

[Linking](../src/compiler/declarations/relationships.cpp) attaches scoped and addressed
contributions to the same declaration. [Realization](../src/language/relations/realize.cpp)
validates each destination and retains the live ID. A reverse
[question](../src/discovery/relations/match.cpp) follows the same fields and
selection decisions as a forward read. `? _.Owner -> @Ada` returns each
matching individual once, even when several contributions agree. Inferred
targets such as `? @Heal.target -> _` follow current eligibility. A captured
population keeps its members while their fields remain live.

In the [deck match](../tests/fixtures/decks/match.strix), `@Ada.Hand` is owned
by Ada and `@Board` is shared. Both resolve to live zone IDs. The
[runtime](../src/runtime/zones/collections.cpp) keeps a single ordered
list per zone. `:relations i8` finds the current location of that copy
from those same lists. Execution swaps both prepared lists into place.
A preview leaves both lists intact.

[`World::perform`](../src/runtime/perform.cpp) resolves the reference on
the acting instance and retains the actor, field and operation with the
effect. An ordinary action uses the existing target admission and mutation.
The [shared zone adapter](../examples/card_zones/zones.cpp) binds
the project's `Transfer` and `Zone` declarations. The actor supplies the
owner for each `^OwnedZone` endpoint unless a recipient is specified.
A `^SharedZone` resolves by type alone. `Pick : Own` checks the live
card's Owner for commands, previews and execution.

The [deck test](../tests/application/deck_play.cpp) follows a single card
through drawing, playing and retiring it. The actor changes its location while
the card keeps its identity and owner. The [collection tests](../tests/integration/strata/collections.cpp)
replace the Universe's vocabulary and exercise the same forward and reverse
lookups, previews and rejection. The [policy](../src/compiler/universe/collections.cpp)
names the families and relationship. Without that declaration, the compiler
and runtime treat names such as `Zone` and `Opening` as ordinary names.
