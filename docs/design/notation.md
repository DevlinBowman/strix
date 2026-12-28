# 7. Notation and lexical structure

[Contents](README.md) · [Previous · Worlds and runs](features/runs.md) · [Next · Declarations and data](syntax/source.md)

## 7.1 Interpretation of a form

A **mark** is a written unit such as `:`, `::` or `->`. A **form** is an arrangement of marks and operands accepted in a particular context. A **role** determines what the form contributes to its enclosing construct. The same spelling can introduce a requirement in one role and supply a value in another.

Strix takes a convention from SDOS. The marks carry structure across different authored vocabularies. A reader can identify a binding before knowing the name of the field. Strix adds contracts, expressions and execution contexts to that convention. Only forms admitted by a Strix context are available there.

Read a statement from the outside in. Identify its enclosing declaration or request, locate its main separator, determine which positions the enclosing form supplies, then resolve the remaining operands. Apply type and effect checks to the resulting structure.

```strix
:: Play ^Action
    target : ^Playable
    ; player : ^Turn
    change : Mark = player
```

| Fragment | Syntactic position | Contribution |
| --- | --- | --- |
| `:: Play` | Header introducer and name | Introduces a reusable declaration named Play. |
| `^Action` | Declared parent | Selects the contract that assigns roles to the body. |
| `target :` | Clause binding | The contract expects a selector here. Its admitted subject becomes the implicit first input. |
| `^Playable` | Selector | Requires current membership in Playable. The subject is a square. |
| `; player : ^Turn` | Explicit parameter | Requires one more live individual. Turn determines which individual qualifies. |
| `change :` | Clause binding | The contract admits a mutation in this position. |
| `Mark = player` | Destination and replacement | Resolve Mark on the selected square. Read player from the explicit input. Propose a new live link. |

The colons have the same job in all three body lines. The binding on the left and the enclosing contract determine whether the right side supplies a selector, an input requirement or a proposed write. The equals sign belongs to the mutation inside the final binding. Reading the declaration causes no move.

## 7.2 Grammar conventions and entry points

Clauses 7 through 12 use extended Backus-Naur form (EBNF). Quoted text is literal Strix. Unquoted names designate syntactic categories. Juxtaposition specifies order, `|` separates alternatives, `[ ]` encloses an optional part, `{ }` repeats zero or more times and `( )` groups a choice. These five conventions apply only outside quotes. A continuation beginning with `|` belongs to the preceding production. `NL` ends a logical line, including the last line of a file.

```ebnf
id       = letter { letter | digit | "_" }
name     = id { "." id }
type     = "^" name
integer  = [ "-" ] digit { digit }
boolean  = "true" | "false"
literal  = integer | boolean | string | id
```

For example, `"[" operation { input } "]"` requires literal brackets around one operation and its input positions. The braces are grammar notation. The operation's signature fixes the legal number of positions. Conversely the braces in `{Column:A}` are literal source characters. A production describes the arrangement of parts. The accompanying conditions constrain their number, kinds and effects. The productions give the canonical forms. A contract can substitute its own clause names.

The lexical categories `letter`, `digit`, `space`, `string` and `quotedEntry` are defined in 7.3. The category `fixed` denotes a run of literal pattern characters outside substitutions (8.3). An indented group consists of the following lines at a deeper level than their owner.

| Entry point | Unit consumed | Result or effect |
| --- | --- | --- |
| Source document | Header, member, World binding, contribution or output line | Declarations, opening requests and work to perform at opening |
| Expression | Operands, application, operators and projections | A value, possibly a description of an action |
| Request | Source, refinements and an optional final question | A live subject, selection, computed answer or captured result |
| Command | Inspection, binding, execution or session operation | A report, retained name or attempted transition |

A question at the prompt can enumerate the live population. Inside a function, a leading `?` has narrower operands. It can examine an application or a directed relationship. Moving a line between these contexts requires checking the receiving grammar. Parentheses group a construct within that grammar.

## 7.3 Tokens, spacing and literals

A `space` is a horizontal space or tab. Letters are ASCII A through Z and a through z. Digits are 0 through 9. Case is significant. The field `Mark` and the parameter `mark` are distinct. An underscore inside an identifier is an identifier character. An isolated `_` occupies a syntactic position of its own. A declaration name admits qualified segments. Parent steps and numeric positions belong to paths.

**Lines.** Ignore blank lines and surrounding spaces and tabs. After trimming, a source line beginning with `#` or `//` is a comment. Neither starts a trailing comment. Inside an expression `#` counts an operand. At the prompt a leading `#` can count a request. Keep each quoted string on one line.

**Boundaries.** Separate header parts and relationship arrows with whitespace. Attach `@` and `^` to their names. Write a binding with spaces around its first separating colon. The spaces aid recognition. A metadata prefix `-` requires a space or tab before its key. A result question joins `?` to its word. `? count` instead starts a question about a name. The spacing of a signed argument or an ordered constructor can determine where a call ends (10.3).

| Literal kind | Accepted representation and constraints |
| --- | --- |
| Integer | Signed decimal from -2147483648 through 2147483647. Intermediate arithmetic must also fit. |
| Boolean | `true` or `false`. A count of zero still has integer type. |
| String | Double quotes delimit expression text. `\n`, `\r`, `\t` and `\xHH` encode newline, carriage return, tab and one hexadecimal byte. A backslash otherwise quotes the next character. |
| Atom | A bare identifier in an Atom position. Resolution of an identifier depends on its context. |
| Quoted entry | A `quotedEntry` permits either paired double or paired single quotes around annotation values, ordered items and external keys. Pipes inside quotes are data. |

