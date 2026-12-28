# 6. Worlds and runs

[Contents](../README.md) · [Previous · Change, time and causality](effects.md) · [Next · Notation and lexical structure](../notation.md)

## 6.1 Contracts and extensibility

The Universe is where authors can share meanings across Worlds. It supplies reusable roles, the requirements of their clauses and the policies governing their interpretation. A World expresses its particular rules through that vocabulary.

**Current.** The native contracts include Filter, Action, Invariant and the CollectionPolicy shape. A Universe can add roles or supply compatible replacements for default contracts. The linker recognizes a selector paired with a predicate or a mutation. Functions with supported signatures can refine membership, veto an update or settle an integer proposal. A failed source check remains decisive.

A Universe can choose the names for managed collection families, initial contents and the relationship that identifies a member's location. The existence of a similarly named type in ordinary data confers no automatic behavior. Forward traversal, reverse lookup, transfer and inspection should refer to one account of membership.

**Intended.** A small set of general language capabilities should support substantially different systems of rules. Ownership, containment, actions, effects, ordering and periods should be expressible at the level where the behavior belongs. A change of vocabulary alone should preserve semantics. Changing a policy can deliberately change the result.

**Open.** How far can a Universe author introduce a fundamentally new semantic contract using Strix itself? Today the recognized clause types, policy roles, host services and execution primitives bound that freedom. A new declaration alone cannot install a new kind of interpreter operation.

The standard library and the Universe serve different purposes. Standard operations are available across projects. A Universe selects reusable domain semantics. The host supplies external capabilities that must be explicitly connected. The [contract guide](../universes.md) describes those boundaries in source.

## 6.2 Assigned operations and ordered membership

Who can act, what can they act on and where does the result belong? These questions become independent when an individual can hold an operation that affects somebody else. The actor, the selected subject and the recipient can be three different individuals.

**Current.** An actor can hold a reference to an operation in a field. The form `actor.slot` addresses that assignment. A request keeps the actor, field and resolved operation together. If the field no longer designates that operation when the request is checked, the request fails. An assigned action still has to satisfy its own target and argument requirements.

**Managed collections.** A Universe can supply one `CollectionPolicy`. Its five bindings tell Strix how to recognize a collection and how to follow its relationships.

| Binding | Meaning |
| --- | --- |
| `base` | The common type from which the collection families derive |
| `shared` | A family whose collections are identified by type across the run |
| `owned` | A family whose collections are identified by owner and type |
| `opening` | The field that selects the initial members once at opening |
| `location` | The relationship from a member back to its current collection |

One live member occupies at most one managed collection. A lookup from the member and a search from the collection consult the same ordered list. Moving an individual preserves its identity. A change of location alone says nothing about a separate ownership field.

**Host-assisted transfers.** A route identifies the source, destination and how to select a member. It can take the first member or require an explicit choice. The actor supplies the owner for an owned endpoint unless the destination specifies another recipient. A route can impose further eligibility or ownership checks.

Moving between collections removes the member from the source and appends it to the destination. A field update within one collection preserves its order. A preview leaves the lists and fields intact. Execution publishes the validated changes together. An empty source, an absent member or a failed requirement leaves the original state in place.

**Intended.** Authors should be able to define these permissions, selection rules and effects through reusable contracts. Today the host still supplies the routes and connects them to the declared operations.

## 6.3 Constructing and extending a World

A World should describe both the reusable design and how particular runs come into existence. Generating an opening should preserve the route from each realized individual back to the declaration and inputs that required it.

**Current.** A project identifies its World sources and optional Universe. The compiler collects names before linking. Explicit IDs are reserved before automatic allocation. Openings can combine integer ranges and substitute values into generated names. A complete instance receives defaults and supplied values, then participates in the population under its own identity.

An incomplete opening can reserve its ID and wait for missing dependencies. Opening bindings are evaluated in order after realization. Extending a running World can supply missing declarations and retry pending requests while keeping established live state. A failed extension leaves the previous World intact.

