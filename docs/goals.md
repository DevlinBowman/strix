# Strix language goals

**How much can an author discover, express and do by declaring one more thing?**

Keep the declaration readable. Give the author more ways to use what it means. The author should be able to follow a consequence back to the words that established it, then use that knowledge in another declaration without rebuilding the reasoning.

This is a development guide. [Architecture and terminology](architecture.md) describes the current system. [Functions and expressions](functions.md) describes the working syntax. Phase 1 below reviews the architecture. Later phases are goals. Examples marked **sketch** leave their notation open. An **experiment** records evidence from an isolated prototype, outside the shipped interpreter.

[Readability](#readability-through-symbols) · [Phase 1](#phase-1-understand-the-world) · [Questions](#what-can-we-ask) · [Reasoning](#phase-2-reason-from-existing-declarations) · [Inspection](#how-should-inspection-express-a-finding) · [Guarantees](#phase-3-declare-guarantees) · [Exploration](#phase-4-explore-possible-runs) · [Composition](#phase-5-use-what-was-discovered) · [Prior work](#what-to-borrow) · [Development order](#development-order)

## Current objective

The current objective is to find out how much of Strix an author can express through Assert, Match, Derive and Change. The [language specification](specification.md) records implemented behavior.

Use [Repair](../examples/tutorial/cards.strix) to follow one question from declaration through matching, preview and execution. The tutorial opens with three damaged cards. Repairing `c5` leaves two. Can an author explain the difference and use the answer in another rule without repeating the eligibility test?

An author should be able to leave any kind of position open, ask for the information used or produced during evaluation and choose what to retain. When an answer is incomplete, expose what is missing and why. A search that could not finish must be distinguishable from a complete search that found nothing.

An expression should be able to describe an action, examine its consequences and use the answer in another computation. An action may compose other actions. Let the author choose which steps see earlier changes and which must succeed together. One enclosing action still proposes one transition of the World. Inspection and ordinary reads cannot publish it.

These are the remaining design decisions.

| Investigation | Decision to make | Tutorial example |
| --- | --- | --- |
| Information | How does the author distinguish a live request, a captured answer and the evidence from one execution? | A card keeps its identity while its HP changes. A captured value and a live field can disagree after a repair. |
| Specification | How does the author distinguish a reference, an application, a question and an instruction to execute? | `[Repair c5]` names a request. Executing it changes HP. |
| Matching | How is the search domain determined, how are pairings preserved and how does the author inspect a partial answer? | The author may need every damaged card, its owner or the pairs that satisfy both requirements. |
| Derivation | How does an author select a state for evaluation and follow the reasons for a result? | A preview can ask whether `c5` would still qualify as damaged after one repair. |
| Change | Which information can an operation establish, replace or withdraw? When do cooperating operations see each other’s effects, and when must the whole result be valid? | The two steps of `RepairPair` share one outcome. The second step needs the HP established by the first. |
| [Box](#box) | Which instances belong to this run, what can they see in the enclosing World and what survives when the run ends? | Finish a match, keep its result and discard the cards, zones and pending choices created for it. |

The [open specification decisions](specification.md#161-where-a-design-decision-is-still-needed) cover missing facts, qualified names, equality and evidence. [Coverage](coverage.md#what-can-the-author-compose-next) distinguishes what authors can already express from what still takes host code.

## Readability through symbols

**An author should be able to scan a Strix file for structure before reading it for meaning.** This is a core design constraint on every extension to the language. The symbols show what each name is doing. The author gets to choose words that make sense in their World.

Read down the left edge of these excerpts from [the duel](../tests/fixtures/duel/duel.strix), then across each line.

```strix
:: Wounded ^Filter
    is : ^Alive
    where : Life < FullLife

:: Heal ^Action
    target : ^Wounded
    change : Life + 5
```

The two `::` marks let you find both definitions at a glance. Within each definition, `:` separates a binding from its value. Follow `^Wounded` back to `:: Wounded` and the requirement for healing leads straight to the comparison that decides it. The reader can follow that path even on paper.

Keep that pattern in Inspection. Ask `@Wounded` for the declaration or `? Wounded` for its current members. After `Hit Ada`, inspect `; Ada`. Her opening declaration still says `Life : 10`. The live view shows `* Life : 5`. The field keeps its familiar shape. One mark tells you how the value relates to her starting state.

**Use symbols to consolidate related ideas across scopes.** Start with the relationship SDOS established. The [symbol library](symbols.md#one-arrow-through-four-scopes) follows `->` from a directed relationship to a function signature, its result expression and the answer to a call. Each scope supplies more of the meaning while the reader keeps the same sense of direction.

### Reviewing a change to the notation

- **Read it in plain text.** Keep one binding per line. Use spacing and indentation to make groups easy to see. [Markers and clauses](functions.md#indentation-is-for-readers) carry the structure even when the indentation disappears.
- **Reuse a familiar form for a familiar relationship.** Keep `^` and `@` attached to the names they qualify and leave space around the binding `:`. Before adding a symbol, show two meanings a reader needs to distinguish and why the existing forms leave them ambiguous.
- **Follow one name from source to result.** Put the declaration, a question and its answer side by side. Can the reader tell what the author supplied, what Strix inferred, what is live and what a proposed change would do? Can they tell when a command will act?

If a shorter spelling makes those distinctions harder to see, keep the more readable form.

## Phase 1. Understand the World

The [relationship reference](relationships.md) follows one Card through declarations, inferred requirements and questions with open positions. A definition makes a binding expected. A realization supplies a particular value. A question can reuse either declared or inferred facts.

### A map for developing the language

```text
Universe
    Semantic contracts
    Available concepts
    Permitted operations
    Guarantees

World
    Vocabulary
    Theory
    Structure

Inference
    Discovery
    Validation
    Explanation
    Prediction
    Planning

Runtime
    Realization
    Execution
    State transitions

Inspection
    Observation of all of the above
```

Keep these categories even where they never acquire a keyword, declaration, directory or screen. They help us decide what we need to understand. A single declaration can contribute to several categories. A single computation can answer several kinds of question.

| Perspective | Question | In the [duel](../tests/fixtures/duel/duel.strix) |
| --- | --- | --- |
| Universe | What meanings, operations and guarantees are available across Worlds? | The [Strata Universe](../universes/strata.strix) lets a Filter narrow its source while preserving the identity of the subject. An Action checks its target before proposing a change. |
| World · Vocabulary | What can we name or refer to, and what shapes and signatures do those names have? | `Player`, `Life`, `FullLife`, `Vitality`, `Alive`, `Wounded`, `Heal`, `RemainingLife` and the identities of Ada and Bea. |
| World · Theory | Which definitions, relationships, conditions and changes give those names meaning? | `Alive` requires positive Life. `Wounded` narrows Alive. `Heal` requires Wounded and adds 5. |
| World · Structure | Which particular objects, relationships and values are supplied or realized in the situation under consideration? | Ada opens at 10 of 10. After one hit her live Life is 5. A preview can consider that value before any write. |
| Inference | What follows from the contracts, declarations and any facts relevant to the question? | Heal requires a living player. Ada initially fails Wounded. Hitting her would make Heal available. |
| Runtime | What gets realized, evaluated or changed in this run? | Realize `; Ada`, check `Hit Ada`, compute its proposal, validate the projection and write Life once. |
| Inspection | How can the author see and follow the evidence? | From `@Heal` follow the requirements to `@Wounded.where`. From `; Ada` follow her available actions back to those same declarations. |

The Universe supplies reusable concepts and their contracts. The World supplies the author's particular design under those contracts. Both can contain names, definitions and functions. Decide ownership by asking **which Worlds should change if this meaning changes?** Changing the wound threshold belongs to the duel. Changing whether refinement preserves the subject belongs to the Universe. Following a reference and evaluating an integer comparison belong to Strix.

### One declaration, several contributions

Consider the existing declaration exactly as an author writes it.

```strix
:: Wounded ^Filter
    is : ^Alive
    where : Life < FullLife
```

1. **Vocabulary** gains the name `Wounded`. Its source gives the subject a Player schema. Other declarations can refer to that name.
2. **Theory** gains a refinement of `Alive` and a comparison on the same player. The link to `Alive` is part of what the author meant.
3. **Structure** supplies the values for a particular evaluation. Bea has 5 Life and 10 FullLife. Her membership follows from those values. There is no second writable fact called `Wounded`.
4. **Inference** can establish that every Wounded player is Alive before a player exists. Given the opening population, it can identify Bea, explain Ada's exclusion and predict the difference a hit would make.

Other declarations cross the same boundaries.

| Declaration | Contributions to the model |
| --- | --- |
| `:: Player _` with `Life : ^Integer` | Names a shape and a field. Constrains the values a realized player can supply. Leaves the number open. |
| `:: Ada ^Player` with `Life : 10` in [lineage](../tests/fixtures/lineage.strix) | Names a reusable definition, establishes ancestry and supplies a concrete value. Many live copies may use it. |
| `; Ada_2 ^Ada` | Requests one particular identity and its starting values. Realization determines the actual record in a run. |
| `:: Vitality ^Filter` | Names one derived property and several individually usable outcomes. The contract requires exactly one outcome per eligible player. |
| `:: Heal ^Action` | Names a rule, designates its eligible subjects and describes a proposed transition. The rule exists independently of any invocation. |
| `:: RemainingLife -> ^Integer` with `; subject : ^Alive` | Declares a signature, promises access to Player fields and demands membership when the function is called. |
| `Ability : @Suppress` in [Sentry](../tests/fixtures/discovery/sentry.strix) | Supplies a reference as a value. A function can follow it while the target of Suppress is still undefined. Knowing the reference grants no permission to act. |

Do not require the author to distribute these contributions over separate sections or repeat the declaration in several files. Preserve both identities when two named concepts happen to have identical implementations.

### How this fits the existing architecture

The four existing perspectives describe how an author encounters the World. The new questions describe what knowledge each perspective can contain or use. There is no one-to-one renaming.

| Existing term | Relationship to the map | Where to look today |
| --- | --- | --- |
| Strix Declaration | The evidence of what the author specified. A statement can introduce vocabulary, assert theory and supply structure together. | [Source records](../src/frontend/read.hpp) |
| Strix Interpretation | Resolves the statements under the selected contracts. Linking may itself require inference, including field and type expectations. | [Compilation](../src/compiler/compile.cpp), [requirements](../src/compiler/rules/requirements.cpp) |
| Strix Semantic Model | The shared representation used to ask these questions. Keep names, uses, typed expressions, relationships and origins connected. | [Symbols](../src/language/symbols.hpp), [catalog](../src/language/catalog.hpp), [expression graph](../src/language/functions/model.hpp), [rulebook](../src/language/rules/rules.hpp) |
| Strix Discovery | The existing capability for finding consequences and requirements. Use Inference to classify this and related questions across the system. Avoid a second engine with the same job. | [Lineage](../src/discovery/rules/lineage.cpp), [partitions](../src/discovery/rules/partitions.cpp), [consequences](../src/discovery/rules/consequences.cpp) |
| Strix Runtime State | The live structure at a moment in one run. The same World also admits questions about opening, partial, projected and other possible structures. | [Opening requests](../src/runtime/opening.cpp), [World](../src/runtime/world.hpp) |
| Strix Runtime | Realization, evaluation and checked transitions. Runtime supplies concrete evidence for an inference and can act on a fresh decision. | [Execution](../src/runtime/world.cpp), [projection](../src/runtime/preview.cpp) |
| Strix Inspection | Presents the declaration, its interpretation and the evidence behind a finding. Preserve the identities behind every navigable result. | [Relationships](../src/inspection/relations.cpp), [requirements](../src/inspection/reports/requirements.cpp), [trace](../src/inspection/reports/trace.cpp) |

The conceptual Strix World spans many possible runs. In the current C++ API, `Program` holds shared rules and opening requests while a `World` object manages one run. Keep the shared rulebook and the state of each run separate even when the same name appears in both.

### Box

**Proposed capability.** A Box is a disposable runtime scope within a World. It knows about the enclosing World and owns the instances created for a particular purpose. Open a Box, realize its participants, run as many steps as needed and discard the local state together when its purpose ends. A session might last until the application closes. A saved game could resume the same Box across many sessions.

Imagine a tournament that opens a Box for each match. Both matches use the same Guard definition. Each has its own copies, turn order and pending choices. The tournament can keep a score after discarding a match. A preview inside a match asks about one proposed future.

**First test.** Open two matches from the same tutorial. Repair `c5` in one. Save it, close it and resume it. That match should still have a Guard with 4 HP. In the other match `c5` should still have 3 HP. Closing one match must never redirect references into the other.

Check the next draw against an uninterrupted run as well. [Reloading a saved position](coverage.md#what-can-the-author-compose-next) currently restores ordinary values and links as a new opening. Two matches can agree on every visible card and still disagree about which card comes next in a deck.

**Open decisions.** Which parent facts stay live and which are captured at opening? Can Boxes nest? How can a Box request a change to its parent? Which results, identities and evidence can outlive it? What must a save preserve to resume the next choice or draw correctly? Reuse Runtime’s existing realization, queries and checked actions as the starting point. Syntax and storage remain open.

### Where the categories overlap

**Discovery and Inference.** Use Inference as the general activity of deriving answers. Keep Discovery as the existing Strix name for helping authors find what follows from their design. The remaining terms under Inference describe purposes that overlap. For example, discovering a gap in Vitality validates a decision. Showing Life 0 explains the gap. A plan that reaches Life 0 uses prediction. One piece of evidence can serve all four purposes. There is no reason to maintain four versions of the rule.

**Interpretation and Validation.** Interpretation establishes what a reference means and can expose missing requirements while doing so. Validation asks whether an obligation holds. It can happen while linking, realizing an opening, checking a concrete proposal or analyzing every possible proposal. Keep the obligation with its contract and reuse the evidence wherever the question arises.

**Structure and Runtime State.** Structure names the part of the question that fixes particular facts. Runtime State supplies one such set of facts. A preview can share every unchanged record with that state and substitute a proposed value for one subject. A hypothetical query can leave a value open. Avoid introducing a competing store of live instances.

**Explanation and Inspection.** Explanation identifies why an answer holds. Inspection lets an author see and navigate it. An explanation should remain available to a function or host without parsing terminal output. A display should never have to rediscover why an action failed.

**Execution and state transitions.** A transition describes the relationship between a before and an after. Prediction can reason about that relationship. Execution realizes one permitted change. Keep one definition of the change, including policies and failure conditions, across those uses.

### Which distinctions earn their place?

Trace each behavior from inputs through evidence to side effects before assigning ownership. This is the Phase 1 review of apparent duplication.

| Apparent split | Common behavior to keep in one place | Difference worth preserving |
| --- | --- | --- |
| Available actions on an instance, eligible instances of an action, a direct check and a function's live input | Use the same selection and membership semantics. `? Heal`, `; Bea` and `@Heal Bea` traverse one relationship in different directions. | A function asks for membership. An action can impose an additional veto. Being eligible for Heal never makes Bea a `^Heal`. |
| Filter, derived property and named state | `Vitality : ^Alive` and `^Alive` read one decision. A named or anonymous decision can supply the same outcomes. | Peer outcomes require exactly one match, independent of order. An ordered `where` and `else` chain selects its first match. A fallback covers gaps only. |
| Preview, admission and execution | All three use the same eligibility check. Preview and execution also share the proposal and projected validation. | Admission alone cannot promise safe arithmetic. Preview reports consequences without writing. Execution rechecks and commits the change. |
| Declaration dependencies, live traces and predicted effects | Follow the same identities through source bindings, calls and field reads. Keep the underlying references available to every analysis. | A possible dependency may never be read. A trace records what ran, failed or was skipped. A prediction uses a particular projected state or explicit assumptions. |
| Native Strata, authored Strata and Inventory | Identify roles by their contracts. Reuse the same selection and update machinery across vocabularies. | Keep each Universe's names, bindings and policies. The [Inventory Universe](../tests/fixtures/inventory/universe.strix) can invert a condition or floor a proposed Count at zero. The [linker](../src/compiler/universe/link.cpp) currently recognizes membership and update through C++. General authoring of new semantic contracts remains open. |
| Declaration, definition, instance and derived membership | Follow one identity at each step. Keep the actual relationship that connected it to the next. | `@Ada_2.Life` reads the copy, `@Ada_2.^.Life` follows the definition. Opening, current and proposed values can all differ. A change marker compares against the realized start. |
| Explanation in a browser, at the prompt or after a refusal | Consume the same decision evidence, with its original rulebook and observed values. | Presentation and navigation may differ. Re-evaluating later could explain a different state. |

One useful test for accidental distinctions is to change only the surface. Rename the Inventory bindings, remove the name of a decision, reorder peer outcomes or approach the same relationship from its opposite end. The underlying result should survive. Change a policy, the scope of a fact or the authority to write, and a different result may be essential.

The [deck host](../tests/fixtures/decks/setup.hpp) prepares the deal. Strix Runtime owns the live zone lists. Inspection can now follow a card back to its player and show the current order. Live paths and open questions compose those facts with predicates and actions. The ordered lists remain authoritative for transfers.

## What can we ask?

Classify an inference by the question and the evidence needed to answer it. Several questions may use the same algorithm. Some can be answered from declarations alone.

| Inference | Author's question | Starting point |
| --- | --- | --- |
| Evaluation | Is Ada Wounded now? | Current membership check |
| Query | Who can be healed? | Current `? Heal` |
| Explanation | Why did Heal refuse Ada? | Current trace of requirements and reads |
| Dependency analysis | Who uses Alive? Which tests read Life? | Current references, expectations and [field dependencies](../src/discovery/rules/impacts.cpp) |
| Progression | What follows from applying Hit to Ada? | Current one-step preview and execution |
| Consistency | Can these requirements all hold at once? | Partial. Some contradictions are established by [bounds](../src/discovery/expressions/bounds.cpp). |
| Completeness | Does every eligible player have exactly one Vitality? | Partial. Exact single-field intervals over a direct model, with live checks for open coverage. |
| Propagation | What must be true in every completion of the supplied facts? | Partial. Types, ancestry and some bounds. |
| Model expansion | Give me one assignment that meets these requirements. | Goal. Keep it hypothetical. |
| Counterexample generation | Show me a violation using my own names. | Limited to particular analyses, including gaps and overlaps. |
| Reachability | Can this state arise from this opening? | Goal. Specify the allowed transitions and search limits. |
| Planning | Which actions would get us there? | Goal. Return a replayable path. |
| Invariant verification | Can any permitted start or change break this guarantee? | Runtime checks openings and transitions. General proofs of preservation remain a goal. |
| Optimization | What is the greatest achievable result or least costly plan? | Goal. Specify the objective, domain and any bound. |

### Be precise about the scope of a claim

| Claim | Evidence required |
| --- | --- |
| Representable | The declared shape and value types can express it. |
| Valid | The applicable constraints hold for that state. |
| Reachable | A permitted path from the stated starting point produces it. |
| Actual | It holds in this run at the observed moment. |
| Inevitable | Every relevant continuation eventually reaches it. Define how termination, stalling and indefinitely ignored choices count before making this claim. |

A possible value in the Theory may be unreachable in a particular match. A condition that holds now may cease to hold on the next action. A dependency means a check may be affected. Establishing that it can actually change requires an example or an equivalent argument.

A result should carry enough context to recover the question, subject, applicable contracts, supplied facts, scope, source declarations, assumptions and limits. Distinguish a proof, a concrete example, an observation, a conservative possibility and an unanswered question. A bounded search that finds no example establishes absence only within that bound. Check that the assumptions admit a case before reporting a useful guarantee about all cases.

### Incomplete knowledge is useful

In [Sentry](../tests/fixtures/discovery/sentry.strix), `Suppress` and `Mobilize` use the same undefined identity. Their expressions already require integer Morale and Movement. [TargetOf](../tests/fixtures/discovery/target.strix) returns `@Operative` before and after the definition arrives. The tower can recharge in between. Loading [Operative](../tests/fixtures/discovery/operative.strix) must keep that charge and resolve only the requirements the new definition actually supplies.

Keep the distinction between recognizing a name, linking its definition, realizing a complete instance and evaluating a demanded expression. An unresolved target and a valid selector with no matches answer different questions.

| Situation | What the author needs to know |
| --- | --- |
| Undefined | `Operative` has a name and uses, but no definition yet. Show the contributing uses. |
| Unbound | `Player.Life` has a type and no concrete value at this address. |
| Unconstrained | An open input has no further restriction established by its uses. |
| Contradictory | No assignment satisfies all of `Life > 0` and `Life == 0`. Identify the conflicting requirements. |
| Indeterminate | Several valid completions give different answers. Show what additional information would decide it. |
| Unsupported | A required operation or policy has no faithful translation in the chosen analysis. |
| Undecided | The reasoning procedure exhausted its resources or returned unknown. Record the limit. |
| False | The condition was evaluated or refuted under the stated facts. |

These distinctions can coexist. A single status field would lose information. A skipped comparison has no result and no reads. A failed parent can block a child even when all its fields exist. Negating an unresolved membership cannot establish a match. Preserve useful results for unaffected declarations and executable branches. Keep arithmetic errors distinct from admission failures.

### Completing a description without changing a match

**Design question.** In an isolated query, supply a Player named Test with `FullLife : 10` and ask for Wounded. Leave Life open. Supply the unrelated Name field as well when realizing a complete duel record.

- **Expansion** can suggest `Life : 1` as one satisfying value.
- **Propagation** establishes `1 ≤ Life ≤ 9` for every such completion.
- **Explanation** can follow the lower bound to Alive and the upper bound to Wounded.
- **Consistency** rejects the added demand for Critical. Alive requires `Life > 0` and Critical requires `Life == 0`.

Keep this facility separate from authoring an opening request. An inferred requirement creates no field or instance. A candidate completion never silently supplies a default, changes the author's declaration or enters a match.

## Phase 2. Reason from existing declarations

### The author never has to encounter solver syntax

The author continues to write this.

```strix
:: Wounded ^Filter
    is : ^Alive
    where : Life < FullLife
```

Follow `Heal.target → Wounded.is → Alive.is → Player`. In the duel, the selected Universe establishes that the comparisons concern the same player. For that player, Discovery can derive the equivalent condition internally.

```text
Wounded = Life > 0 AND Life < FullLife
```

Keep the link from `Life > 0` to the `Alive` outcome of `Vitality`, the second comparison to `Wounded.where` and both reads to the same subject. Preserve the authors' names and reasons even if an analysis simplifies the expression. Without the Universe, structural references remain visible but the refinement guarantee is missing. With a custom policy, account for its actual semantics before claiming equivalence.

**One meaning, several uses.** The [typed expressions](../src/language/functions/model.hpp), [selection paths](../src/language/rules/selection.cpp) and Universe contracts supply the inputs. Runtime evaluates concrete values. Discovery can use native analysis or translate the supported parts of that same model for an optional solver. Inspection explains the result in Strix. Keep solver terms out of declarations, diagnostics and any requirement to understand the language.

### Where to reuse computation

| Current owner | Keep | Extend |
| --- | --- | --- |
| [Bounds](../src/discovery/expressions/bounds.cpp) | Cheap comparisons with literals, conjunctions and checked translations | Relate several fields, Boolean alternatives and arithmetic. Distinguish necessary bounds from exact solutions. |
| [Partitions](../src/discovery/rules/partitions.cpp) | Exact interval checks and concrete gap or overlap examples | Ask whether any eligible subject selects zero or several peers. Include source restrictions and fallback semantics. |
| [Consequences](../src/discovery/rules/consequences.cpp) | The actual required path, write destination and known preservation | Ask which memberships must survive, which can change and which failures are possible. |
| [Impacts](../src/discovery/rules/impacts.cpp) | Candidate dependencies, including helper calls and observers of other instances | Determine whether an action can enable or disable another for a stated subject or in a stated domain. |
| [Preview](../src/runtime/preview.cpp) and [actions](../src/runtime/selection/actions.cpp) | Authoritative concrete proposal, policies and projected checks | Replay solver examples. Compare projected and executed results, including rejections and unchanged state. |

Start with Z3's C++ API as an optional analysis dependency. Keep native checks for questions Strix already answers efficiently. Extend coverage through one translation of supported expressions. Avoid separate translations for gaps, bounds, action eligibility and plans. A solver integration should leave ordinary authoring, execution and inspection usable without it.

Start with integer and Boolean fields, comparisons including field against field, conjunction, disjunction, negation, checked arithmetic, selector ancestry, named decisions, alternatives and the existing one-field mutations. Use the actual destination and expression for both relative and absolute changes. Explicitly limit any analysis that cannot yet handle calls, recursion, policies, addresses or multiple subjects.

For every supported operation, compare solver results with the [evaluator](../src/interpreter/functions/evaluate.cpp) and [arithmetic](../src/language/functions/operations.cpp). Bound signed integers to 32 bits, check intermediate results, preserve truncation toward zero, remainder and division errors, and respect short-circuiting, deferred inputs and branch selection. A mathematical sum outside the range is a potential failure. It cannot be treated as a successful transition. Never approximate an unknown policy by ignoring it and then claim a proof.

When possible, translate examples back to ordinary Strix records and actions. Validate them with Strix. Keep each constraint associated with the contributing source so a contradiction can point to the conflicting declarations. A disagreement warrants investigation and an open result. The solver has no authority to mutate live state.

### Experiment A. Completeness across two fields

The [existing test](../tests/integration/strata/states.cpp) deliberately defers the following kind of comparison to runtime. With Ada at 5 Life and Limit 0, a hit would bring her to the disputed boundary. Preview and execution reject an invalid projection.

```strix
:: Status ^Filter
    is : ^Player
    Up : Life > Limit
    Down : Life < Limit
```

An isolated C++ probe translated the linked comparisons to Z3 and asked whether the number of matching outcomes could differ from one for any two signed 32-bit values. Strix independently confirmed both failing examples.

| Up | Down | Result | Example |
| --- | --- | --- | --- |
| `Life > Limit` | `Life < Limit` | Gap | Life 0, Limit 0 |
| `Life >= Limit` | `Life <= Limit` | Overlap | Life 0, Limit 0 |
| `Life > Limit` | `Life <= Limit` | Complete for this domain | No counterexample |

Equality produces the first two failures. Zero is one witness. If a source excludes equality, those same comparisons need a different conclusion. Recheck the restricted source before reporting a defect. Decide separately when stronger optional findings should affect linking. The current test intentionally exercises the live safety check and should retain that coverage.

### Experiment B. Consequences of Heal

A second probe used the linked duel, the precondition `0 < Life < FullLife` and the checked proposal `Life + 5`. It distinguished successful transitions from proposals that overflow.

| Question about an eligible player | Finding |
| --- | --- |
| Can a successful Heal leave the player Critical? | No. A positive Life increased by 5 remains positive on success. |
| Can a successful Heal leave the player Dead? | No, for the same reason. |
| Can the player remain Wounded? | Yes. At 1 of 10, healing leaves 6 of 10. |
| Can the player lose Wounded? | Yes. At 5 of 10, healing leaves 10 of 10. |
| Can admission succeed but calculation fail? | Yes. Life 2147483643 and FullLife 2147483647 admit the target. Adding 5 exceeds the maximum. |

The overflow example concerns an admissible assignment under the declarations. It makes no claim about reaching that assignment from the opening duel. Signed arithmetic already rejects overflow at runtime.

### How should Inspection express a finding?

**Inspection sketch.** Preserve the readability and grouping below. The bare headers stand for semantic relationships whose notation still needs to be designed. This is a target for later Inspection, separate from the declaration the author must write.

```text
:: Heal ^Action
    target : ^Wounded
    change : Life + 5

    Requires
        ^Player
        ^Alive
        ^Wounded

    Preserves
        ^Alive

    May lose
        ^Wounded

    Cannot enter
        ^Critical
        ^Dead

    Possible failure
        Integer overflow
            Life : 2147483643
            FullLife : 2147483647
```

**Open language design goal. Give each header an explicit designation in the notation.** Decide how a reader recognizes a derived section, identifies its relationship to the subject and follows its evidence without mistaking it for a binding supplied by the author. The labels and indentation above alone leave that work undone. Strix source currently gives indentation no semantic force.

| Header | What the designation must convey |
| --- | --- |
| Requires | Necessary conditions on the subject before an action. Preserve alternatives as alternatives. |
| Preserves | A membership that holds before and is guaranteed to remain true after success. |
| May lose | At least one successful transition removes a membership. Offer the example. |
| Cannot enter | No successful transition in scope enters this outcome. State the scope of the guarantee. |
| Possible failure | An admitted proposal can fail. Identify the failure, the triggering values and the unchanged live state. |

Review existing `Refines`, `Requires`, `Changes`, `Before`, `After`, `Preserves` and `May affect` in [current output](../src/inspection/reports/requirements.cpp) together with the new headers. `May affect` currently reports a conservative dependency. Keep that weaker evidence distinguishable from a demonstrated change. A consequence such as preserving Alive can explain both excluded outcomes through Vitality. Keep one justification and allow the author to follow it from either conclusion.

Apply the [notation review](#reviewing-a-change-to-the-notation) to the same finding in plain text, the browser and a source trace. Decide whether derived sections should be addressable, reusable in expressions or accepted as input. Preserve the distinction between inspecting a claim and asserting a rule. No header spelling or marker is settled here.

## Phase 3. Declare guarantees

A Filter identifies the subjects satisfying a condition. An [Invariant](diagnostics.md) requires the condition to hold for every applicable subject. Both use the same subject binding and predicate machinery.

```strix
:: LifeLimit ^Invariant
    is : ^Player
    where : Life <= FullLife
```

The duel currently has no such guarantee. `FullLife` supplies a comparison threshold. Healing from 8 of 10 to 13 is consistent with the present rule. Declaring a guarantee would give Strix a reason to challenge the design. It would not silently change Heal to clamp the result.

Borrow two proof obligations from Event-B.

1. **Initialization.** Establish the guarantee for the intended opening structures. Include other ways a subject may enter the domain, such as later instance creation, when they are allowed.
2. **Preservation.** Assuming the specified guarantees hold, ask whether any enabled, successful transition can break one. Include changes to other subjects a condition observes. Identify the exact assumptions behind each proof.

Use dependency analysis to find relevant actions, prove preservation where possible and produce a concrete violating transition otherwise. Separately investigate whether a counterexample is reachable from a particular start. Restate it using ordinary instance declarations and actions so the author can inspect it directly.

**Inspection sketch, excerpt for Heal.** The same open question about header notation applies.

```text
:: LifeLimit ^Invariant
    is : ^Player
    where : Life <= FullLife

    Preserved by
        Hit

    Possible violation
        Heal
            Life : 6
            FullLife : 10

            Life : 6 -> 11

    Reachable from
        ; Bea

            Hit Bea
            Revive Bea
            Heal Bea
            Heal Bea
```

A complete analysis must also examine Revive. A Critical player at 0 of 0 satisfies the proposed invariant. Reviving to 1 violates it. The two opening players both have FullLife 10, so this example illustrates the difference between a general obligation and a particular match. Never infer a positive FullLife constraint from the name or the examples.

Discovery can establish some impossible predicates. Runtime checks opening and preservation against concrete values. Keep clear which transition system a report analyzed. A path showing how today's rules violate a proposed guarantee may cease to be executable once enforcement is enabled.

## Phase 4. Explore possible runs

A preview asks about one proposed step. Planning asks for a sequence. Reachability asks whether such a sequence exists. Optimization adds a criterion. The same permitted transitions should support all four questions.

### Experiment C. Can the opening duel exceed FullLife?

An isolated C++ experiment used the existing Strix libraries, Z3 4.16.0 and the unchanged [duel](../tests/fixtures/duel/duel.strix). The probe read linked comparison and update expressions, selection paths, alternatives and starting values. It searched increasing action counts for `Life > FullLife`. Each player's actions read and change only that player's Life with a fixed FullLife, so the search could consider one player at a time. Every step of both paths agreed with Strix preview and execution.

| Step | Bea, starting at 5 of 10 | Ada, starting at 10 of 10 |
| --- | --- | --- |
| 1 | `Hit Bea` → 0 | `Hit Ada` → 5 |
| 2 | `Revive Bea` → 1 | `Hit Ada` → 0 |
| 3 | `Heal Bea` → 6 | `Revive Ada` → 1 |
| 4 | `Heal Bea` → 11 | `Heal Ada` → 6 |
| 5 | Already above FullLife | `Heal Ada` → 11 |

Four and five actions respectively are shortest. The solver excluded every smaller depth, including the opening state. Revive changes the starting point for later increments of 5. That is how the overshoot becomes reachable even though opening Life values are multiples of 5.

An independent breadth-first search using only Strix copied each World, enumerated the eligible targets of Hit, Heal and Revive, applied each available action and visited each distinct pair of Life values once. With the same two players, fixed other fields, no additional instances and no changes to the rules, it exhausted **64 reachable pairs**. The table gives the first depth at which each of Bea's values appeared.

| Bea's Life | Minimum actions |
| ---: | ---: |
| −5 | 2 |
| −4 | 3 |
| 0 | 1 |
| 1 | 2 |
| 5 | 0 |
| 6 | 3 |
| 10 | 1 |
| 11 | 4 |

Life 8 is representable and permitted by the existing duel, yet unreachable for either opening player. Life 11 is reachable. Life 13 is the correct one-step result from the hypothetical 8, yet also unreachable here. These three cases make a useful test of whether an explanation names its starting assumptions.

### What the experiments justify

- Reuse the concrete runtime for small finite explorations. Use a solver where reasoning over unknown values or many combinations saves work. Keep agreement checks between them wherever both can answer.
- Ask which operations can enable, disable or leave another operation available. For example, a hit on Ada enables Heal while a hit on Bea disables Heal and enables Revive. Hit remains available for Bea through Critical. Report changes in actual eligibility, even when the path to eligibility changes.
- Record the opening structure, permitted transitions, goal, bound, action cost and relevant external inputs. Distinguish a path found, a shortest path, an exhausted finite search and a search stopped early. A proposed plan carries no authority to execute.
- Establish what makes two states equivalent for the question. The pair of Life values suffices here. Games with ownership, order, choices, history or cross-instance reads may require much more. Preserve live identities and account for any host state affecting future actions.
- Turn these cases into repeatable acceptance checks before relying on a general implementation. The prototypes used only the expressions and assumptions of the fixtures. They did not implement arbitrary Strix semantics or add a solver to the project.

## Phase 5. Use what was discovered

The long-term goal is for authors to use established relationships, capabilities and guarantees directly in further expressions. If a fact appears only in rendered output, the author still has to reconstruct it.

The companion [capability assessment](capabilities.md) traces this goal from the current limits of derived property access to two [authoring benchmarks](capabilities.md#benchmarks). Healing another player tests cooperation between distinct subjects. Drawing a card tests whether identity survives a change in relationships.

A working precedent is [TargetOf](../tests/fixtures/discovery/target.strix).

```strix
:: TargetOf -> _
    piece : ^Piece

    -> piece.Ability.target
```

The author follows a declaration through a value into another declaration. No lookup table or invocation of Suppress is required. Extend that economy to discoveries. Keep their subject, source, scope and strength available when they become inputs to other computations. A current membership can expire on the next write. A hypothetical possibility cannot authorize a real action. A claim proved under one Universe or set of assumptions cannot be reused unconditionally elsewhere.

### Specificity and implication

Cecil's predicate classes and predicate dispatch suggest two useful questions. Does one classification imply another? If several implementations are intentionally grouped under one operation, which is most specific?

The following independent declarations use existing syntax.

```strix
:: Alive ^Filter
    is : ^Player
    where : Life > 0

:: Healthy ^Filter
    is : ^Player
    where : Life >= 10
```

A reasoning service could establish that Healthy implies Alive by asking whether a Healthy player can fail Alive. Retain the answer separately from what the author chose to declare.

```text
Healthy
    Declared lineage
        ^Player

    Guaranteed membership
        ^Alive
```

This is an Inspection sketch. The implication must never insert a parent link or change the meaning of `^.`. Check for redundant conditions, unreachable alternatives and mutual implication. Equal sets of matches can express different authorial concepts.

**Dispatch sketch.** These three actions have independent names today.

```strix
:: Recover ^Action
    target : ^Player
    change : Life + 1

:: RecoverWounded ^Action
    target : ^Wounded
    change : Life + 5

:: RecoverCritical ^Action
    target : ^Critical
    change : Life = 1
```

Only an explicit author decision could designate them as implementations of one operation. Within such a group, Wounded and Critical each narrow Player. Prove specificity from the complete applicable conditions. Surface overlapping, equivalent or incomparable alternatives where no unique choice follows. Do not infer grouping or priority from spelling, source order or coincident effects. Consider multiple subjects when the language supports them. The grouping syntax and ambiguity policy remain open.

### Descriptions, collections and quantification

Borrow Inform's ability to use a named description wherever a condition, selection or collection is meaningful. Draw on relational algebra, quantified logic and aggregates for the underlying operations. Keep the vocabulary small and composable.

**Expression sketches.** The notation and result types remain open.

```strix
:: AllWounded -> ^Boolean
    -> Every ^Player ^Wounded

:: WoundedCount -> ^Integer
    -> Count ^Wounded

:: Strongest -> _
    -> Highest ^Alive Life
```

An author should be able to test every player, count the wounded, select one qualifying subject, find all tied leaders and apply an operation to a selection using the same concept. Specify the population, whose perspective supplies it, empty-set behavior, identity of results, ordering, ties and whether the selection is fixed before changes begin or evaluated again between steps.

Ranking by Life and distributing 3, 2, 1, 0 by position differs from decreasing per distinct Life total. An amount based on the previous player's actual loss requires ordered resolution and evidence of effects. A tied leader selected before the first loss must keep its identity through later choices. Keep positions, identities, proposed amounts and actual outcomes distinguishable.

## What to borrow

The language goals are independent of particular dependencies. Prefer an implementation where it saves substantial work while preserving Strix's meaning. Borrow a method or design principle where integrating a second language would duplicate the model.

| Source | Contribution to Strix | Intended use |
| --- | --- | --- |
| [IDP and FO(·)](https://dtai.cs.kuleuven.be/pages/software/idp/), [language](https://idp-z3.readthedocs.io/en/latest/FO-dot.html), [inferences](https://idp-z3.readthedocs.io/en/latest/IDP-Z3.html) | Vocabulary, Theory, Structure, model expansion, propagation, explanation and the ability to refer to concepts as values | Adopt the questions and divisions of knowledge. Keep Strix notation and identity. |
| [Linear Time Calculus and IDP³](https://arxiv.org/abs/1405.1523) | Simulation, progression, planning and verification over one dynamic specification | Study how time, initial conditions and external choices enter a question. |
| [Z3](https://github.com/Z3Prover/z3), [Programming Z3](https://theory.stanford.edu/~nikolaj/programmingz3.html) | Satisfiability, implication, examples, conflicting assumptions, bounded search and optimization | First candidate for direct, optional C++ integration. Keep native checks and replay examples. |
| [Event-B](https://stups.hhu-hosting.de/handbook/rodin/release-2014-12-04/html/tut_building_the_model.html) | Guards, transitions, invariants and proof obligations | Separate admission, initialization and preservation. |
| [ProB](https://prob.hhu.de/prob2-ui/), [enabling analysis](https://prob.hhu.de/w/index.php?title=Tutorial_Enabling_Analysis) | Available operations, reachability, counterexamples and effects on other operations | Borrow exploration algorithms and inspection interactions. |
| [Cecil predicate classes](https://projectsweb.cs.washington.edu/research/projects/cecil/www/pubs/predicate-classes.html), [predicate dispatch](https://projectsweb.cs.washington.edu/research/projects/cecil/www/Papers/gud.html) | State-dependent membership, implication, specificity and ambiguity | Extend reasoning about existing selections while preserving authored lineage. |
| [Hazel](https://hazel.org/) | Meaning and useful evaluation during incomplete authorship | Extend expectations and evidence for named missing concepts. |
| [Inform 7](https://ganelson.github.io/inform-website/book/WI_6_4.html) | Reusable descriptions and domain vocabulary | Let one classification participate in many forms of expression. |
| [K Framework](https://kframework.org/docs/user_manual/) | Deriving multiple tools from a semantic definition | Keep one account of each operation and verify agreement between interpretations. |

## Development order

| Phase | Evidence that the work meets its purpose |
| --- | --- |
| **1 · Understand** | Explain which declarations contribute vocabulary, theory and structure. Trace each question to its owner. Identify where apparent distinctions collapse and where losing a distinction changes meaning. This document records that review. |
| **2 · Reason** | Keep the duel source unchanged. Establish two-field coverage, explain the consequences of Heal, preserve unknown results and check the same examples with and without the optional solver. Design the missing Inspection header notation before presenting new sections as language output. |
| **3 · Guarantee** | Express one guarantee once. Distinguish bad openings, potentially violating changes and replayable reachable failures. Decide what enforcement means. |
| **4 · Explore** | Reproduce the duel paths, minimum lengths and reachable set. Compare a second World, including a different policy. Report search limits honestly. |
| **5 · Compose** | Use a discovered relationship in another expression without rewriting the rule. Preserve identity and the conditions under which the answer holds. |

For each extension, follow one declaration through its uses, concrete behavior, hypothetical behavior and explanation. Repeat with an incomplete World and another vocabulary. The [parity tests](../tests/integration/strata/parity.cpp), [state tests](../tests/integration/strata/states.cpp), [preview tests](../tests/runtime/preview.cpp) and [expression tests](../tests/language/expressions.cpp) give starting cases. Preserve the ability to use the language without the extra analysis.

**Measure progress by what Strix can establish from the same readable words.**
