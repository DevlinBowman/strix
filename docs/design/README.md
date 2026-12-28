# Strix language design specification

Strix is a language for declaring facts, discovering the relationships implied by rules and controlling which changes can take effect. **A relationship established by inference can supply a fact to another declaration.** A consumer must be able to determine the identity, scope and authority of the result, including whether it concerns an established state or a proposed successor.

The language should expose the evidence needed to explain a result on demand. A run may retain selected observations. A subsequent evaluation cannot replace missing evidence about an earlier occurrence.

## I. Language model and design requirements

**Current** describes observable behavior. **Partial** identifies an implemented subset. **Intended** states a design requirement. **Open** marks an unresolved decision. Experimental forms run today but their spelling can change. Requirements for future capabilities imply no particular new syntax.

| Clause | Subject |
| --- | --- |
| [1. Purpose and layers](layers.md) | Assert, Match, Derive and Change. Ownership of meaning and authority. |
| [2. Information and expression](features/information.md) | Identity, retention, reflection and external information. |
| [3. Matching and collections](features/matching.md) | Domains, associations, order, quantification and choice. |
| [4. Inference and verification](features/inference.md) | Dependencies, completion, implication, proof and planning. |
| [5. Change, time and causality](features/effects.md) | Applications, coordinated writes, events and attribution. |
| [6. Worlds and runs](features/runs.md) | Contracts, construction, scope, persistence and integration. |

## II. Syntax, composition and evaluation

Clauses 7 through 12 specify how the forms compose. The grammar uses the native contract names. Apply each production together with its scope, type, evaluation and effect rules. A syntactically complete form can still be unresolved or refused. Experimental action forms are identified where introduced.

| Clause | Subject |
| --- | --- |
| [7. Notation and lexical structure](notation.md) | Mark readings, tokens, entry points and open positions. |
| [8. Declarations and data](syntax/source.md) | Scope, fields, records, tables, generated IDs and annotations. |
| [9. Paths and relationships](syntax/paths.md) | Resolution, cardinality, direction, result shape and capture. |
| [10. Functions and expressions](syntax/values.md) | Blocks, call boundaries, precedence and ordered composition. |
| [11. Selection and requests](syntax/requests.md) | Decisions, pipelines, projection and retention. |
| [12. Operations and effects](syntax/operations.md) | Admission, mutation, projection, execution and conformance. |

## III. Worked cases

The [tic-tac-toe project](../../examples/tictactoe/strix.project) supplies one reproducible World for these cases. Each case starts at the opening unless a sequence states otherwise. The rules in Part II apply independently of this project.

| Clause | Subject |
| --- | --- |
| [13. Opening and terminal states](purpose.md) | Initial population, legal moves and a projected win. |
| [14. Definitions and individuals](data.md) | Ancestry, realization and data representation. |
| [15. Field identity and link queries](relationships.md) | Locations, live requirements and open endpoints. |
| [16. Function evaluation](expressions.md) | Inputs, dependency order, positions and calls. |
| [17. Membership and binding time](membership.md) | Filter expansion, outcome order and capture. |
| [18. Action execution and replay](change.md) | Staged results and rollback. |
| [19. Universes and policies](universes.md) | Clause names, settlement and project assembly. |
| [20. Evidence and limits](evidence.md) | Incomplete rules, recorded outcomes and counterexamples. |
| [21. Derivation through projection](designing.md) | Winning moves and the scope of a strategy claim. |

## Appendices

| Appendix | Subject |
| --- | --- |
| [Appendix A. Interpretation requirements and decision cases](interpretation.md) | Meaning, authority, evidence and unresolved choices. |
| [Appendix B. Reference tables](reference.md) | Terms, mark index, result forms, library and commands. |
| [Appendix C. Tic-tac-toe source](../../examples/tictactoe/strix.project) | Four source files and the project manifest. |

The [implementation specification](../specification.md) records current semantics. The [symbol library](../symbols.md), [quick reference](../syntax.md) and [user's manual](../manual.md) cover notation and tools. For the design history see the [language goals](../goals.md), [capability assessment](../capabilities.md) and [coverage review](../coverage.md).