**Partial.** Repeated integer combinations and creation from a complete definition are available. A host can perform additional validation, create copies from quantity tables, establish ownership and initial collection order, shuffle and supply setup choices. The ordinary project reader cannot infer those choices from a table alone.

**Intended.** Support conditional and repeated creation from definitions, quantities, existing populations and parameters. Let initialization establish relationships, generate ordered collections and record the inputs and choices responsible for each result. Distinguish several copies of one definition from several references to one copy.

**Open.** How should a running design respond to replacing or deleting declarations? A live edit needs rules for rechecking existing data, invalidating dependencies, preserving unaffected identities and associating older evidence with the rules that produced it. The current additive loader does not define arbitrary live replacement.

## 6.4 Run ownership, disposal and resumption

A run has a lifetime. So do the identities it creates, the evidence it records and the choices still awaiting a decision. A session is one way to interact with a run. Its duration need not determine the lifetime of the design or a saved position.

**Current.** Independent runs can share a linked program while keeping separate instances and values. A preview can stage an alternative successor without establishing it. Stored records and live links can be printed and loaded as a new opening. Derived outcomes are computed again. The records do not carry all collection ordering, pending decisions or causal history.

**Proposed capability.** A [Box](../../goals.md#box) is a disposable runtime scope inside a World. It would own a population and its evolving local state, use permitted information from its enclosing scope and allow selected results to survive disposal. A Box could span many accepted changes, unlike a single proposed successor. This is a goal with no settled source notation.

Isolation requires more than different current values. Two scopes can use the same local name without denoting the same individual. Discarding one must not redirect references into the other. A retained result needs a clear account of what it still designates when its original scope is gone.

**Intended resumption.** A saved run should be able to continue with the same next meaningful choices as an uninterrupted run. Preserve all relevant identities, order, state, pending work, random state, applicable rules and host inputs. Equivalent visible records alone may be insufficient.

**Open.** Which enclosing facts remain live and which are captured? Can scopes nest or request changes to their parent? What is exported, and what happens to references and evidence after disposal? Persistence, replay and the lifetime of shared results depend on these decisions.

## 6.5 Inspection, diagnostics and integration

**Current.** The same declaration can be read as written, described in ordinary language, followed through its uses, checked against a live subject and examined in a projection. The prompt, browser, editor helper and headless session provide different access to the underlying operations.

| Capability | What it should preserve |
| --- | --- |
| Navigation | Source positions, qualified names, incoming references, contracts and live identities |
| Explanation | The deciding rule, supplied inputs, evaluated reads and any unmet prerequisite |
| Diagnostics | The type of finding, governing layer, origin, detection phase, attempted change and available evidence |
| History | The submitted request and the observations made at that time |
| Integration | Typed answers and failures a host can use independently of their terminal rendering |

An authored message on the relevant binding can explain a refusal more precisely than a general diagnostic. Resolution continues through the declaration, applicable parents and roles, then native diagnostic definitions. The phase that detected a problem may differ from the layer that owns the requirement.

**Intended.** Tools should expose the language's own meanings. Describing a request should preserve source structure without evaluating it, reading another external input, consuming a draw or executing a change. A command entered through an inspector still passes through the normal execution boundary.

**Evidence access.** An authorized consumer should be able to request any semantically meaningful intermediate result, decision or effect during evaluation. Historical queries depend on what the run retained. [Appendix A.6](../interpretation.md#a6-access-dependency-and-retention) specifies the distinction.

**Open.** How should an author address that evidence, choose what to collect and set its retention period? How should a program recover from specific conditions or keep a live watch without confusing a new evaluation with an earlier occurrence?

The [reference tables](../reference.md) list the available commands. [Architecture and terminology](../../architecture.md) describes the compiler, interpreter, Runtime and application interfaces for hosts.
