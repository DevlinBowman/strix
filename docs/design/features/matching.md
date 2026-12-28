# 3. Matching and collections

[Contents](../README.md) · [Previous · Information and expression](information.md) · [Next · Inference and verification](inference.md)

## 3.1 Conformance and matching

Matching asks whether supplied information satisfies a description. An author can fix all the positions to test one case or leave positions open to find information that would satisfy the description. The design aims to preserve the meaning of a requirement across both uses.

| Use of a requirement | Consequence of failure |
| --- | --- |
| A definition requires a field. | A realization needs a compatible value before it can become live. |
| A function requires a particular input. | The call cannot proceed with an incompatible argument. |
| A filter refines a source. | An individual outside the source cannot qualify through the predicate. |
| An action selects its participants. | A failed requirement prevents the requested change. |
| An invariant applies to a subject. | A failed obligation prevents publication of the proposed state. |

**Current.** A selector preserves identity. A chain of refinements concerns one individual. Alternatives admit a subject through any successful path, once. Only the ancestry common to the alternatives is a guarantee of the combined source. A selected individual can be a member of many descriptions. Eligibility for an operation never makes the individual a member of that operation's type.

**Intended.** An author should be able to use one description as a condition, as a population, as an input requirement and as a starting point for a further question. A successful match should preserve the satisfying assignments and the reasons for accepting them. A refusal may need the particular unmet prerequisite, while a search needs to know whether other assignments remain possible.

A requirement for an answer has to be distinguished from asking if the answer exists. An unresolved requirement may block execution while remaining useful to an author inspecting an incomplete World.

## 3.2 Relationships and open positions

**Current.** A directed fact associates a source, a relationship and a destination. Its destination can itself be an identity. A requirement on the source type describes what needs to hold for its realizations. A fact supplied on one instance has narrower scope. A conditional requirement applies to the subjects admitted by its classification.

A fixed question tests a fact. Opening one end can find destinations or work back to sources. Opening the relationship can expose which fields supplied a value. Opening both ends keeps the pairs. A query over several links must retain enough information to explain the path taken. Reverse lookup follows the same fact. A symmetric relationship requires both directions.

The search domain matters. A population question starts from live individuals. A question about a declaration can find a requirement before any individual exists. An open fact query can also reach rule clauses, definition values and registered operations. Asking for a rule's declared selector and asking which individuals satisfy it have different result types.

**Partial.** Open action requests can enumerate complete legal applications over supported participant domains. Each returned combination must pass the same concrete checks as the corresponding request. An unknown integer position can require another input. A parameter left open still occupies its declared position.

**Intended.** The author should be able to fix any meaningful positions and request the remainder, retaining distinct matches, associated values and evidence. This requires a stated domain and a way to report incomplete search. It does not imply that an arbitrary function can be run backwards. A known forward computation alone supplies no method for finding all inputs that produce a requested answer.

## 3.3 Populations, order and multiplicity

A population of individuals, a sequence of occurrences, a mapping by definition and a collection with managed membership answer different questions. Their shared operations should preserve the differences the next computation needs.

| Operation | What the result must retain |
| --- | --- |
| Select and combine | The qualifying identities, relevant pairing and scope of the population |
| Project | The selected field or calculation for each input, including its association with that input when needed |
| Count and aggregate | The contributing members, whether repeated occurrences count and how an empty input is treated |
| Order and rank | The comparison key, direction, treatment of ties and stability of equal entries |
| Quantify | The domain over which some, every or no member satisfies a condition |
| Iterate | The order of steps and whether membership is fixed before the first step or recomputed |

**Current.** Selections can be narrowed, retained, captured and counted. Ordered values can be nested, concatenated, indexed and sliced. A repeated entry occupies another position. Stable sorting, first-occurrence deduplication and integer totals are available for suitable values through the standard library. An ordered list of references can name the same individual more than once.

**Partial.** A typed table can associate a quantity with a definition. It does not create that many individuals. A membership policy can connect a live collection to its members. An ordinary ordered value alone creates no such relationship.

**Intended.** Let authors compose projection, grouping, aggregation and quantification directly over descriptions and related populations. Preserve the difference between a distinct count and a count of occurrences, between all tied leaders and a single minimum, and between ranking by position and ranking by distinct score. General syntax and empty-set rules remain open.

## 3.4 Selection, choice and commitment

Selecting a set establishes which individuals satisfy a description. Choosing designates one or more of them for later use. Committing an action establishes a change. The design keeps these moments separate so an author can state exactly what should survive when surrounding facts change.

**Current.** A live minimum is reevaluated on read. Ties select the first qualifying member in iteration order. Capturing the result fixes an identity. A random choice from a nonempty supported input makes one draw when submitted. Reading the retained choice again does not repeat it. Preview and inspection must preserve the live choice sequence.

**Intended.** Choices should be expressible in terms of their source, eligible candidates, number requested, chooser, ordering and policy for insufficient candidates. Selecting several distinct individuals differs from making several draws with replacement. A mandatory participant differs from an optional recipient even when the same population could supply either.

A pending choice may span more than one operation or session. The author needs to decide which candidates were offered, which identities were already chosen and which conditions must still hold when the decision is submitted. A rejected choice should identify the broken requirement and preserve independent decisions that remain valid.

**Open.** When should the set of candidates be captured? What happens if a selected identity leaves the domain? Can the author amend a request without repeating an earlier choice or payment? What information must be saved to reproduce the next random result? The general continuation and recovery rules are still under design.

Retaining a candidate is useful evidence about a prior choice. The right to act on it still depends on the requirements in force when the operation runs.
