# Strix capabilities, gaps and goals

**Can an author use what Strix discovers to express the next part of a design?**

In the [duel](../tests/fixtures/duel/duel.strix), a single change to Ada's Life makes her Wounded and eligible for Heal. The author declares the conditions once. Strix follows them when selecting a target, explaining a refusal, previewing a hit and checking a live function argument. That is the kind of composition we want to preserve as more things interact.

The [foundational premise](architecture.md) goes further. Knowledge established by Discovery should itself be available for expression, composition and interaction. Today Strix can explain some things that an author cannot yet use in another declaration. **Closing that gap is the first priority proposed here.**

Read this alongside [Strix language goals](goals.md). That guide asks what Strix can establish from a description of a World and how it should justify each answer. This assessment asks what the author can build with those answers. The capability priorities below complement the reasoning phases in that guide. They describe dependencies between authoring capabilities, without prescribing a release schedule or new syntax.

[Current capabilities](#current-capabilities) · [Seven gaps](#seven-gaps) · [Development order](#proposed-development-order) · [Benchmarks](#benchmarks)

## Current capabilities

This assessment describes the implementation with dynamic lineage, live function requirements and `:relations`. The ratings describe how far each capability serves the original design goal. Use the examples and tests to reassess these boundaries as the language develops.

| Capability | Assessment | What an author can rely on today |
| --- | --- | --- |
| Declaration | Strong | Describe shapes, inherited fields, defaults, typed tables, functions and opening requests. Load an incomplete World and supply missing declarations later. |
| Identity | Strong | Distinguish a definition, a particular live copy and the address of either. Two copies have independent IDs and values. [Copies and addresses](../tests/fixtures/lineage.strix) |
| Lineage | Strong | Follow declared ancestry and compose derived memberships. A live parameter can require `^Alive` and use the Player schema before any player exists. [Dynamic lineage tests](../tests/integration/strata/dynamic.cpp) |
| Expression | Strong | Compose read-only functions with multiple arguments, inferred types, local bindings, conditionals, recursion, references and live identities. [Functions](functions.md) |
| Discovery | Substantial | Trace uses, infer field requirements, expose missing or incompatible definitions, identify some contradictions and establish some bounds and consequences. [Incomplete Worlds](../tests/fixtures/discovery) |
| Selection | Substantial | Narrow a source, combine alternatives, test membership and derive named outcomes. Ask who qualifies and why. [Filter, count, choose and act on a population](manual.md#ask-a-question). General sorting and aggregation remain open. |
| Mutation | Limited | Check a target, propose changes to one or more Boolean, integer or single live fields on that subject, then validate and apply them together. Rejection or arithmetic failure leaves the subject unchanged. [Runtime](../src/runtime/world.cpp) |
| Relationships | Partial | Traverse references, ancestry, derived memberships and action eligibility. A host can still hold relationships that Strix cannot follow. [Live relationships](../src/runtime/relationships.cpp) |
| Inspection | Strong | Navigate definitions, dependencies, current values, admission decisions and proposed consequences in the author's vocabulary. [Inspection](../src/inspection) |

### How far does this meet the original promise?

The strongest results are readable declarations, stable identity and the ability to understand an incomplete design. An author can ask what Heal requires before any player exists, who qualifies now, why Ada fails a check and what one hit would change. The same declarations answer all four questions.

Discovery of general consequences is still developing. For example, the [current analysis](../src/discovery/expressions/bounds.cpp) can combine certain direct integer comparisons and detect contradictory bounds. A comparison between two fields, a helper call or a custom policy can leave the result open. The [reasoning experiments](goals.md#phase-2-reason-from-existing-declarations) explore how to go further. Their conclusions have a different status from answers available in the interpreter.

The duel demonstrates emergent behavior on a small scale. The open question is whether the same economy of expression survives a substantial system of interacting entities. The [deck example](../tests/fixtures/decks) already exposes the boundary between the author's World and the host.

### What the existing distinctions buy us

In the lineage example, `:: Ada ^Player` declares a reusable definition. Each `; Ada_1 ^Ada` or `; Ada_2 ^Ada` realizes a distinct copy. `@Ada_2.Life` reads that copy. `@Ada_2.^.Life` follows the declared link to Ada. A copy can inherit a default of 10, start at 7 and currently have 2 Life. All three values have different meanings.

In the duel, `; Ada ^Player` directly realizes a player. After one hit, `:relations Ada` reports these incoming relationships.

```text
@Alive is -> @Ada
@Wounded is -> @Ada
@Hit target -> @Ada
@Heal target -> @Ada
```

The first two contribute to Ada's dynamic lineage. The last two say which actions admit her as a target. Eligibility for Heal never makes Ada a `^Heal`. Admission also leaves open whether calculating and validating the change will succeed. These distinctions must survive composition, inspection and execution.

## Seven gaps

### 1. Use discovered knowledge in further expressions

The duel already supports this declaration.

```strix
:: RemainingLife -> ^Integer
    ; subject : ^Alive
    -> subject.Life
```

Discovery follows Alive to Player and checks the field against that schema. At each call, the evaluator checks the particular player's current membership. This works through helpers and in projected states.

The [duel](../tests/fixtures/duel/duel.strix) also lets a function read the outcome itself.

```strix
:: VitalityOf -> _
    ; subject : ^Player
    -> subject.Vitality
```

**Working case.** At the start, `VitalityOf Bea` and `@Bea.Vitality` both yield `^Alive`. After `Hit Bea` they yield `^Critical`. [Expression lookup](../src/interpreter/functions/resolve.cpp) and Inspection read the same [decision](../src/runtime/selection/predicates.cpp). Player needs no writable Vitality field. A host can retain the evidence for each call with [`World::observe`](../src/runtime/evaluation.cpp).

**Still open.** An author can reuse the selected outcome. Giving declarations access to the supporting evidence, relationships and proposed consequences remains a separate question.

| Knowledge | Available today | Goal for composition |
| --- | --- | --- |
| Stored values and declared ancestry | Addressable in inspection and expressions | Preserve identity and the distinction between current, opening and declared values. |
| Dynamic membership and named outcomes | Usable as selectors, predicate tests and live requirements. Expressions and Inspection can read named outcomes. | Preserve the subject and evidence when reasoning about a result in another context. |
| Eligible subjects and incoming relationships | Reusable through questions such as `patients : ? @Heal.target -> _` | Expose the evidence for each match to authored computations. |
| Dependencies and proposed consequences | Available through discovery, traces and previews to varying degrees | Decide which findings can be referenced as values and how their assumptions and evidence travel with them. |

A guarantee from declarations, an observation of Ada now, a prediction about one proposed hit and an unresolved question have different scopes. Preserve that scope when reusing the answer. An unanswered question must not silently become false.

### 2. Make relationships part of the World

An author should be able to declare, establish, follow and change relationships such as a player owning a deck, a deck containing cards in order, two players belonging to a team or a player equipping a sword. From either end, Discovery should be able to explain what establishes the relationship.

The [deck match](../tests/fixtures/decks/match.strix) now declares zones and transfer routes. The World keeps the ordered live IDs. After `Ada.Draw`, inspect `@Ada.Hand` and use `:relations` on the drawn ID to follow it back to Ada. The [play tests](../tests/application/deck_play.cpp) check both directions. The [relationship reference](relationships.md) covers live paths, directed and symmetric declarations, questions and reusable populations. An authored action can replace a single live binding. Changes to collections use the transfer machinery. Saving the instance records alone cannot restore the deal.

Keep one authoritative account of each relationship. A reverse lookup should follow the same fact. Establish whether the fact was supplied, derived or proposed before deciding which operations may change it.

### 3. Operate on collections and multiplicity

Creating another copy already makes another thing. The next question is how to use many distinct things together. Typed tables and `? Wounded` give us starting points.

| Operation | Question an author should be able to express |
| --- | --- |
| Selection | Which living allies of Ada are wounded? |
| Projection | What is the cost of each card in Ada's hand? |
| Aggregation | What is the total cost of this deck? Which player has the least Life? |
| Ordering | Which card is first? |
| Cardinality | How many creatures are in play? |
| Combination | Which members of Ada's team also qualify for Heal? |

The [working examples](subjects.md) cover live and captured selections, counts, a single minimum or random choice and ordered iteration. See [coverage and open questions](coverage.md#what-can-the-author-compose-next) for the remaining limits. A request for three randomly selected eligible targets also raises questions about distinct identities, insufficient candidates and how to reproduce a choice. Preserve the difference between three copies of one card definition and one card referenced three times.

### 4. Generalize actions and effects

[Combat](../tests/fixtures/functions/combat.strix) can compute `Damage attacker defender` and test whether two particular combatants can hurt one another. The deck example lets `Ada.Attack Bea` resolve an action on one live player and apply it to another. A Strata action can accept a second live participant, as in [ChangeControl](relationships.md#changing-a-live-binding). All [mutations](../tests/fixtures/actions/rotation.strix) still address the selected subject.

Allow actions to bind several participants, check their relationships, change several fields or instances, create or remove instances, transfer membership between collections and compose other actions. A coordinated change should succeed or fail as a unit. Preview should explain the whole proposal without writing. Execution should recheck its assumptions before committing. A refusal should explain the deciding requirement and leave every participant unchanged.

### 5. Let authors construct a World

The [range tests](../tests/inspection/ranges.cpp) open a grid of 30 Cells by combining five values of X with six values of Y. Creating instances from a collection of definitions and quantities is the next problem.

> For every player participating in this match, create a deck from their selected deck list, create the specified number of copies of each card, shuffle the resulting collection and draw five cards.

The [deck setup](../tests/fixtures/decks/setup.cpp) currently validates the lists, realizes the cards and shuffles in C++. The goal is to express conditional and repeated creation, initialization from existing definitions, initial relationships, generated collections and setup parameters within the design. The author should be able to trace a dealt card back to its definition, the requested quantity, the deck list and the player.

### 6. Distinguish state, events and causality

| Statement | What it requires |
| --- | --- |
| Ada is Dead. | A membership in the current state. |
| Ada died. | A transition into Dead, with a before and an after. |
| Bea killed Ada. | Evidence connecting that transition to a particular action and participant. |

Strix can evaluate the first and preview a particular change that would produce the second. It lacks a general authored way to react to transitions or retain their causes.

The intended range includes discarding a hand when a player dies, drawing at the beginning of a turn, rewarding an owner whenever a creature takes damage, removing an effect after three turns and ending a match when the last opponent dies. Repeatedly inspecting a dead player must never cause the death response to run again. Previewing a death must leave the live match untouched.

### 7. Expand what a Universe can express

[Strata](../universes/strata.strix) and [Inventory](../tests/fixtures/inventory/universe.strix) demonstrate that authors can supply different names, bindings and policies. The [current linker](../src/compiler/universe/link.cpp) recognizes a fixed set of clause types and ultimately maps each role to [membership or update](../src/language/universe/roles.hpp). A fundamentally new kind of operation still needs C++ support.

The design question is how few general capabilities Strix must supply for Universe authors to compose substantially different behavior. Use the following as an ownership test. The boundaries remain proposals.

| Strix capability | A Universe might define | A World might declare |
| --- | --- | --- |
| Identity and relationships | Ownership and containment | Ada owns this deck. |
| Selection and computation | Filters and damage rules | Wounded and the damage from Sting. |
| Coordinated change | Actions and transfers | Heal and Draw. |
| Transitions and ordering | Events, turns and phases | A card is drawn during upkeep. |

Use the development categories in [Phase 1](goals.md#phase-1-understand-the-world) to ask who supplies the vocabulary, theory and structure, what Inference can establish, what Runtime may change and what Inspection should expose. Several questions may share one implementation. Preserve the author's readable declaration even when answering it requires sophisticated reasoning.

## Proposed development order

The seven gaps describe what is missing. The sequence below proposes what to tackle first. The breadth of Universe contracts is a design question throughout. Broader discovery is the final test of whether the new capabilities still compose and remain understandable.

| Priority | Capability | Evidence of progress |
| --- | --- | --- |
| 1 | Reusable discovered knowledge | An expression can consume the result of Vitality without restating its tests. |
| 2 | First-class relationships | Starting from either a player or a card, follow the same ownership and containment facts. |
| 3 | Collections | Select, combine, order, count and aggregate the resulting identities. |
| 4 | Generalized effects | Preview and apply one coordinated change involving several participants. |
| 5 | World construction | Realize the deck example from declarations and supplied setup parameters. |
| 6 | Events and transitions | React once to an actual transition and explain its cause. |
| 7 | Broader discovery | Reason about interacting effects and possible futures, with explicit evidence and limits. |

[Phase 5 of the language goals](goals.md#phase-5-use-what-was-discovered) describes the broad ambition of composing discovered knowledge. The first priority here is a small instance of that ambition using a decision Strix already evaluates. More advanced guarantees and exploration can grow alongside it. Across all seven priorities, distinguish a dependency from a demonstrated change, a possible future from a reachable one and a successful example from a guarantee.

## Benchmarks

Use these as design tests before introducing game-specific mechanisms for inventories, abilities, turns or events. Each should be expressible through general capabilities that another World can reuse. The descriptions leave syntax open.

### A. Heal another player

> Ada can spend one Mana to heal a different wounded member of her team by up to five Life, without exceeding their FullLife.

Keep this separate from the existing duel rule. That rule adds five and can exceed FullLife. The benchmark introduces a healer, a recipient, a relationship, a cost and a cap.

- Starting with Ada, find everyone she can heal. Starting with Bea, find everyone who can heal her. Explain why Ada cannot heal herself and why a wounded opponent is excluded.
- With Ada at one Mana and Bea at eight of ten Life, preview a cost of one Mana and a gain of two Life. Show which memberships and available actions would change for each participant.
- On success, Ada has zero Mana and Bea has ten Life. Bea leaves Wounded. Explain what becomes possible or ceases to be possible and which conditions account for it.
- If Bea recovers or Ada spends her Mana before execution, recheck the request. A refusal must leave both players as they were immediately before the attempt.

### B. Draw a card

**Working case.** The [practice deck test](../tests/application/deck_play.cpp) compares `:preview Ada.Draw` with `Ada.Draw`. The adapter refuses an empty draw. Authoring an alternative response remains open.

> Ada draws the first card from her deck into her hand.

- Before the draw, identify Ada's deck, its first card and that card's definition. Distinguish the particular card from another copy of the same definition.
- Preview the change to both collections, their sizes and the remaining order. The live deck and hand stay unchanged.
- After the draw, the same card ID appears in Ada's hand and has left the deck. No copy was created or destroyed. Follow the relationship back from the card to Ada and explain what changed.
- Let the World or Universe specify what happens on an empty draw. Inspection should explain the chosen rule and any resulting effects.

The first benchmark tests whether distinct subjects can participate in one explainable decision and change. The second tests whether a thing can change its relationships while keeping its identity. Both measure progress by **how much more an author can build from the same small set of declarations without reconstructing what Strix already knows.**
