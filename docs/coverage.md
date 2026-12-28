# Strix coverage and open questions

[User’s manual](manual.md) · [Foundational premise](architecture.md) · [Language goals](goals.md) · [Capability benchmarks](capabilities.md)

In the [tutorial](../examples/tutorial), `c5` starts at 3 HP. Its definition
supplies 4 HP. The `Damaged` filter compares the two values and `Repair`
requires that membership. One repair restores the copy to 4 HP and removes
it from the next selection. Inspection, preview and execution follow that
same chain. This page describes where the chain extends to authored rules
and where a host must still supply behavior.

## Intent and implementation

The [language goals](goals.md#phase-1-understand-the-world) use vocabulary, theory, structure and inference to analyze one design. They do not require four kinds of source file. These are the practical tests of that design.

| Author’s intent | What works | Where the distinction still matters |
| --- | --- | --- |
| Expose inferred relationships as facts the author can reuse. | `? Heal` and `? @Heal.target -> _` select Bea through the same decision. A function can read `subject.Vitality`. [Checks](../tests/integration/strata/properties.cpp) | The author can use the outcome. The reads, failed prerequisites and possible consequences are available to Inspection or C++ in different forms. A rule cannot generally take that evidence as its next input. |
| Let each mark carry a recognizable idea across scopes. | `:` binds. A definition makes its bindings expectations. `->` connects participants or leads to a result. `;` identifies a live requirement or realization. [Examples](symbols.md) | Reading a path, asking a relationship question and passing an argument have different resolution rules. A dotted ID can conceal a different link. |
| Let an author select one of five identical copies and use it again. | [Five-copy checks](../tests/inspection/subjects.cpp) separate the selected ID, the changing field, the captured number and a live minimum. A choice survives preview. | A captured list freezes which IDs it contains. Its members can change. Comparing results with `==` does not establish that the routes or evidence were identical. |
| Infer requirements from use while a design is incomplete. | [Operative](../tests/discovery/requirements.cpp) acquires expected fields before it exists. [ShieldHealth](../tests/inspection/relationship_discovery.cpp) gains more precise requirements one link at a time. | A particular card can supply a working path without proving that every Card has it. Missing information gets different treatment in queries and declarations. |
| Let the same question become a reusable rule. | The [compact and expanded filters](../tests/inspection/filters.cpp) agree on eligibility, including a failed prerequisite. | Naming a free question with `:` keeps an answer. Declaring a filter with `::` creates membership. Only the latter requires a leading selector. |
| Make Filter and Action available everywhere. | [Native contracts](../src/language/native.strix) work without choosing a Universe. [Strata](../universes/strata.strix) adds Exclusion, Loss and Gain. [Strix classifies attached policies](bootstrap.md) from their own contracts before a World exists. | The [linker](../src/compiler/universe/link.cpp) recognizes a selector paired with a predicate or mutation. New kinds of operation still need implementation support. |
| Choose collection semantics once per Universe. | [A custom policy](../tests/integration/strata/collections.cpp) names the families, opening field and reverse link. | The host still chooses which transfers to bind and how to initialize owned collections. |

## What the standard tools open

Run `./build/strix examples/tutorial` from the Strix root. The same
[project](../examples/tutorial/strix.project) opens from a member file
or the manifest. Use `--show-project` to check the exact source list.
No project name selects a different opening in the standard tools.

| At the opening | Answer | What determines it |
| --- | --- | --- |
| `^Guard ?count` | 5 | Each [request](../examples/tutorial/cards.strix) creates one identity. |
| `? _.Owner -> @North` | c1 and c4 | The [opening links](../examples/tutorial/links.strix) supply ownership. |
| `? @Repair.target -> _` | c2, c4 and c5 | The rule reads each copy's current HP and its default. |
| `:preview Repair c5` | 3 to 4 HP | The projected state drops c5 from Damaged. |
| `^Damaged ?count` | 3 | Preview leaves the current state intact. |

Compare the [practice deck](../tests/application/deck_play.cpp). The
[World](../tests/fixtures/decks/match.strix) declares the transfer routes.
[Strata](../universes/strata.strix) specifies the collection vocabulary.
The [test host](../tests/fixtures/decks/setup.cpp) makes the copies and
binds the [adapter](../examples/card_zones/zones.cpp). The [runtime](../src/runtime/zones/collections.cpp)
keeps their order and identities. An embedder can change the opening
without teaching either standard executable to recognize the project.

## Where the same notation can surprise you

### Prompt and source files share the interpreter

- [x] A new Strix expression works interactively without changing the prompt. The [session](../src/application/session/session.cpp) accepts source, executes requests on the active World and returns typed results. The prompt owns input history, completion, display and session commands.

The [headless parity tests](../tests/application/session.cpp) compare direct input, bindings and output with file evaluation, including [negative positions](../tests/inspection/positions.cpp), diagnostic types, detection phases and failed loads. The session test links without the terminal. [Browser input tests](../tests/inspection/inputs.cpp) cover previews and confirmation.

### When does a missing fact count as false?

Try these in a fresh tutorial World. The spelling `PH` is deliberately wrong.

| Prompt | Observed result |
| --- | --- |
| `? ^Player or _.HP < 4 ?count` | 5 |
| `? _.HP < 4 or ^Player ?count` | 3 |
| `? ^Card and _.PH < 4 ?count` | 0 |
| `^Card >> _.PH < 4 ?count` | Missing integer field on Card |

North and South have no HP field. In the first line, `^Player` succeeds
and the evaluator skips the read. Reversing the clauses reaches a missing
field and [ends that candidate's test](../src/interpreter/functions/engine.hpp)
before it reaches the alternative. The last line has a known Card schema.
The free question starts across the whole World.

**Open decision.** Should an unavailable read prevent a later alternative from proving the match? The current result depends on evaluation order. Until that is settled, put a sufficient membership test first and use a typed source to check field names.

A related distinction is visible in a fresh duel. `@Bea.Lief` reports a missing field. `? @Bea.Lief -> 5` returns false and `? @Bea.Lief -> _` returns an empty list. [Relationship traversal](../src/discovery/relations/match.cpp) found no matching fact. That answer alone cannot distinguish an absent field from a misspelling. After `Heal Bea`, `^Wounded ?exists` is true while `^Wounded ?count` is zero. Existence of the population and presence of members answer separate questions.

### Does the dot identify a name or follow a link?

A qualified identity can be spelled exactly like a path to another
individual. Give them separate destinations in a scratch file and
open it as an explicit source.

```strix
# Give the qualified ID and the link different destinations.
:: Player _
    ; Shield : ^Shield

:: Shield _
    HP : ^Integer

; Ada ^Player
    Shield -> @chosen

; Ada.Shield ^Shield
    HP : 20

; chosen ^Shield
    HP : 18

:: ReadHP -> ^Integer
    ; player : ^Player

    -> player.Shield.HP
```

| Ask | Result | Reason |
| --- | --- | --- |
| `@Ada.Shield.HP` | 20 | The longest known ID is Ada.Shield. |
| `? @Ada.Shield -> _` | chosen | The question reserves Shield as the relationship name. |
| `ReadHP Ada` | 18 | The parameter starts at the Player and follows the link. |
| `player : Ada` then `@player.Shield.HP` | 18 | The alias gives the path an unambiguous starting point. |

**Current rule.** [Address lookup](../src/runtime/addresses.cpp) and [relationship parsing](../src/runtime/relations/questions.cpp) resolve the examples above consistently within their respective scopes. **Open decision.** Should introducing a qualified ID be allowed to redirect an existing field path? Use distinct IDs where a relationship can change independently.

### What can be inferred from a selector?

In a fresh duel, `? ^Heal` finds Bea just as `? Heal` does. Yet a live function argument declared as `; subject : ^Heal` is invalid. [Selection](../src/runtime/selection/selection.cpp) can ask whom an operation admits. [Lineage](../tests/integration/strata/dynamic.cpp) records membership separately. Prefer `? Heal` or `? @Heal.target -> _` to make the question explicit.

In the tutorial, `? _.HP < 4` and `hurt : ? _.HP < 4` work, while `:: Low ? _.HP < 4` is [rejected](../src/frontend/requests.cpp). The [named filter](../examples/tutorial/cards.strix) starts with `^Guard`. Its selector limits the search to Guards and supplies a contract for the predicate.

### How strong is the answer?

| Evidence | What follows | Limit |
| --- | --- | --- |
| [Static partition](../tests/integration/strata/states.cpp) | With direct integer comparisons, Vitality covers the domain exactly once. Changing Alive to `>= 0` overlaps Critical at zero. | Comparing two fields can leave coverage unknown until a live or projected state exposes a conflict. |
| [Field dependency](../tests/integration/strata/evidence.cpp) | Changing Life can require checking Wounded. | A dependency alone establishes neither a change nor a reachable future. |
| [Eligibility and preview](../tests/runtime/preview.cpp) | The target qualifies now. Preview also calculates a particular proposal and checks its consequences. | Overflow can still defeat an eligible action. An actor may lack control. Preview reserves nothing. |
| [Recorded evidence](../tests/inspection/input_log.cpp) | A prior input can retain the original observations even after the subject changes. | The log holds reports for the session. A report cannot answer arbitrary questions about an earlier World. |
| [Iteration](../tests/inspection/iteration.cpp) | A late refusal during a group heal leaves the earlier players' Life unchanged. | A final action in a pipeline does not by itself describe a general sequence of operations. |

## What can the author compose next?

The same operation can be available at one level and missing at another. The following distinctions explain why a working prompt example can still leave a language gap.

| Starting point | Available now | Still open in authored rules |
| --- | --- | --- |
| A population | Filter, retain, capture, count, take one minimum, draw one random ID, iterate a final operation. [Selection](../tests/inspection/subjects.cpp) | General sorting, aggregating values, selecting all tied leaders and sampling several distinct members with a shortage policy. |
| A function | Read paths, call helpers, branch, recurse, return values and construct ordered results. [Field readers](../tests/integration/bootstrap/fields.strix) | Reuse the effects of a prompt command inside a pure expression. |
| An opening | Realize one request per integer combination. [Ranges](../tests/inspection/ranges.cpp) | Generate ordered decks from a count table, shuffle and deal from authored setup alone. |
| A change | Preview a checked write, inspect the difference and re-evaluate dependent memberships. [Duel](../tests/integration/strata/duel.cpp) | Have another declaration react once to an actual transition and attribute that transition to the invocation that caused it. |
| A saved position | Reload ordinary instance values and live links as a new opening. [Records](../tests/inspection/changes.cpp) | Restore zone order, pending decisions and the original causal history from those records. |

## Longer scenarios

These questions cross several language features. A focused test can
establish one step while the complete scenario remains open.

| Problem | Coverage today | What would settle the rest? |
| --- | --- | --- |
| Who may act? | **Authored.** The [filter test](../tests/inspection/filters.cpp) checks a prerequisite, a refinement and an action target. Using both turns changes eligibility. | Distinguish the roles of an optional recipient and a required input even when both currently select the same individuals. |
| Credit exactly what was taken | **Host-assisted.** [Transfer](../tests/integration/strata/transfer.cpp) moves five, then one. A refusal leaves both quantities intact. | Require a fresh debit in the authored operation, amend a request and recover without reusing earlier credit. |
| Gain Life lost this way | **Host-assisted.** [Pulse](../tests/integration/strata/pulse.cpp) pays 7 or 8 with the same writes depending on which invocation owns the middle hit. A cap gives 4. | Let the author identify the responsible invocation and total its actual losses without a C++ accumulator. |
| Last completed period | **Open.** Current state and input reports are available. | Close nested periods and select the correct scorers. Distinguish unavailable evidence from no score. |
| A pending choice loses a candidate | **Open.** An action rechecks its target. | Restore a pending choice after one candidate leaves. Reject that ID without consuming the other choice. |
| Move the same item between ordered zones | **Partial.** [Card transfer](../tests/application/deck_play.cpp) preserves IDs, order and reverse lookup. | Apply the same test to a crate, pair departure with arrival and reject a second load at capacity. |
| Every opponent attacked, then drain the leaders | **Partial.** Capturing a population retains its IDs. | Establish participation per opponent, keep all tied leaders across changes and a saved choice, then reward only losses caused by that action. |

## Evidence and scope

The examples record behavior of the linked fixtures. To check the
[registered suite](../tests/CMakeLists.txt), build and run
`ctest --test-dir build --output-on-failure`. The test count depends on
which optional tools are available. These checks measure behavior.
They do not measure line or branch coverage. The [publication check](publication.md)
also exercises an installed copy outside the source tree.
