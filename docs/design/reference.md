# Appendix B. Reference tables

[Contents](README.md) · [Previous · Interpretation requirements and decision cases](interpretation.md)

## B.1 Terminology

| Term | Meaning in this specification |
| --- | --- |
| [Application](change.md) | A particular use of an operation with inputs. A specified action can be examined before execution. |
| [Binding](membership.md) | An association between a name and what a form supplies. Its scope determines whether it declares a requirement, names a path, stores a result or introduces an input. |
| [Capture](membership.md) | Retaining the answer obtained now. A captured list of IDs preserves membership while their fields remain live. |
| [Contract](universes.md) | A rule about how to interpret a declaration, including what its clauses require and what the result means. |
| [Definition](data.md) | A reusable named description. Its declared parent supplies ancestry and inherited requirements. |
| [Discovery](evidence.md) | Establishing what follows, what can match and what remains unresolved, with the evidence available. |
| [Fact](layers.md) | A value or relationship established within some scope. Its authority may come from a declaration, a live state or a derivation. |
| [Identity](relationships.md) | What lets us designate the same thing again, even when its fields change. |
| [Inspection](layers.md) | Reading declarations, interpretations and evidence. An execution command entered in a tool still goes through Runtime. |
| [Instance](data.md) | An individual realized in a run from an opening request or later creation. |
| [Invariant](change.md) | A condition that every selected subject must satisfy for a state to be established. |
| [Location](relationships.md) | A holder and field key. The path to a location and its contents can each be useful separately. |
| [Projection](change.md) | In an action trial, the successor state considered before publication. A result question can also project one part of an answer. |
| [Selection](membership.md) | A population of matching individuals, retaining their identities. A selector sets the initial requirement. |
| [Universe, World, run](layers.md) | Available contracts, a particular design under those contracts, and one realization with its own established state. |

## B.2 Index of marks

Read each mark in its enclosing form. Select a clause number for the corresponding rule.

