# 1. Purpose and layers

[Contents](README.md) · [Next · Information and expression](features/information.md)

## 1.1 Language purpose and fundamental operations

Strix is a **fact graphing system**. A graph connects identities through relationships. Strix allows an author to declare some of those relationships and define the rules from which others follow. The defining feature is the ability to follow and use an inferred relationship in the same design that established it.

Why make inference part of authoring? The more rules a system contains, the less practical it is to anticipate and maintain every consequence by hand. A change to one fact can affect a classification, the operations available on several individuals and the answers to later questions. The author should be able to express the reason once and discover its consequences from either direction.

| Intent | What the author supplies | What Strix should make available |
| --- | --- | --- |
| Assert | A declaration, requirement or fact | Its identity, scope, origin and consequences for other statements |
| Match | A description with fixed or open positions | Whether the description holds, or which assignments satisfy it |
| Derive | A calculation, rule or question and its assumptions | An answer, its dependencies and the strength of the evidence |
| Change | A requested operation with participants | A checked proposal, its consequences and, when authorized, an established result |

These four activities are a design hypothesis about how much of the language can share a small set of behaviors. They are neither reserved words nor a requirement for four separate implementations. A function call can match its inputs, derive an answer and supply that answer to a proposal.

**The central constraint is reuse with context.** A consumer needs to know which subject a result concerns, where and when it holds, how it was established and what use is permitted. Receiving an explanation, a reference or a possible action grants no authority to change a run.

## 1.2 Vocabulary, theory and structure

**Vocabulary** gives a design its names, types, fields and signatures. **Theory** gives those names relationships, requirements, definitions and rules of change. **Structure** supplies the particular individuals, links and values relevant to a question. A declaration can contribute to all three. Authors need no separate section for each contribution.

A **World** brings those declarations together under the contracts of a **Universe**. One World admits many runs. A **run** supplies a particular opening, subsequent choices and the state established by accepted operations. An inference may concern the design before it has a population, one observed state, a proposed successor or a range of possible structures.

| Authority | What belongs there |
| --- | --- |
| Strix | General meanings of identity, reference, type, evaluation, matching and checked change |
| Universe | Reusable semantic contracts, clause vocabulary, policies and guarantees available across its Worlds |
| World | The author's particular definitions, relationships, rules, obligations and opening requests |
| Run | The realized individuals, established facts, accepted choices and occurrences within that run |
| Host | External inputs, implementations and the authority to route requests into a run |

A useful ownership test is to ask **which designs should change if this meaning changes?** A general rule for following a reference belongs to Strix. A convention shared by a family of Worlds belongs in a Universe. A condition particular to one design belongs in that World. A fact that varies between two runs must remain local to its run.

The implementation language does not determine ownership. A contract can be expressed in Strix and a host can implement an operation. Both must preserve the meaning and limits the author relies on.

## 1.3 Architectural responsibilities

The design separates the authority to define a rule from the work required to understand and apply it. The [architecture guide](../architecture.md) maps these responsibilities to the current implementation.

| Responsibility | Observable obligation |
| --- | --- |
| Text front end | Preserve notation, grouping, incomplete input and source locations so a reader can recover what was written. |
| Language core | Give identities, types, values, paths, expressions and contracts consistent meanings across uses. |
| Compiler | Collect names, resolve references, infer requirements and link expressions and contracts into a reusable program. |
| Interpreter | Evaluate linked expressions and calls with supplied inputs and read access. Pure calculations need no live population. |
| Runtime | Realize requests, supply state, stage proposals, validate consequences and publish authorized changes. |
| Discovery | Follow dependencies, match open positions and establish consequences or identify missing evidence. |
| Inspection | Present the declaration, interpretation and evidence in the author's vocabulary, preserving their origins. |
| Application | Select projects and Universes, connect host capabilities, start runs and route authoring and execution requests. |

The **semantic model** connects the authored text to resolved identities, typed expressions, rules, uses and requirements. Several layers can use the same model. Discovery can reason about it before a run exists. An interpreter can evaluate a supplied calculation without a compiler or terminal. Inspection may present evidence from all of them together.

**Intended agreement.** When asked the same question of the same state with the same inputs and contracts, an authored expression, an inspection tool and an embedding application should agree. They may request different detail or have different authority to act. Presenting an answer must never require the display to implement the rule again.

## 1.4 Readability and composition

Strix uses **symbolic notation** to keep the structure of a statement visible independently of the names a particular author chooses. The recurring marks express declaration, binding, belonging, reference, direction, selection and application. The words carry the vocabulary of the design.

Readability imposes three constraints on the language.

**A reader can recover structure from plain text.** The start of a declaration, the owner of a binding, the position of an input and the result of a computation should be recognizable before the reader knows the domain. Consistent spacing and indentation support the work done by the marks.

**A familiar relationship should have a familiar spelling.** A symbol may have several contextual readings when its contribution remains recognizable. A more compact form is useful when the reader can still identify the subject, the requirement, the result and the effect of submitting it. [Notation and lexical structure](notation.md) explains the syntax in detail.

**A distinction in authority must survive composition.** Referring to an operation, supplying its arguments, asking about it, projecting its consequences and requesting execution are different acts. A reader should be able to see where evaluation can establish a change.

The same principle applies to results. An authored assertion, a requirement inferred from use, an observation and a hypothetical consequence can concern the same name. Inspection should make their different origins recoverable. **Open.** Which kinds of explanation deserve their own address or notation, and how much supporting information should travel with a value?

A language extension earns its place by letting authors express a distinction they need, making the resulting knowledge useful elsewhere and preserving a way to explain the result. The remaining chapters use that test to separate capabilities from candidate spellings.
