# 4. Inference and verification

[Contents](../README.md) · [Previous · Matching and collections](matching.md) · [Next · Change, time and causality](effects.md)

## 4.1 Knowledge under partial specification

**Discovery** is the Strix capability for finding what follows from declarations and available facts. Validation asks whether an obligation holds. Explanation connects an answer to its reasons. Prediction asks about a successor. These activities can use the same typed expressions, relationships and evidence.

**Current.** Discovery indexes uses, follows references through fields and calls, infers type requirements and identifies some contradictory bounds or invalid constant operations. It can follow a known branch without demanding an unused operand. It can expose an unmet requirement without inventing the missing field, instance or value. Unaffected declarations can remain usable.

The intended language distinguishes several reasons why a question may lack a usable answer. These are distinctions in meaning, not a list of current diagnostic codes.

| Condition | What an author needs to know |
| --- | --- |
| Undefined | A name has uses but lacks a definition. |
| Unbound | A requirement exists but its address has no supplied value. |
| Unconstrained | The available uses establish no further restriction. |
| Contradictory | No candidate satisfies the requirements together. |
| Indeterminate | Available information does not determine the requested answer. |
| Unsupported | The selected analysis cannot represent a required construct faithfully. |
| Undecided | The analysis reached a limit before settling the question. |
| Skipped | Evaluation never demanded this expression. |
| False | The condition was evaluated or refuted under the stated facts. |

A negative result has to be earned. Failure to establish a positive claim does not by itself establish its opposite. A completed search that finds nothing, an incomplete search and a question asked over the wrong population must remain distinguishable.

## 4.2 Reasoning over missing information

An author may know only part of a structure. The intended reasoning facilities let the author ask different questions about the ways those facts might be completed.

| Question | Required answer |
| --- | --- |
| Consistency | Can the requirements hold together? If they cannot, identify the conflict. |
| Model expansion | Supply one assignment of the open values that satisfies the requirements. |
| Propagation | Identify the facts or bounds common to every satisfying completion. |
| Completeness | Determine whether the cases cover their admitted domain. For exclusive decisions also check that no two apply together. |
| Counterexample | Exhibit a specific assignment that refutes the claim and connect it to the relevant declarations. |

**Partial.** Strix already propagates certain type, ancestry and integer constraints. Exact interval analysis can find gaps and overlaps for supported decisions over a single integer field. Concrete evaluation can detect additional failures on live or projected subjects. General model expansion and inference across several unknown fields, policies and calls are design goals.

**Intended.** Hypothetical information belongs to the question that introduced it. A satisfying assignment must never silently become a default, an opening request or a live change. Before presenting a guarantee about all satisfying assignments, establish whether the assumptions admit any assignments at all.

An analysis can use different methods internally. The author should be able to ask in Strix, follow the answer to Strix declarations and replay concrete findings through ordinary evaluation. A translation must preserve checked arithmetic, policy behavior, short-circuiting and subject identity. Unsupported parts of the model have to remain visible in the scope of the finding.

The [reasoning experiments](../../goals.md#phase-2-reason-from-existing-declarations) distinguish results obtained in isolated studies from capabilities available in the interpreter.

## 4.3 Implication, specificity and dependency

Different descriptions can agree on every individual in the current population. That observation alone cannot establish that they mean the same thing.

**Implication** asks whether every subject satisfying one description must also satisfy another under stated assumptions. **Equivalence** requires implication in both directions. **Specificity** asks whether one applicable condition strictly narrows another. A counterexample can refute an implication. A search over the current population alone cannot prove it for every possible population.

**Current.** Strix follows declared ancestry and selector paths. Those paths establish requirements common to admitted subjects. It can identify fields, calls and other participants a decision may depend on. Some simple consequences can be established from the declaration alone.

**Intended.** Discover implications across independently authored conditions, recognize unreachable alternatives and expose redundant tests. Keep inferred guarantees separate from declared ancestry. A discovered implication cannot insert a parent link, redirect a parent read or merge two concept identities.

**Open.** If an author explicitly groups several implementations of one operation, could proven specificity select the applicable implementation? The test would need to account for all participants and conditions. Equivalent, overlapping or incomparable cases can leave no unique choice. Names, source order and coincident effects provide no general priority rule. Grouping and ambiguity resolution remain design questions.

**Dependency is a weaker claim.** A referenced value might affect a result. A trace can show that a particular evaluation read it. A pair of evaluations can demonstrate that the answer actually changed. Establishing that a change is unavoidable requires ruling out the alternatives. An explanation should identify which claim the evidence supports.

## 4.4 Guarantees and consequences

An invariant states what must hold in every state within its declared scope. A rule that admits an operation, a guarantee about the proposed state and a proof about all transitions answer three different questions.

**Current.** Runtime checks applicable guarantees at realization, extension and proposed change. An affected condition can concern a different individual from the one being written. A required check that cannot be established for an admitted subject blocks publication. The interpreter can identify some contradictions before realization.

**Intended verification.** A general guarantee creates two obligations.

1. **Initialization.** Establish the condition for all permitted openings and any later route by which subjects can enter its scope.
2. **Preservation.** Starting from a state that satisfies the assumptions, determine whether any admitted proposal could violate the condition. Account for all writes, settlement policies and affected observers.

Finding that a proposal could violate an invariant explains why enforcement may reject it. Proving the proposal safe would establish a stronger property of the rule itself. Proving a bad starting assignment reachable from a particular opening is another question again.

**Consequences.** Before acting, an author should be able to distinguish what is required, what is preserved on success, which memberships may be gained or lost, which outcomes cannot follow and which failures remain possible despite admission. Include operations that become enabled or disabled, even when the relevant dependency crosses an identity boundary.

**Open.** Which guarantees can be checked generally? Which require live enforcement? How should Inspection distinguish conservative dependencies, demonstrated effects and proven claims in notation that can also be reused by a program? The author should never need a second version of the rule written for a proof tool.

## 4.5 Prediction, reachability and planning

A preview considers a particular proposed change. Exploration asks about the space of possible changes. A useful answer depends on the starting structure, the permitted operations, whose choices are available, relevant external inputs and the scope of the search.

| Strength of claim | Evidence required |
| --- | --- |
| Representable | The types and shape can express the state. |
| Valid | The applicable requirements hold in that state. |
| Reachable | A permitted sequence leads from the specified start to that state. |
| Actual | The state was observed in the run under discussion. |
| Inevitable | Every relevant continuation eventually meets the condition under explicit assumptions about progress and termination. |

**Current.** Strix can evaluate a proposed successor and compose ordered requests. It can test concrete outcomes and find supported legal completions. The [exploration experiments](../../goals.md#phase-4-explore-possible-runs) investigate broader search outside the ordinary interpreter.

**Intended.** Reachability should return a path that can be replayed, or a properly scoped reason no path exists. Planning should supply operations and participants that achieve a goal. Optimization adds a cost or objective and a domain. A working plan and a provably shortest or least costly plan require different evidence.

A bounded search finding no path excludes only the examined possibilities. Exhausting a finite state space can support a stronger conclusion. An interrupted search may support neither. State comparisons must preserve whatever can affect future behavior, including order, identity, history, choices and host inputs.

A plan describes a possible future. Its existence grants no permission to execute it. Execution still depends on the current facts and the authority of the caller.
