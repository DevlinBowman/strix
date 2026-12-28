# 11. Selection and requests

[Contents](../README.md) · [Previous · Functions and expressions](values.md) · [Next · Operations and effects](operations.md)

## 11.1 Selectors, predicates and guarantees

```ebnf
selectors   = type { "|" type }
sourceLine  = "is" ":" selectors NL
testLine    = "where" ":" expr NL
nextCase    = "else" ":" id NL
chain       = testLine [ { nextCase testLine } nextCase ]
peer        = id ":" ( expr | "else" ) NL
decision    = chain | peer peer { peer }
filterBody  = sourceLine decision
guarantee   = sourceLine testLine
```

The productions use the native vocabulary. In a Universe, `^Selector` supplies an admission domain, `^Predicate` supplies a Boolean test and `^Mutation` supplies a proposed change. Follow the role of a clause even when a different contract renames it. A Filter returns qualifying identities. An Invariant requires every admitted subject to pass before the state can be established.

**Source.** Selector alternatives must share a subject model. A match through any alternative admits the individual once. Check the selector before the predicate. In a `where` clause, `Mark` reads the current subject's field when no more local binding supplies the name. `_.Mark` makes that subject explicit. `^Empty` tests current membership. An unavailable subject cannot be supplied by an unrelated clause.

**Compact form.** In `:: Empty ? ^Square and _.Mark == @blank`, split immediately after the first selector. Under the default Filter contract, bind `is` to `^Square` and `where` to `_.Mark == @blank`. Omitting the entire `and` part supplies true. A top-level `or` would let a candidate bypass the source and is rejected. Group any disjunction within the predicate.

**Outcomes.** A chain tests in order. The header names the first case. Each `else : name` introduces the next case and the last one is unconditional. Peer outcomes require exactly one match without priority by position. At most one peer may bind to `else`. It fills a gap, never an overlap. Rejection at the source excludes all cases. An unresolved test does not justify a fallback.

## 11.2 Request assembly and iteration

```ebnf
request   = pipeline | "@" "(" pipeline ")" | "#" "(" pipeline ")"
pipeline  = start { ">>" expr } [ suffix ]
start     = path | address | type | range | expr | "?" [ question ]
question  = name | type | relation | expr
projectionWord = "?id" | "?type" | "?concept" | "?owner" | "?key" | "?value" | "?count"
suffix    = projectionWord | "?has" id | "?exists" | "?lowest" id | "?random"
```

This is the read-only request form. The case `"?" relation` is the `factRequest` of 9.3. A standalone addressed subject can also capture a binding. The prefix count admits a direct selection such as `#^Square`. Tag queries use the inspection grammar (8.4). A terminal operation replaces the last refinement under the command rules in 12.4.

| Start | Domain or input | Result before a final suffix |
| --- | --- | --- |
| `?` | All live individuals | Current population |
| `? Square` or `? ^Square` | Individuals of a named type | Same identities, displayed as records or a compact list respectively |
| `? Play` | Current target selector | Eligible squares, independent of any player input |
| `? @B2.Mark == @blank` | Fixed operands | One Boolean when both operands resolve. No search is required. |
| `? _.Mark == @blank` | Live candidates | Individuals satisfying the test |
| `? _.Mark -> @blank` | Matching facts | Sources of the specified relationship |
| `? [Play @B2 _]` | Applications matching a pattern | Complete admissible requests retaining the participant pairing |

**Stage rule.** Split at a top-level `>>`. Delimiters inside quoted strings, parentheses or application brackets belong to the nested form. Each refining stage must supply a Boolean. Test each surviving item as `_`, preserving order. A typed source constrains its fields before evaluation. A free search can encounter incompatible candidates (20.2).

**Composition trace.** In `^Square >> _.Row == 2 >> _.Column == 2 ?count`, the type supplies nine squares. The first stage keeps A2, B2 and C2. The second keeps B2. The final suffix reduces that selection to the integer 1. Counting before filtering would discard the subjects the next predicate requires. The grammar therefore places the outer question last.

## 11.3 Request questions and expression projections

A standalone `?` introduces an inquiry. An attached result word such as `?count` takes information from a preceding result. The single outer suffix of a request applies to the complete pipeline. A standalone inquiry after `=>` or `>>` belongs to the expression that follows that operator. A grouped expression can contain its own projections.

| Suffix | Accepted context | Operand and result |
| --- | --- | --- |
| `?id` | Both | Return the live ID or definition reference of an identity-bearing value. An integer has no ID. |
| `?type`, `?concept` | Both | Return the scalar's type as a concept reference. |
| `?has` followed by a key | Both | Test for the field, including a declared requirement that has no supplied value. |
| `?owner`, `?key` | Both | Require a location and return its holder or final key. |
| `?value` | Both | Materialize the current answer. |
| `?count` | Both | Count the supported entries, members, rows or text code points. |
| `?exists` | Request | Test resolution or the existence of a supported group. Zero, false and a valid empty selection exist. |
| `?lowest` followed by a key | Request | Choose the first minimum of an integer field in a nonempty population. |
| `?random` | Request | Draw once from a nonempty supported input and retain the result. |
| `?inputs`, `?reads`, `?changes`, `?reason` | Action evidence | Expression projections on supported applications or records. See 12.2 for the available evidence. |

Here `projectionWord` covers the single-word entries marked Both. The additional keyed form `?has` consumes exactly one identifier. Each expression projection acts on the preceding result at its own grouping level. `? ^Empty ?count ?type` is invalid as a request. Bind the count first, then ask for its type.

**Nested relationship.** In `-> (? _.Mark -> @mark) ?count` the first arrow introduces a function result. The parentheses contain a forward relationship inquiry with an open source. The suffix counts the matching sources. The input `mark` supplies the destination, so the search runs from a known destination to unknown sources even though the arrow points right. Use the directed spelling in expressions. The reverse and symmetric spellings in 9.3 belong to the relationship request reader.

## 11.4 Retention and rebinding

A World binding names a request. Opening bindings run after realization in file order. A session may rebind a local only when the replacement succeeds. Reject duplicate opening names and attempts to shadow an established nonlocal identity. An existing alias retains the original resolved root through later rebinding.

| Binding | Fixed at binding time | Reconsidered on a later read |
| --- | --- | --- |
| `square : B2` | Identity | Current fields |
| `mark : square.Mark` | Root and route | Current value at that location |
| `free : ^Empty` | Selection rule | Matching identities |
| `links : ? _.Mark -> @X` | Relationship pattern and resolved roots | Current matches, even if the first answer was empty |
| `opening : @(^Empty)` | Members of the selection | Current fields of those members |
| `total : free ?count` | Integer answer | Nothing |
| `first : ^Empty ?lowest Row` | Ordering criterion | First minimum under current membership |
| `chosen : ^Empty ?random` | One draw | No further draw |
| `played : Count @X` | One call's result | No further call |

The use site determines how far `@` reaches. In `@(^Empty)` it captures a whole request. In `Count @X` it selects the operand X. In an addressed range bound it supplies an integer. A retained function can be called again. A retained integer cannot be reevaluated as the call that produced it.
