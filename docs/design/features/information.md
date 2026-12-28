# 2. Information and expression

[Contents](../README.md) · [Previous · Purpose and layers](../layers.md) · [Next · Matching and collections](matching.md)

## 2.1 Declaration, identity and scope

**Current.** A declaration can introduce a name, describe a shape, constrain another declaration, supply a value or request an individual. A symbol can be recognized before its definition arrives. Referencing a definition, opening a copy and establishing membership are separate acts.

| Information | What an author must be able to distinguish |
| --- | --- |
| Definition | A reusable identity, its declared parent, inherited requirements and defaults |
| Instance | One realization with its own identity, initial values, current values and relationships |
| Field | The holder and key, the type required there and the value supplied there, if any |
| Reference | The identity designated, including a declaration or callable whose body need never run |
| Path | The starting subject and the route followed through fields, positions and declared ancestry |
| Derived fact | The rule and circumstances that currently establish it |

**Assertion and replacement.** An assertion adds information that has to coexist with the other facts in its scope. An identical link need not create another destination. Conflicting destinations for a single live field cannot be resolved by silently keeping the last one. Replacement needs authority to change that field.

**Identity survives equality.** Two equal numbers need not come from the same location. Two copies with equal contents can change independently. Two named concepts can classify exactly the same population and still carry different intent. Even a proof of equivalence should preserve the author's distinct names and declared lineage.

**Order has a cost.** Independent definitions should support forward references across files. Inputs, opening bindings, ordered values and dependent actions preserve the order their contracts require. Passing from one file to another creates no implicit ancestry, priority or namespace.

## 2.2 Values, calculations and retention

**Current.** The language supports checked signed integers, Booleans, strings, atoms, references, live identities, typed tables and ordered values. A requirement may constrain the kind of value while leaving the particular value open. An ordered value may itself be an entry in another ordered value. A reference allows a later calculation to follow an identity instead of copying its contents.

Functions compose expressions, positional inputs, locals, conditionals, recursive calls and results. A type may be declared explicitly or inferred from use. A live input adds an identity and membership requirement. Its underlying schema permits field checking before a call. Current membership is checked for the individual supplied to that call.

| What is retained? | What can change on a later read? |
| --- | --- |
| Reference to a function | The arguments and live facts used by a later application |
| Subject or field path | The current facts reached through its retained root |
| Live selection | The members and their values |
| Captured population | Members' current values, with the captured IDs fixed |
| Captured scalar | Nothing about the saved value |
| Specified action | Its admissibility and projected effect in a different state |
| Execution record | Later state may differ from the recorded result |

**Intended.** The author should be able to choose what to retain without needing to know whether the implementation computed it immediately, waited for demand, cached it or used an index. Those strategies are interchangeable only when the resulting identity, timing, dependencies and observable effects agree.

**Open.** How should an author retain an arbitrary calculation separately from one answer? Which comparisons should test identity, location or derivation directly? The current meanings of capture, comparison and live binding cover only part of that space.

## 2.3 Reflection and contract inspection

**Current.** Strix makes some of its own structure available as ordinary information. A definition has requirements. A function has inputs and a result. A policy has a declared signature. A rule has a selector and a predicate or mutation. A program can address these relationships and use the resulting rows without calling the operation it is examining.

| Capability | Semantic distinction |
| --- | --- |
| Read a supplied binding | Obtain what was assigned, including a callable reference. |
| Read its required type | Obtain a contract. The contract describes permitted contents. |
| Inspect a signature | Recover the ordered input requirements and result. Equal field types alone do not establish that a record is callable. |
| Follow a policy | Identify the role, function and governing Universe. A caller's similarly named helper must not redirect the policy. |
| Apply a reference | Check the actual arguments and evaluate the resolved function. Signature compatibility alone says nothing about its intended behavior. |

The [policy classifier](../../bootstrap.md) exercises this capability inside Strix. It examines a function's signature to determine whether it may guard membership or settle a proposed value. It can do so before any World has been opened. A question that requires a live population still needs that population.

The [interpreter written in Strix](../../../selfhost/README.md) extends this idea to reading source and evaluating a supported language subset as data. The outer implementation still provides execution and host services. The two implementations can be checked for agreement on their shared operations.

**Intended.** Let authors consume established knowledge wherever its type, scope and authority make that use meaningful. Reading a concept, a result or its proof should not require parsing a report intended for a person.

## 2.4 External facts and descriptive information

A program can depend on information outside its text. It also needs ways to explain its own declarations. These facilities have different consequences for evaluation.

**Current external input.** A capture uses `$`, a provider and a key. The built-in `text` provider reads a relative file. A source file supplies the base directory for its captures. Interactive input uses the working directory. Text is preserved as a literal, including trailing newlines. The provider rejects absolute paths, escapes outside its root, nonregular files and NUL bytes.

A host can register providers returning a string, integer or Boolean. Each provider and key is resolved once per parsed document. Reading the document afresh can produce a new answer. Reusing the document, inspecting it or previewing a change reuses the captured data. The authored spelling remains available for explanation.

**Current annotations.** Notes introduced by `-` supply descriptive information. Tags introduced by `%` support classification and search. A declaration, binding, relationship or nested entry can own an annotation. Its placement determines the owner. Metadata may have a value or point to an address whose contents are read on demand.

A tag query can find the marked source addresses. A selection can also ask which live individuals carry the tag directly or through their declared types. A note does not introduce a required field or a new member of the population. A diagnostic can use an authored message without changing the condition that triggered it.

**Output.** Formatting produces a usable string. Printing and writing are terminal statements at the prompt or on opening. They can display computed or selected results, including one per item in order. Display alone cannot execute an action or consume the next random choice.

See [External values, ordered collections and annotations](../../annotations.md) for the source conventions and the [reference tables](../reference.md) for the library.