**Token boundaries.** Scan a quoted string through its matching unescaped quote. Keep a dotted name together up to a position or range. Recognize `..` before a path continuation, `!=` before a command prefix and `=>` before assignment. In a relationship, the entire arrow separates the two sides. A pipe separates entries only at the current nesting level.

**Word ownership.** Function names, parameters and locals exclude `if`, `then`, `else`, `and`, `or`, `not`, `true` and `false`. The four primitive names are built in. `S` and `^Strix` address the standard library. `step` belongs to ranges. Native rule words such as `target` and `where` derive their roles from contracts. A Universe can supply different names for those roles.

## 7.4 Relationships carried by marks

A mark has a useful common reading when a reader can carry it across contexts. The enclosing form supplies the missing verb or participant. The following distinctions determine how to read a composite form before looking up its names.

| Mark | Common reading | Source of the precise meaning |
| --- | --- | --- |
| `::` and `:` | Introduce a declaration or bind a part of it | A header supplies a name and kind. A member binds a key to what that kind expects. A leading colon at the prompt introduces a tool command. |
| `;` | Require a live individual | A header requests one. A field or parameter demands one. The prompt inspects an existing one. |
| `^` | Belonging | A header gives ancestry, a typed input requires conformance, a predicate tests membership, a selection finds members. A bare caret on a path follows declared ancestry. |
| `@` and `.` | Designation and continuation | Start at an address and follow its path. A request binding can retain the answer obtained there. A dot may also join the segments of a single known identity. |
| `->`, `<-`, `<->` | Direction between participants | A fact names the relationship. A function supplies the result relationship implicitly. Reversing the spelling preserves direction. Symmetry requires both facts. |
| `?` | Ask for information | In a compact header, name a selection. At the beginning of a request, test or search. After an operand, specify which information to return. |
| `+`, `\|` and `>>` | Order, separation and passage to a next stage | An ordered binding preserves entries. A pipe separates peers under their enclosing form. A pipeline passes selected entries to a subsequent test or operation. |

Some uses depend entirely on position. `%` begins a tag on a member line and denotes remainder between integers. A leading `*` in a displayed record reports a difference from the opening value. Between operands it multiplies. The [mark index](reference.md) groups these uses by spelling.

**Design boundary.** Equality of resolved values, identity of a field, identity of the route to it and equivalence of two rules answer different questions. `==` compares values. There is no general equivalence operator. An SDOS reservation or a proposed comparison such as `@=` or `<=>` grants no additional Strix syntax.

## 7.5 Supplying an omitted position

An isolated `_` always occupies a position. The enclosing form determines whether the position stays unnamed, receives an existing input, or requires an answer. In particular, its presence never removes a required argument from a signature.

| Form | Who supplies the position? | Consequence |
| --- | --- | --- |
| `:: Mark _` | The author specifies a root. | No declared parent is sought. |
| `; _ ^Square` | The opening allocator supplies an ID. | The copy has an identity. Its required values must still be provided. |
| `:: _ ^Filter` | The group name is omitted. | Named outcomes remain available without a group property. |
| `player : _` or `-> _` | Uses constrain the input or result. | The type can remain open. A live modifier still requires identity. |
| `_.Mark == @blank` | The predicate supplies the current candidate. | Read that candidate's Mark. Repeated uses refer to the same subject. |
| `? _.Mark -> _` | The relationship search supplies both endpoints. | Preserve the matching pairs. The two holes need not denote the same individual. |
| `? @B2._ -> 2` | The search supplies the key. | Preserve each matching relationship, even when values coincide. |
| `[Play _ _]` | A completion search may supply a square and a player. | Two input positions exist. Execution requires both to be filled. |
| `^Square >> S.print _` | Iteration supplies the current square. | Print each selected identity in order. |

The difference between `_.Mark` in a predicate and `_.Mark` in a relationship pattern follows from the enclosing operation. The predicate starts with a candidate and reads a field. The pattern asks which sources participate. The enclosing form determines which operation supplies the position.

## 7.6 Composition across contexts

A subexpression may occupy a position when the receiving form admits it, its result satisfies that position's contract and its effects are permitted there. Apply all three tests. A Boolean expression fits a predicate. An action that would establish a Boolean field still cannot appear there as a command.

| Receiving position | Admitted contribution | Boundary |
| --- | --- | --- |
| Field on a definition | Requirement, compatible reference, default or structured data | A calculation belongs in a function or rule unless the data form explicitly permits it. |
| Function argument | One operand of the declared kind | Parenthesize a nested call, comparison or calculation to make it one argument. |
| Predicate | Boolean expression over its inputs and current subject | A population needs a test or reduction. It has no implicit truth value. |
| Relationship test | Source, key and destination | Fix all three positions for truth. An open position can change the answer to a collection or rows. |
| Result expression | A value satisfying the signature | An application value can be returned without executing it. A terminal output statement supplies no value. |
| Pipeline refinement | Boolean per input | A final suffix consumes the whole selected result. A terminal action requires command authority. |
| Mutation | Writable destination and compatible proposal | A readable path need not be writable. Select a second target through an ordered child action. |
| Successor projection | Complete application followed by an expression | The expression observes a proposed state. The enclosing computation remains read-only. |

For `(? _.Mark -> @X) ?count == 0`, first form the directed question. Its one open endpoint yields square identities. Count consumes that selection and yields an integer. The comparison consumes two integers and produces a Boolean. Dropping `?count` would ask a scalar comparison to consume a population. Dropping the comparison would leave an integer in a Boolean position. Each mark changes which outer forms can accept the result.
