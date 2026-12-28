# 8. Declarations and data

[Contents](../README.md) · [Previous · Notation and lexical structure](../notation.md) · [Next · Paths and relationships](paths.md)

## 8.1 Document structure and scope

```ebnf
document     = { worldBinding | contribution | declaration | output }
declaration  = ( definition | opening ) { member | contribution } | function | compact
member       = dataMember | annotation | ruleClause
dataMember   = field | record | schema | table | ordered | link | "*" field
ruleClause   = sourceLine | testLine | nextCase | peer | targetLine
             | actionArg | changeLine | steps
definition   = "::" name ( "_" | type ) NL | "::" "_" type NL
opening      = ";" ( name | "_" | pattern ) type NL
signature    = "::" name "->" [ [ "+" ] ( type | "_" ) ] NL
compact      = "::" name "?" type [ "and" expr ] NL
worldBinding = id ":" ( request | external ) NL | ordered
```

A header begins a new declaration. The next header, an output statement or the end of the document closes it. A World binding is legal only at file scope. Put opening bindings before the first header. A contribution naming its own source attaches to that source even if another declaration is open. An output statement closes the enclosing declaration regardless of indentation.

**Header selection.** After `::` and a name, `_` establishes a root, `^` introduces a parent, `->` introduces a function signature, and `?` introduces a compact membership rule. The parent determines whether the body describes data or implements a contract. An anonymous group (`:: _ ^Filter`) exposes its outcomes. A header beginning with `;` supplies an opening. Inside a member, the colon in `; player : ^Turn` identifies a live requirement.

**Body selection.** The member production lists alternatives across owners. A definition takes fields and links. An opening supplies initial data. Only instance data accepts the printed change mark. A function takes inputs, locals and a result (10.1). A Filter, Invariant or Action takes the clauses of its contract (11.1 and 12.1). Annotations and addressed contributions can attach independently of the required clauses.

**Order.** Collect names before linking independent declarations. Reversing their textual order must preserve the resolved requirements. Order remains significant for positional parameters, opening bindings, ranges, ordered entries, decision chains, staged action steps and output. Indentation controls containment where a member admits children. It cannot reassign a header to a nested scope.

## 8.2 Fields, references and nested data

```ebnf
field        = [ ";" ] id ":" ( type | scalar | range | external ) NL
scalar       = literal | "@" name
record       = id ":" type NL childFields
childFields  = dataMember { dataMember }
schema       = id ":" NL type ":" type NL
table        = id ":" NL tableRow { tableRow }
tableRow     = "@" name ":" scalar NL
ordered      = "+" id ":" ( type NL | entries NL | NL indentedItems )
entries      = item { "|" item }
item         = expr | quotedEntry | external
indentedItems = { entries NL | id ":" type NL [ childFields ] }
```

The sequences `childFields` and `indentedItems` require indentation under their owner. A captured external scalar can fill a compatible literal position (8.4). A range provides alternatives during realization (8.3). A reference must resolve compatibly with its declared destination (9.2).

| Owner and form | Interpretation | Validity condition |
| --- | --- | --- |
| Root, `key : ^T` | Establish a field requirement. | A scalar literal alone cannot introduce an untyped integer field on a root. A direct definition reference can supply a nominal default. |
| Derived type, `key : value` | Supply a default for an inherited field. | A derived type can add fields. It cannot redeclare an inherited field type. |
| Opening, `key : value` | Override the default for this individual. | Every required field must resolve before admission. Unknown ordinary fields fail. |
| Record, `key : ^T` with children | Introduce a definition qualified by owner and key, derived from T. | Child fields are more deeply indented. The containing field refers to that definition. |
| Empty heading with type row | Declare a typed key and value table. | Exactly one schema row. Supplied keys are distinct compatible definitions. Primitive keys fail. |
| Ordered member, `+ key :` | Retain each following indented item in order. | A typed sequence checks every entry. Repeated values occupy distinct positions. An empty block supplies zero entries. |

A named row inside an ordered block introduces a qualified definition under the collection. The row can have child fields. Its name and its position can both reach it. A reference supplied as an ordinary item acquires no row key. Use a position to distinguish repeated entries. A replacement of a table or ordered member replaces the whole value.

An opening or function binding evaluates one expression per ordered item. Stored data accepts literal entries, references and nested literal constructors. In `+ change :` the Action contract gives the ordered entries a distinct role as steps (12.3).

## 8.3 Ranges and opening expansion

```ebnf
range        = bound ".." bound [ "step" bound ]
bound        = integer | "@" path
pattern      = { fixed } substitution { fixed | substitution }
substitution = "{" id [ ":A" ] "}"
```

A fixed portion of an ID pattern is copied verbatim. Substitute the decimal value of each named integer field. The format `:A` maps 1 through 26 to A through Z. Reject an unclosed substitution, missing or incompatible field, unsupported format, invalid generated name or duplicate ID. Formatting affects the ID alone.

Resolve each bound before expansion. An opening can use a definition's integer field before any instances exist. A request can read live bounds. The default step is 1 when the first value is at most the last and -1 otherwise. Reject zero and a step directed away from a distinct endpoint. Include the first term and every successive term up to the bound. Equal endpoints give one item.

```strix
; {Column:A}{Row} ^Square
    Column : 1 .. 3
    Row : 1 .. 3
    Mark : blank
```

There are two independent range fields. Form their Cartesian product with the first varying fastest. The first four generated identities are A1, B1, C1 and A2. The constant binding applies to all nine copies. Expansion order determines these assignments. A later selection has its own enumeration order.

An expansion producing more than one request requires a pattern or automatic ID. Reserve explicit IDs before allocating anonymous ones. Limit one range and one expanded opening to 100,000 entries each. A missing dependency can leave an identity reserved and its opening pending. A pending identity is outside the live population.

## 8.4 External values and annotations

```ebnf
external   = "$" id "." ( name | quotedEntry )
annotationValue = quotedEntry | scalar
annotation = "-" space note { "|" note } NL | "%" tag { "|" tag } NL
note       = id ":" annotationValue
tag        = id [ ":" annotationValue ]
inspect    = "@" path ( ".-" | ".%" ) id
```

**External input.** The dot in `$text."rules.txt"` separates provider and key. A provider returns a literal string, signed integer or Boolean. Capture once per distinct provider and key in a document. Reading a new document can capture again. Inspection, projection and reusing the parsed document keep the captured value. Source-like text returned by a provider remains data.

The built-in text provider resolves a relative key under the source directory or the prompt's working directory. It preserves trailing newlines. Absolute paths, traversal outside the directory, escaping symlinks, nonregular files and NUL bytes are rejected. Additional providers belong to the host.

**Attachment.** An annotation aligned with declaration members belongs to the declaration. Indent it farther beneath a binding or relationship to attach it there. In the board definition the note below `; Mark : ^Mark` is read as `@Square.Mark.-Meaning`. Moving that note to the field's indentation would make its address `@Square.-Meaning`.

**Values and classification.** A note requires a value. A bare tag reads as true. A quoted pipe stays within its value. An empty entry between separators is invalid. An address held by a note can be followed at inspection time. Annotation lookup can follow the copy's definition and its ancestry. A tag-only question returns directly tagged addresses. Combining tags with a type selector selects live individuals and considers inherited tags. Neither form creates World membership.

**Printed records.** A leading `*` on a stored field identifies a difference from that individual's realized opening value. Loading the record makes the supplied value the new starting point. Notes, tags and prior history are outside that record.