| Spelling | Reading by position | Clauses |
| --- | --- | --- |
| `::` | Begin a declaration, including a function, filter or decision. | [7.1](notation.md#71-interpretation-of-a-form), [8.1](syntax/source.md#81-document-structure-and-scope) |
| `:` | Bind a key, parameter or local. At the prompt begin a command. | [8.1](syntax/source.md#81-document-structure-and-scope), [8.2](syntax/source.md#82-fields-references-and-nested-data), [10.1](syntax/values.md#101-signatures-blocks-and-demand), [B.5](reference.md#b5-session-commands) |
| `;` | Open an instance, require a live ID or inspect a live record. | [7.4](notation.md#74-relationships-carried-by-marks), [8.1](syntax/source.md#81-document-structure-and-scope), [9.2](syntax/paths.md#92-requirements-and-fact-contributions) |
| `^`, `^.`, `.^` | Name a concept, select or test members, follow the declared parent of an implicit or explicit subject. | [9.1](syntax/paths.md#91-name-resolution-and-path-evaluation), [11.1](syntax/requests.md#111-selectors-predicates-and-guarantees) |
| `@`, `@( )` | Address a subject. In a binding, capture the current answer. | [9.4](syntax/paths.md#94-identity-location-and-capture), [11.4](syntax/requests.md#114-retention-and-rebinding) |
| `.` | Qualify a name, continue a path, select a position, qualify a provider or address an assigned operation. | [8.4](syntax/source.md#84-external-values-and-annotations), [9.1](syntax/paths.md#91-name-resolution-and-path-evaluation), [12.2](syntax/operations.md#122-specified-applications-projection-and-execution) |
| `_` | Identifier character, absence of a name, inference, supplied subject, open endpoint or application position. | [7.3](notation.md#73-tokens-spacing-and-literals), [7.5](notation.md#75-supplying-an-omitted-position) |
| `->` | Direct a link, state a result type, supply a return expression, display an answer or name a retained occurrence. | [9.2](syntax/paths.md#92-requirements-and-fact-contributions), [10.1](syntax/values.md#101-signatures-blocks-and-demand), [12.2](syntax/operations.md#122-specified-applications-projection-and-execution) |
| `<-`, `<->` | Write the destination first or require both directions. | [9.2](syntax/paths.md#92-requirements-and-fact-contributions), [9.3](syntax/paths.md#93-relationship-patterns-and-result-shape) |
| `?`, `?word` | Name a compact filter, select, ask, check an application or project information from a result. | [9.3](syntax/paths.md#93-relationship-patterns-and-result-shape), [11.1](syntax/requests.md#111-selectors-predicates-and-guarantees)-[11.3](syntax/requests.md#113-request-questions-and-expression-projections), [12.2](syntax/operations.md#122-specified-applications-projection-and-execution) |
| `+`, `+( )`, `+()` | Order a binding, construct a sequence, combine values, increase a field or compose steps. | [8.2](syntax/source.md#82-fields-references-and-nested-data), [10.4](syntax/values.md#104-composition-of-ordered-values), [12.1](syntax/operations.md#121-native-mutations), [12.3](syntax/operations.md#123-ordered-composition) |
| `-`, `.-` | Attach or read a note, sign a literal or position, negate, subtract or decrease a field. | [8.4](syntax/source.md#84-external-values-and-annotations), [9.1](syntax/paths.md#91-name-resolution-and-path-evaluation), [10.3](syntax/values.md#103-application-boundaries-and-suffixes), [12.1](syntax/operations.md#121-native-mutations) |
| `%`, `.%` | Attach, test or read a tag. Between integers, compute a remainder. | [8.4](syntax/source.md#84-external-values-and-annotations), [10.2](syntax/values.md#102-expression-grammar-and-association) |
| `*`, `/` | Multiply or divide. A leading star marks a changed field. | [8.4](syntax/source.md#84-external-values-and-annotations), [10.2](syntax/values.md#102-expression-grammar-and-association) |
| `#`, `//` | Begin a source comment. In expressions, hash counts. | [7.3](notation.md#73-tokens-spacing-and-literals), [10.2](syntax/values.md#102-expression-grammar-and-association), [11.2](syntax/requests.md#112-request-assembly-and-iteration) |
| `\|` | Separate ordered entries, annotations, selector alternatives, simultaneous writes or successive steps. | [8.2](syntax/source.md#82-fields-references-and-nested-data), [8.4](syntax/source.md#84-external-values-and-annotations), [11.1](syntax/requests.md#111-selectors-predicates-and-guarantees), [12.3](syntax/operations.md#123-ordered-composition) |
| `>>` | Refine an input or send each item to a terminal operation. | [11.2](syntax/requests.md#112-request-assembly-and-iteration), [12.4](syntax/operations.md#124-command-and-output-boundaries) |
| `( )` | Group expressions, arguments, captures and computed positions. | [9.1](syntax/paths.md#91-name-resolution-and-path-evaluation), [10.3](syntax/values.md#103-application-boundaries-and-suffixes), [11.2](syntax/requests.md#112-request-assembly-and-iteration) |
| `..`, `step` | Generate a range with optional step or take an inclusive slice. | [8.3](syntax/source.md#83-ranges-and-opening-expansion), [9.1](syntax/paths.md#91-name-resolution-and-path-evaluation) |
| `{ }`, `:A`, `{}`, `{{`, `}}` | Substitute in an opening ID, format a coordinate, insert a value or quote a brace inside formatted text. | [8.3](syntax/source.md#83-ranges-and-opening-expansion), [12.4](syntax/operations.md#124-command-and-output-boundaries) |
| `$`, `"`, `'`, `\` | Capture external data, delimit text or an inline entry, escape a character. | [7.3](notation.md#73-tokens-spacing-and-literals), [8.4](syntax/source.md#84-external-values-and-annotations) |
| `=`, `==`, `!=` | Propose a replacement, test equality or test inequality. | [10.2](syntax/values.md#102-expression-grammar-and-association), [12.1](syntax/operations.md#121-native-mutations) |
| `<`, `<=`, `>`, `>=` | Compare integers in order. | [10.2](syntax/values.md#102-expression-grammar-and-association) |
| `if`, `then`, `else` | Select a branch. A Filter also uses else for a successor case or exclusive fallback. | [10.1](syntax/values.md#101-signatures-blocks-and-demand), [11.1](syntax/requests.md#111-selectors-predicates-and-guarantees) |
| `not`, `and`, `or` | Negation, conjunction and disjunction, strongest first. | [10.2](syntax/values.md#102-expression-grammar-and-association) |
| `[ ]`, `=>`, `!` | Specify a request, evaluate in its successor or submit it. Experimental. | [12.2](syntax/operations.md#122-specified-applications-projection-and-execution) |
| `S.attempt`, `S.first` | Permit ordinary refusal or require one successful alternative. Experimental. | [12.3](syntax/operations.md#123-ordered-composition) |
| `S`, `^Strix` | Address the standard library. | [10.3](syntax/values.md#103-application-boundaries-and-suffixes), [B.4](reference.md#b4-standard-operations) |

## B.3 Result questions

The following cases use a fresh board. The first two columns specify the input and the expected observation. The last identifies the information a consumer must retain to reproduce the result. Clause 11.3 defines the accepted operand contexts.

| Request | Result | Information required |
| --- | --- | --- |
| `B2.Mark ?owner` | B2 | Field holder |
| `B2.Mark ?key` | Mark | Final key as an Atom |
| `B2.Mark ?value` | blank | Current destination |
| `B2.Mark ?id` | blank | Identity of the destination |
| `B2.Mark ?type` | `^Mark` | Actual type of that destination |
| `Square ?has Mark` | true | Declared field, even without a default |
| `Square.Mark ?exists` | false | A value at the declared path |
| `^Empty ?count` | 9 | Number of matching individuals |
| `^Empty ?lowest Row` | A1 | First minimum under current iteration order |
| `^Empty ?random` | One of nine squares | Selected identity from one draw |

The type question also accepts `?concept`. Action evidence has a different subject. See 12.2 for the available projections and A.5 for a trial whose recorded effects agree with the prediction even though the later board has changed.

## B.4 Standard operations

The [standard library](../library.md) is available without an import. Use `S` or `^Strix` to browse the registry. A qualified name such as `S.math.max` calls an operation. Its address `@S.math.max` exposes its signature. A contract question such as `? ^S.math.max._ -> _` recovers the input and result requirements as rows.

| Module | Operations |
| --- | --- |
| `S.string` | `split`, `join`, `replace`, `contains`, `trim`, `length`, `find`, `upper`, `lower` |
| `S.collection` | `first`, `last`, `at`, `slice`, `append`, `reverse`, `sort`, `unique` |
| `S.math` | `abs`, `min`, `max`, `clamp`, `round`, `sum`, `average` |
| `S.convert` | `string`, `integer`, `boolean` |
| `S.pattern` | `match`, `matches`, `capture`, `substitute` |
| `S` | `format`, `print`, `write` |

Literal string operations treat the delimiter as text. Pattern operations use RE2 expressions. Remember that quoted Strix text consumes one level of backslash escaping before the pattern is read. String positions count Unicode code points. The find operation returns zero when no match exists.

Collection sort is stable. Unique keeps the first occurrence. Library slice takes a starting position and a count. A range in a positional expression instead specifies two inclusive endpoints.

Integer division truncates toward zero. Library rounding uses nearest with ties away from zero. The sum of an empty input is zero. An average needs at least one entry. Conversions are explicit and checked.

Formatting returns a string. A pair of braces marks a substitution and doubled braces give literal braces. Print adds a newline and write leaves the line open. Use `:help` with a qualified operation for its signature and examples.

## B.5 Session commands

The prompt accepts Strix expressions, bindings, questions and actions. Session commands additionally control the tool or ask it for a report. The terminal inspector and editor can route input to the same session machinery.

| Command | Purpose |
| --- | --- |
| `:help` | Find commands, manual topics, symbols, native signatures and loaded declarations. |
| `:describe` | Read a symbol, declaration or expression in ordinary language without executing it. |
| `:context` | Trace an address or a rule applied to a particular subject. |
| `:relations` | Inspect an individual's links, memberships and available actions. |
| `:preview` | Consider an operation or batch without publishing it. |
| `:state` | Print stored records in opening syntax. |
| `:issues` | Inspect missing definitions, unmet requirements and pending openings. |
| `:log` | List submitted inputs or retrieve a saved answer by number. |
| `:load` | Add one file to the current World. |
| `:new` | Request a live copy of a definition with sufficient defaults. |
| `:browse` | Open the terminal inspector in this run. |
| `:reset` | Reopen an editor project and discard the current run and log. |
| `quit` | Leave the session. |

Use `:help world` for the current vocabulary. The topics `actions`, `filters`, `functions` and `definitions` list each kind of declaration. The built-in `:help manual` indexes the operating guides bundled into Strix. This specification is a separate publication.

## B.6 Project operation

**Opening a World.** In a source file, put opening bindings before the first declaration. They are evaluated in order after realization. An interactive binding can replace a local name after the replacement succeeds. It cannot shadow an established nonlocal identity. Use `:help world` to find declarations and `:issues` to find what is missing.

**External data.** A source binding such as `rules : $text."rules.txt"` captures text relative to that source file. At the prompt the relative path starts in the working directory. A later edit to the file leaves the captured string alone.

**Annotations.** In tic-tac-toe, read `@Square.Mark.-Meaning`. Indentation attaches the note to Mark. Use `%` for a tag that Inspection can find. A tag can classify source addresses for editorial work without introducing a filter.

**Keeping a position.** The command `:state` prints stored instance data. Load it alongside the definitions in place of the previous openings. The new run takes those values as its starting point and derives memberships again. Session bindings, history and the order of host-managed collections are separate. Restoring ordinary records alone cannot promise to reproduce a run.

| I want to… | Read next |
| --- | --- |
| Learn the terminal, inspector and editor | [User's manual](../manual.md) and [Neovim guide](../../nvim/README.md) |
| Look up a form or operation | [Quick reference](../syntax.md), [functions](../functions.md) and [standard library](../library.md) |
| Check a precise rule or a current limit | [Language specification](../specification.md) and [diagnostics](../diagnostics.md) |
| Connect an implementation or evaluate a proposal | [Architecture](../architecture.md), [coverage](../coverage.md) and [language goals](../goals.md) |

[Return to the contents](README.md)
