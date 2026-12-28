# 9. Paths and relationships

[Contents](../README.md) · [Previous · Declarations and data](source.md) · [Next · Functions and expressions](values.md)

## 9.1 Name resolution and path evaluation

```ebnf
path       = id { "." ( id | "^" ) }
address    = "@" path
candidate  = "_" { "." ( id | "^" ) }
parentRead = "^" "." ( id | "^" ) { "." ( id | "^" ) }
position   = "." ( integer [ ".." operand ] | "(" expr [ ".." expr ] ")" )
access     = position { "." ( id | "^" ) | position }
```

**Root selection.** For an addressed read, resolve the longest known identity before the first parent step. At equal length, the lookup order is defined symbol, local binding, live ID. A qualified ID may consume several segments. Declaring that ID creates no relationship between its segments. For a relationship question reserve at least the final segment for the key.

**Continuation.** Follow remaining fields from left to right. A step that continues through a subject requires a single identity at that point. Selecting a position can supply one. A number or a set of several destinations cannot supply an implicit choice of subject. At the final field retain its holder and key until any location question has been answered.

**Ancestry.** In `@X.^.^`, start with the individual X, follow its definition Player, then follow Player's parent Mark. Membership in Turn cannot redirect either step. In a subject expression `^.field` begins the same traversal from the implicit subject. In `^Player` the caret introduces a named concept. The two uses are distinguished by the following dot.

**Positions.** Positive positions begin at 1. Resolve a negative position by adding the length and 1. A single zero or an out-of-range position fails. A slice resolves both ends, includes both and follows their direction. It preserves the sequence kind even for one item. The empty prefix `1 .. 0` is special inside a slice. As a standalone range it produces two integers.

In `@moves.-1.Mark`, the sign followed by a digit introduces the last position. The field is then read on the selected identity. In `@Square.Mark.-Meaning`, the sign followed by a name introduces metadata. Use `.(expr)` for a computed position and `.(expr .. expr)` for computed bounds. Text positions count Unicode code points.

## 9.2 Requirements and fact contributions

```ebnf
origin       = "@" name | type
destination  = "@" name | type | name
link         = id ( "->" | "<->" ) destination NL
contribution = origin "." id ( ":" ( scalar | type ) | arrow destination ) NL
             | destination "<-" origin "." id NL
arrow        = "->" | "<->"
```

An enclosing declaration can supply the source of a link. An external contribution must identify its source and key. Resolve a type requirement against each applicable realization. Resolve a concrete contribution against the identified subject. Keep requirements and facts separate even if they use the same key.

| Form | Cardinality and consequence |
| --- | --- |
| `Mark : ^Mark` | One compatible reference. A compatible definition may satisfy it. |
| `; Mark : ^Mark` | Exactly one compatible live individual. This is the board's field contract. |
| `Mark -> ^Mark` | One or more live destinations, each satisfying the required type. |
| `^Square.Mark -> ^Mark` | Impose a relationship requirement from outside the declaration. This is an alternative design for the field. |
| `@B2.Mark -> @blank` | Supply a concrete fact about one square. Repeating it supplies no new destination. |

`@blank <- @B2.Mark` has the same source, key and destination as the last row. `<->` additionally asserts the reverse direction under the same key. Its participants must be identifiable. A self-link need only occur once. A reverse lookup of an ordinary directed fact never requires a second assertion.

A single live field cannot simultaneously accept blank and X. An incompatible contribution conflicts with the existing fact. Replacing the mark requires an admitted action. A concrete link may exist without imposing a requirement on all peers. A requirement attached to a single membership rule applies to its admitted subjects and refinements. A peer decision group cannot introduce that requirement on all its cases by this form.

## 9.3 Relationship patterns and result shape

```ebnf
relation    = left ( "->" | "<->" ) endpoint | endpoint "<-" left
left        = ( address | type | "_" ) "." ( name | "_" )
endpoint    = address | type | literal | "_"
factRequest = "?" relation
```

Decompose a pattern into source, relationship and destination. Normalize `<-` by swapping the written sides. For `<->` require the reverse fact under the same key. Match against the relevant declarations, clauses or current individuals. A fixed relationship can include a path. A hole in the key permits scalar fields as well as links.

| Pattern at the opening | Positions supplied by search | Result |
| --- | --- | --- |
| `? @B2.Mark -> @blank` | None | Boolean true |
| `? @B2.Mark -> _` | Destination | One live ID, blank |
| `? @B2.Row -> _` | Destination | One scalar, 2 |
| `? _.Mark -> @blank` | Source | Nine distinct live square IDs |
| `? @B2._ -> 2` | Key | Two rows, one each for Column and Row |
| `? _.Mark -> _` | Both ends | Nine rows retaining the pairings |
| `? _._ -> @blank` | Source and key | Incoming fact rows |
| `? ^Square.Mark -> _` | Required destination | The concept reference `^Mark` |

**Result selection.** With no open positions, return a Boolean. An open key or two open endpoints require rows. With one open end, collect distinct live identities in encounter order. Only one non-live destination on a fixed source can reduce to a single value. Other mixed or multiple non-live answers retain rows. A completed search for one open end with no matches yields an empty population.

**Scope.** `@Play.target` reads the declared selector. `? @Play.target -> _` enumerates its currently eligible subjects. `? ^Play._ -> _` exposes the action contract. Giving these the same answer would lose the distinction between a requirement, its current extension and its declaration.

## 9.4 Identity, location and capture

A bare name is sufficient only where the enclosing form and scope determine what it denotes. A typed opening binding can accept a live ID. An Atom position can accept an unquoted word. An expression can resolve a local, a candidate field or a call. Use an explicit address to designate a known individual in a comparison. `"X"` supplies text. `@X` designates the live player. The string cannot satisfy a live player input.

| Use site | Resolution and retention |
| --- | --- |
| `Mark : blank` in the opening | Resolve the ID under the live field requirement and store the link. |
| `mark : B2.Mark` at the prompt | Resolve the root now and preserve the field path. Later writes to the field are visible. |
| `before : @mark` at the prompt | Read the path now and retain its answer. The saved identity still designates the same individual. |
| `_.Mark == @blank` in a predicate | Address blank as the comparison operand. Each candidate supplies a fresh left operand. |
| `@B2.Mark` at the prompt | Follow the address for inspection in the current state. |
| `@Count` in a callable binding | Retain a function reference. A later application chooses its inputs and reads its own state. |

After `Play B2 X`, `mark ?owner` gives B2, `mark ?key` gives the Atom Mark, and `mark ?value` gives X. The saved `before` still gives blank. A field literally named `owner` would be reached with a dot. The suffix selects information about a result and creates no such stored field.

A location is identified by a holder and a key. Two different written paths can resolve to that same location. Two different locations can contain the same value. Comparing their current contents cannot establish that future writes will affect both.
