# Strix language specification

Working draft. This document describes the implemented language. [Sections 1.4 and 1.5](#14-architectural-responsibilities) establish the responsibilities to preserve when reorganizing the interpreter. [Section 16](#16-scope-and-open-decisions) records open decisions separately.

**Provisional action notation.** The interpreter supports specified actions and ordered steps experimentally. The current spellings `[]`, `!`, `=>`, the action evidence questions and step modifiers remain open for discussion. Their presence in the interpreter or examples does not settle how a binding retains a request, an identity or a result. The [development objective](goals.md#current-objective) describes the capabilities independently of these choices.

## 1. Language model

Strix describes facts about named subjects and rules for deriving further facts. A declaration can require a relationship, an instance can supply it, and a question can leave either end open. The same identity can satisfy several rules at once.

### 1.1 What exists

| Term | Meaning |
| --- | --- |
| Universe | The contracts available to a World. A contract identifies the clauses of a rule and may supply functions that govern its result. |
| World | A linked set of definitions, functions, rules, opening requests and named subjects interpreted under one Universe. |
| Definition | A named description with at most one declared parent. An ordinary data definition specifies fields and may supply defaults. |
| Instance | A distinct live identity realized from a data definition. Two instances with equal fields remain distinct. |
| Fact | A value or relationship established by declarations, current state or a successful derivation. Its scope is limited to the subjects and conditions that establish it. |
| Selection | The individuals satisfying a source and its tests. Membership preserves the identity of each selected subject. |
| Function | A computation that returns a value from its inputs and the facts it reads. |
| Action | A specialized function that proposes one transition of the World. The runtime checks the proposal before establishing any change. |

### 1.2 How a World is interpreted

1. Read declarations and contributions. Index names so a reference can precede its definition. Expand repeated openings before linking expressions. Resolve contracts and dependencies.
2. Reserve named IDs before allocating anonymous IDs. Realize complete instances. Evaluate the file-level subject bindings in order against the opening.
3. Answer requests from the current state. A successful change can alter derived answers without any corresponding write to a derived field.

Vocabulary, theory and structure describe what is named, what follows and what is supplied. One declaration can contribute to all three.

### 1.3 Status of the rules

**Must** states a condition for a valid construct or required behavior in this draft. **May** marks an allowed choice. Examples illustrate local rules. Each source fragment has its own scope unless a dependency is stated. The command shell, editor, project loader and host callbacks are outside the source grammar.

### 1.4 Architectural responsibilities

**One declaration must have the same meaning wherever it is used.** Given the same subjects, rules, state and inputs, a direct evaluation, an authored question and an inspection of that question must agree. They can request different information and have different authority to act.

The following eight responsibilities guide the architecture. A single request can use several of them. The [architecture guide](architecture.md#where-this-lives-today) maps them to the current implementation.

| Layer | Owns | Boundary to check during a refactor |
| --- | --- | --- |
| Text front end | Source notation, tokens, parsing, grouping, operand boundaries, source locations and incomplete input. | The reader can locate an unmatched parenthesis without opening a match. Tools can recover the author's spelling. |
| Language core | Identities, paths, types, values, the expression graph, rule contracts and the operations defined on them. | A checked arithmetic operation has the same meaning in a constant check and a live call. |
| Compiler | Collecting declarations, resolving names, binding and typing expressions, linking Universe contracts and constructing a Program. | A host can inspect a linked action and its field types before opening a World. |
| Interpreter | Evaluating linked expressions, calls, control flow and mutation results using supplied inputs and read access. | The same graph can run with different arguments. Evaluating a pure function requires no World or compiler. |
| Runtime | Realization, live state, controlled reads, staged changes, projection, validation and publication. | Preview and execution check the same proposal. Only authorized execution may publish it, after rechecking the current state. |
| Discovery | Inferred requirements, dependencies, searches over open positions, explanations, proofs and counterexamples. | Each completed request returned by a search must pass the same concrete check in the same state. An incomplete search cannot establish absence. |
| Inspection | Presenting declarations, results and evidence, navigating source, describing requests, watches and session history. | Inspecting a proposal must leave the match and its choices unchanged. An authored calculation must remain usable without a display. |
| Application and development | Selecting a Universe, assembling World sources, connecting host capabilities, starting runs and routing tool and execution requests. | A headless run and an interactive session given the same configuration must apply the same rules. |

The shared **Strix Semantic Model** connects declarations, resolved identities, requirements and expressions to their source. The compiler links expressions against the language core’s types and operations. The interpreter evaluates those graphs, asking the runtime for live reads when needed. Discovery uses those same meanings to answer broader questions. When an expression requests a discovery result, the application connects it to a service returning typed answers and evidence. Language evaluation must be independent of terminal output, editor code and any particular solver.

Keep required checks available even when optional analysis is absent. A missing proof capability can leave a general claim open. A required guarantee that cannot be checked blocks publication. Inspection may explain either outcome. A command submitted through an inspector goes through the same execution boundary as any other command.

### 1.5 Who supplies a rule?

Responsibility for interpreting a rule and authority to define it are separate questions. Use the most specific owner that can state the rule for all of its intended uses.

| Owner | Responsibility | Example |
| --- | --- | --- |
| Strix | General language and runtime behavior shared by Worlds. | Following a link preserves the identity of its destination. |
| Universe | Reusable contracts and policies available to its Worlds. | Strata supplies the settlement rule for a `Loss`. |
| World | Authored definitions, relationships, rules and opening requests. | The tutorial defines a Guard with 4 HP and the conditions for repair. |
| Particular run | Realized identities, choices and established occurrences under those rules. | Repairing `c4` changes its HP while `c2` keeps its own value. |
| Host | External inputs, services and implementations supplied to the application. | The [practice host](../tests/fixtures/decks/setup.cpp) validates deck lists and shuffles physical copies. |

For example, [Wounded](../examples/tutorial/players.strix) supplies `is : ^Alive` and `where : Life < FullLife`. The reader preserves both clauses. The Filter contract supplies the current subject. The language resolves its fields. The runtime compares their values in the selected state. Discovery can trace both requirements back to Player. Inspection can show the fields and the decision.

## 2. Keywords and symbols

### 2.1 Words by scope

| Scope | Spelling and effect |
| --- | --- |
| Function syntax | `if then else` form a conditional. `and or not` are Boolean operators. `true false` are literals. These eight words are unavailable as function names, inputs or local bindings. |
| Standard library | `^Strix` and its short name `S` give access to [native operations](library.md). The library reserves `S` and its qualified names. |
| Primitive names | `Integer String Boolean Atom` are built in. A definition cannot reuse one of these names. |
| Range syntax | `step` introduces an increment after the upper or lower endpoint. |
| Clause types | `Selector Predicate Mutation` identify roles in a Universe contract. |
| Default vocabulary | `Filter` uses `is` and `where`. `Action` uses `target` and `change`. A Universe can supply different clause names (section 8). |
| Contextual clauses | `else` can also name the next outcome or supply a fallback (section 9). Requests accept result suffixes (section 11). Expressions can also count values with `#` or `?count`. |

### 2.2 Symbol map

| Mark | Meaning in context |
| --- | --- |
| `$` · `+` · `-` · `%` | Capture from an external source, preserve order, attach metadata or classify for inspection (section 3.3). |
| `::` · `:` | `::` begins a declaration. `:` binds a name. On a definition the binding becomes an expectation for each realization. |
| `;` | Request a live instance in a header. Require a live identity before a field or input. |
| `^` · `.^` | Name a type, parent, selector or membership test. A bare caret in a path follows one declared parent. |
| `@` · `.` | Address an identity or value. At the outside of a binding request, capture its answer. A dot qualifies a name or continues a path. |
| `->` · `<-` · `<->` | Direct a relationship, reverse its spelling or establish both directions. A function arrow points to a result type or expression. |
| `_` | Leave a position open. The position determines root, automatic ID, anonymous decision, inferred type, candidate or unknown endpoint. |
| `?` · `>>` | Ask a question, introduce a compact filter or select a result suffix. Pass each item through a further test or final invocation. |
| `\|` · `( )` | Separate selector alternatives. Parentheses group an expression, a call argument or a captured request. |
| `..` · `{ }` · `:A` | Form a range, substitute an integer into an ID or render it as a letter. |
| `=` · `==` · `*` | Assign in a mutation, test equality or multiply. In printed instance data, a leading star marks a changed field. Other operators appear in section 7. |

## 3. Source grammar

### 3.1 Reading the notation

The grammar uses quoted terminals, juxtaposition for sequence, `|` for alternatives, square brackets for an optional part and braces for repetition. `NL` ends a logical line, including the final line at end of file. A line starting with `|` continues the preceding production. The grammar gives the accepted core forms. The accompanying scope and type rules constrain them further.

```ebnf
id         = letter { letter | digit | "_" }
name       = id { "." id }
type       = "^" name
address    = "@" path
path       = id { "." ( id | "^" ) }
file       = { worldBind | external } { ( header { body | external } ) | ( output { worldBind | external } ) }
library    = "^Strix" | "S"
display    = library ( ".print" | ".write" )
output     = display ( expr | request | capture ) NL
           | pipeline ">>" display "_" NL
worldBind  = id ":" ( request | capture ) NL | ordered
header     = definition | opening | function | compact
definition = "::" name ( "_" | type ) NL
           | "::" "_" type NL
opening    = ";" ( name | "_" | pattern ) type NL
function   = "::" name "->" [ type | "+" ( type | "_" ) | "_" ] NL
compact    = "::" name "?" type [ "and" expr ] NL
body       = field | link | functionBody | clause | printed | ordered | annotation
clause     = sourceLine | ordered | peers | targetLine | actionArg | changeLine
printed    = "*" field
```

**Lexical rules.** Letters are ASCII A–Z and a–z. Digits are 0–9. Names are case-sensitive. Attach `^` or `@` to its name. A path can contain a parent step after its root. A declaration name cannot contain a parent step. `string` means quoted text (section 4). `literal` means a fixed part of a name pattern (section 14).

**Line boundaries.** Ignore surrounding spaces and tabs, blank lines and lines beginning with `#` or `//` after trimming. There is no inline comment delimiter. Header components and relationship arrows need separating whitespace. A binding splits at its first colon. A quoted string stays on one line.

### 3.2 Which declaration owns a line?

An ordinary binding before the first header belongs to the World. A header starts a scope that ends immediately before the next header or at end of file. Indentation within a definition can introduce nested records (section 4.2). A header with `;` requests an instance. A line of the form `; x : ^T` inside a definition or function is a live requirement.

Addressed contributions attach to their named source even inside another declaration. An empty table binding takes following type or reference rows (section 4). An empty function clause takes a structured expression (section 6). An empty mutation clause takes subsequent mutation rows until another binding or declaration (section 10). A compact header supplies its own filter clauses (section 9).

These productions describe the structural forms. A function takes exactly one `functionBody`. Only instance data accepts `printed`. On reload the value becomes the new opening value. Rule clauses use the names selected by the Universe. Sections 4–14 give the corresponding productions and restrictions.

### Output statements

A standalone `S.print` or `S.write` starts at file scope and closes the preceding declaration regardless of indentation. The session evaluates these statements once in source order after the host opens the World and resolves its bindings. Loading an additional file runs only its own statements. At the prompt each statement observes the current World immediately.

The operand may read a value, call a function or ask a question. `S.print` adds a final newline and `S.write` omits it. `S.format` returns a string for use in other expressions. Inspection displays strings without surrounding quotes and uses the usual compact form for collections. An action invocation, including a final action after `>>`, is invalid. A random selection must leave the World's draw sequence unchanged.

The statement supplies no World fact, binding or return value. Write `-> x` in a function and `S.print F 5` outside it to inspect the result of calling F. The spelling `-> S.print x` is invalid. See the [standard library](library.md) for collection, arithmetic, conversion, Unicode, pattern and output operations.

### 3.3 Captures, ordered data and annotations

~~~ebnf
capture    = "$" id "." ( name | string )
ordered    = "+" id ":" ( type NL | expr { "|" expr } NL | NL { indentedItem } )
annotation = "-" whitespace note { "|" note } NL | "%" tag { "|" tag } NL
note       = id ":" value
tag        = id [ ":" value ]
~~~

A capture in a binding value supplies a literal before linking. The source reader resolves each source and key once per file. The host may provide strings, signed 32-bit integers and Booleans. The built-in `text` source reads regular text files under the source directory. The [host contract and examples](annotations.md) describe provider registration and prompt behavior.

Opening bindings and function locals evaluate one expression per ordered item. Data fields accept literals, references and nested literal constructors. An indented item supplies an ordered value under a block header. A pipe inside a string is literal. A typed ordered field requires each supplied item to conform. A replacement supplies the complete sequence. Position and duplicate entries survive realization and iteration. A rule can carry ordered data separately from its clauses. Ordered fields cannot supply scalar operands.

An annotation aligned with fields belongs to the declaration. A deeper annotation immediately following a binding or relationship belongs to that member. Indentation determines these attachments and ordered block membership without changing the enclosing declaration. A metadata declaration starts its own line after indentation. Separate the leading `-` from the first name with a space or tab. One prefix applies to every pipe-separated entry on the line. Empty entries are invalid. Annotation values, ordered items and quoted external keys accept paired single or double quotes. Pipes inside quotes are literal. An annotation value can carry text, a scalar literal or an address read on inspection. Tags and metadata do not introduce World requirements, fields, action inputs or memberships.

Inspection reads `@path.-key` or `@path.%key`. A tag-only expression following `?` selects directly tagged paths. Combining tag terms with selectors such as `^Player` instead selects live IDs and consults each individual's own tags and declared ancestry. Both forms support Boolean grouping and `?count`. These questions are inspection operations outside the World expression grammar.

## 4. Types, definitions and realization

```ebnf
field   = [ ";" ] id ":" ( type | scalar | range ) NL
        | id ":" NL { row }
        | record
record  = id ":" type NL indentedFields
row     = type ":" type NL | "@" name ":" scalar NL
scalar  = integer | boolean | string | id | "@" name
integer = [ "-" ] digit { digit }
boolean = "true" | "false"
```

### 4.1 Values

| Type | Domain and spelling |
| --- | --- |
| `^Integer` | Signed decimal integer from −2147483648 through 2147483647. |
| `^Boolean` | Exactly `true` or `false`. Integer truthiness is unavailable. |
| `^String` | Double-quoted text. Escapes `\n`, `\r`, `\t` and `\xHH` encode newline, carriage return, tab and a hexadecimal byte. Other backslashes quote the following character. |
| `^Atom` | One unquoted identifier such as `Pending`. An atom and a string are different values. |
| `^T` | A reference satisfying the named definition or, where permitted, a live identity of that type. Section 5 specifies the accepted forms. |

### 4.2 Fields and defaults

A root data definition declares field types. A direct reference such as `Mode : @Standard` on a root also supplies a default and infers a nominal type. A literal integer alone cannot declare a root field. A derived definition inherits its parent's fields and defaults, can add typed fields and can set inherited values. Redeclaring an inherited field type is an error.

```strix
:: Quantity _
    Value : ^Integer

:: Pair ^Quantity
    Value : 2

; a ^Pair
    Value : 3
```

Each opening starts with a copy of the defaults, then supplies instance values. All required fields must be satisfied. Reading `@a.Value` yields 3 and `@a.^.Value` yields 2. Changing one instance leaves its parent and siblings unchanged.

On a named data definition, a typed field with more deeply indented
bindings defines an inline record. Its name is the owner's qualified name
followed by a dot and the field name. The record derives from the named
type. The containing field holds a reference to the new definition.
Returning to the field's indentation resumes its owner.

A block of ordered data can mix references with named rows of the form
`Name : ^Type`. A named row may have zero or more indented fields.
Its qualified name includes the collection name. The
[record tests](../tests/inspection/records.cpp) define `@Bundle.Items.Intro`
and `@Bundle.Items.Intro.Price`. The row is also addressable as
`@Bundle.Items.1`. A live copy can read `@copy.Items.Intro.Price.Units`
or `@copy.Items.1.Price.Units`. Inherited and
referenced rows retain their keys. If a key occurs more than once in
a list, use a position to select a particular occurrence. An ordinary
reference acquires no key from its spelling.

All ordinary ancestry, type and duplicate-name checks apply. These definitions belong
to the source and are shared by copies. Opening requests can use references
to existing definitions.

### 4.3 Tables

A schema requires exactly one type row. A heading like `Weights :` followed by `^Unit : ^Integer` declares one key type and one value type. A supplied table uses the same empty heading with rows such as `@Gram : 1`. Keys must reference distinct definitions satisfying the key type. Primitive keys and duplicate keys are errors. An override replaces the entire table. A row does not create instances.

## 5. Identity, paths and relationships

### 5.1 Resolve a path

For an addressed path, take the longest known identity before the first parent step. At equal length the resolver checks a defined symbol, a local binding and a live ID in that order. Traverse the remaining segments one at a time. An intermediate result must designate one subject. A scalar, table or multiple destinations cannot supply the next subject.

`@a.b` can therefore name the literal ID `a.b` even when `a` has a field `b`. A relationship question reserves at least the last segment for the relationship. Use `? @a.b -> _` to ask for the link itself. A qualified name establishes no link by itself.

A `.^` step follows the declared parent. On an instance this is its definition. On a definition it is its base. Derived membership cannot redirect the step. In subject scope `^.Value` starts at the implicit subject. Use `@x.^.Value` to start from a function argument.

### 5.2 Declare the permitted destinations

| Form inside a definition | Requirement on each realization |
| --- | --- |
| `Peer : ^Node` | One compatible reference. `Peer : @Model` supplies a definition, `Peer : n` a live ID and `Peer -> @n` an explicit link. |
| `; Peer : ^Node` | Exactly one live Node. A compatible definition alone cannot satisfy it. |
| `Peer -> ^Node` | At least one live destination. Every destination must satisfy Node. |

```ebnf
link      = id ( "->" | "<->" ) destination NL
external  = source "." id ( ":" scalar | ":" type | arrow destination ) NL
          | destination "<-" source "." id NL
source    = type | "@" name
arrow     = "->" | "<->"
destination = type | "@" name | name
```

### 5.3 Contribute facts

`^Node.Peer -> ^Node` contributes a type requirement. `@a.Peer -> @b` and `@b <- @a.Peer` contribute the same fact. `@a.Peer <-> @b` contributes both directed facts under the same key. Symmetry needs an identifiable source. A self-link need only be recorded once.

A repeated identical link adds no destination. Different IDs conflict for a single live field. Forward and circular links are possible because participants have identities before their links are followed. An instance can supply an extra arrow fact without declaring it for every instance of that type. Unknown ordinary fields are errors.

## 6. Functions and local scope

```ebnf
functionBody = { input | local } result { input | local }
input        = [ ";" ] id ":" ( type | "_" ) NL | "+" id ":" ( type | "_" ) NL
local        = id ":" value | ordered
result       = "->" ( expr NL | NL conditional )
value        = expr NL | NL ( conditional | block )
block        = { local } result
conditional  = "if" ":" value "then" ":" value "else" ":" value
```

### 6.1 Signature

A function returns one value. `:: F -> ^T` constrains it to T. `:: F -> + ^T` returns an ordered collection of T, and `+ items : ^T` accepts one as an input. `+ _` leaves the item type open while requiring an ordered collection. Both `:: F -> _` and `:: F ->` leave the result type open. The linker propagates constraints from operators, inputs, uses, fields and results. An unconstrained value can keep its runtime type.

A typed or open input consumes one positional argument in declaration order. `x : _` leaves its type open. `; x : _` requires a live identity. `; x : ^T` additionally requires the declared type or current membership. A primitive cannot satisfy a live input.

### 6.2 Evaluation

```strix
:: Distance -> ^Integer
    x : ^Integer
    y : ^Integer

    difference : x - y
    ->
        if : difference < 0
        then : -difference
        else : difference
```

`Distance 2 5` returns 3. Evaluate ordinary call arguments from left to right before entering the function. The result arrow is unique within its block. A missing result leaves an incomplete function. Two result arrows at the same level are an error.

Names in a block are collected before local expressions are resolved. A local can refer to a later local and is evaluated at most once per call when demanded. A demanded cycle fails. Duplicate names within a block are invalid. Nested blocks see outer bindings. Their locals do not escape. Parameters belong at the function level.

### 6.3 Branches

A line ending at the result arrow introduces an ordered `if`, `then`, `else` triple. The condition must be Boolean. Evaluate only the selected arm. A clause may contain a nested conditional or local block ending at its own return arrow. Both arms contribute static dependencies and type constraints. Recursive calls are allowed within the evaluation limits in section 15.

## 7. Expressions and operators

### 7.1 Precedence grammar

```ebnf
expr       = conjunction { "or" conjunction }
conjunction = comparison { "and" comparison }
comparison = sum { test sum }
test       = "==" | "!=" | "<" | "<=" | ">" | ">="
sum        = product { ( "+" | "-" ) product }
product    = unary { ( "*" | "/" | "%" ) unary }
unary      = ( "-" | "not" ) unary | application
application = ( call | argument ) { resultQuery }
resultQuery = "?count" | "?id" | "?type" | "?concept" | "?has" id
            | "?owner" | "?key" | "?value"
call        = ( name | library "." name ) argument { argument }
argument   = integer | boolean | string | ( address | name ) [ position ] | "#" argument
           | type | candidate | parentRead | ( "(" expr ")" | constructor ) [ position ]
constructor = "+" "(" [ expr { "|" expr } ] ")"
position   = "." ( integer [ ".." integer ] | "(" expr [ ".." expr ] ")" )
             { "." id | position }
candidate  = "_" { "." ( id | "^" ) }
parentRead = "^" "." ( id | "^" ) { "." ( id | "^" ) }
```

Read the repetitions left to right. At one precedence level, binary operators associate to the left. A call takes consecutive operands up to a result question, binary operator or closing parenthesis. A separated negative integer such as `F -3` supplies a signed argument. `F (-3)` also works. Leave a space after the minus for subtraction, as in `F x - 3`. Use `F (G x) y` for a nested call and `F (x + y)` for a compound argument.

In a function, `+(card.HP ?owner | card.HP ?key | card.HP ?value)` constructs an ordered value from the holder, field name and contents. Each result question applies to the preceding expression at this precedence level. See [section 11](#11-questions-and-result-types) for the answers and the additional questions available on a complete request.

A constructor evaluates each entry once and preserves it as a single item. `+()` is empty. `+(a | b)` stores two items. `a + +(b)` appends one group when `b` is a collection. A space before `+(` lets a call take a constructor as an argument, as in `F +(1 | 2)`. Write `F x + (y)` for addition after a call. Constructed collections allow 100,000 positions counting nested contents and 64 levels of nesting.

### 7.2 Value rules, strongest binding first

| Operator | Required inputs and result |
| --- | --- |
| `( )` and application | Parentheses delimit one expression. A call checks arity and positional input types and produces the function result. |
| `-` · `not` | Unary negation on an integer or logical negation on a Boolean. |
| `* / %` | Integer multiplication, division toward zero and remainder with the dividend’s sign. Zero divisor and out-of-range results fail. |
| `+` | Add two integers, concatenate two strings or extend an ordered left operand. An ordered right operand contributes its outer entries. A scalar contributes one entry. Overflow fails. |
| `-` | Integer subtraction. Overflow fails. |
| `== !=` · `< <= > >=` | Compare scalar values for equality or inequality. Ordering requires integers. Identity comparison does not traverse fields. |
| `and` · `or` | Boolean conjunction binds before disjunction. Skip the right operand of a false conjunction or a true disjunction. |

### 7.3 Positions and counts

For a named sequence, `items.-1` and `@items.-1` select the same value. Positive positions count from the start and negative positions count from the end. `@items.1` selects the first item and `@items.-1` the last. A negative position `i` resolves to `#items + i + 1`. Use parentheses for computed positions such as `@items.(-n)`. A field can follow a selected identity, as in `@party.-1.Life`. A single position of zero or outside the collection fails. A name after the minus sign still addresses metadata, as in `@Bea.-CurrentLife`.

`@items.(i .. j)` selects an inclusive range. `@items.1..3` is the compact form for fixed endpoints. A range keeps the source kind, including a one-item range. Resolve negative endpoints before choosing direction. `@items.(-1 .. 1)` reads from last to first. The empty prefix `1 .. 0` returns an empty collection or empty string. This lets `@items.(1 .. -2)` drop the final entry even on a one-item input. Standalone integer ranges retain their ordinary descending behavior.

`#items` counts entries including repeats. `#text` counts Unicode code points, so `@text.2` returns the second code point as a string. A combining mark occupies its own position. `#@Bea.Hits` reads an addressed value before counting. Group a call as `#(F x)`. The existing `?count` projection and `S.string.length` use the same units. A hash beginning a source line still introduces a comment.

At the prompt or in an output statement, `#^Player`, `#(1 .. 6)` and `#(hits >> _ > 1)` count the corresponding requests. [The positions example](../tests/fixtures/annotations/positions.strix) implements last-item access and a recursive total in Strix.

### 7.4 Context resolves a bare word

A local or parameter names its bound value. In subject scope, an otherwise unqualified operand reads a field. A word with arguments can call a function. A bare word can designate an atom where an Atom is expected. In a predicate, `^T` asks whether the current subject satisfies T. An unresolved call introduces a dependency. At function scope a binding with a type on the right declares an input. A qualified standard call such as `^Strix.string.trim text` computes a value. The mutation delimiter `=` is outside this grammar.

## 8. Universe contracts

### 8.1 Native definitions

Every World has three default rule roles. These declarations describe the vocabulary supplied by the interpreter. A World uses them by deriving a rule from the corresponding role.

```strix
:: Filter _
    is : ^Selector
    where : ^Predicate

:: Action _
    target : ^Selector
    change : ^Mutation

:: Invariant _
    is : ^Selector
    where : ^Predicate
```

A Universe can add roles or replace a default with a valid contract of the same name. An omitted default is supplied automatically. Universe declarations can include data and functions. Instance requests and World subject bindings belong in the World.

An Invariant requires its predicate to hold for every subject admitted by its selector. A replacement contract for Invariant must retain a selector and predicate. The implementation evaluates guarantees against the complete opening and each proposed state, including subjects that observe changes to other individuals. A failed check prevents publication. See [diagnostics and guarantees](diagnostics.md).

### 8.2 What gives a clause meaning

A role must have exactly one unsupplied scalar field of type `^Selector` and exactly one of `^Predicate` or `^Mutation`. The selector establishes the subject. The other clause establishes membership or a proposed update. A missing, duplicated or incompatible clause type fails linking. A table cannot fill a clause.

For example, a Universe can declare the following additional role.

```strix
:: Match _
    over : ^Selector
    test : ^Predicate
```

A World deriving a rule from `^Match` uses `over` and `test`. The clause types give them the roles of `is` and `where`. These spellings are local to the contract. The compact filter form in section 9 expands using the default spellings.

### 8.3 Optional policy functions

| Contract | Function signature and arguments |
| --- | --- |
| Membership result | Two Booleans to Boolean. Pass true for an admitted source. Evaluate the predicate only if the second input is demanded. |
| Update permission | One Boolean to Boolean. The policy can veto a target after admission. |
| Numeric settlement | Two integers to integer. Receive the current value and proposal. Return the value to publish. |

A policy field supplies a direct function reference. Its signature determines its role. Duplicate policies for the same responsibility are ambiguous. The supplied Strata Universe adds `Exclusion` with `from`, `unless` and `keeps`, and `Loss` and `Gain` with `settle`. These names depend on loading that Universe.

### 8.4 Ordered membership

The native Universe supplies the shape `CollectionPolicy`. A Universe can opt into automatic collections with one complete declaration derived from this shape. Its five fields are Atoms naming types and fields in a World. For example, [Strata](../universes/strata.strix) declares the following policy.

```strix
:: Zones ^CollectionPolicy
    base : Zone
    shared : SharedZone
    owned : OwnedZone
    opening : Opening
    location : Location
```

The base and two family names must be distinct. Each family applies when its type derives from the base. After realization, a live opening request in the shared family opens one ordered collection. An optional `Opening` reference selects its initial population once. A host can attach a collection to an owner. A member can follow `Location` to its collection. The owner can follow the owned collection's type name to its live identity.

The compiler supplies the relationship types. Forward reads, reverse questions, projected checks and recorded movements use the same links. A rejected transfer leaves both collections unchanged. A stored field takes precedence over a supplied relationship. The [policy tests](../tests/integration/strata/collections.cpp) use `Container` as the reverse key and `Initial` as the opening field.

Without a policy, declaring types called `Zone` and `SharedZone` confers no automatic behavior. Ordinary ordered values, indexing and iteration work independently of this contract.

## 9. Membership and decisions

### 9.1 Selection

```ebnf
selectors   = type { "|" type }
sourceLine  = "is" ":" selectors NL
testLine    = "where" ":" expr NL
otherwise   = "else" ":" id NL
ordered     = testLine [ { otherwise testLine } otherwise ]
outcome     = id ":" ( expr | "else" ) NL
peers       = outcome outcome { outcome }
```

A native Filter has a source line and either ordered tests or peer outcomes. The selector must pass before the predicate is demanded. Alternatives must resolve to the same subject model. Any passing alternative admits the subject once. A filter can refine another filter. Each requirement tests the same individual. A cycle of prerequisites cannot establish membership.

A compact declaration starts with one selector. Omitting the predicate means `true`. Otherwise the next word must be `and`. A top-level `or` is rejected. Group alternatives inside the predicate so that the source remains a prerequisite.

```strix
:: Small ? ^Item and _.Size < 5
```

The declaration above has the same selection behavior as this expanded form under the native contract. Use one spelling per name.

```strix
:: Small ^Filter
    is : ^Item
    where : Size < 5
```

### 9.2 One decision, several names

**Peers.** In place of `where`, supply two or more named outcomes. For every admitted subject exactly one outcome must hold. Order has no effect. At most one may use `else` as its value. It matches only when all explicit tests fail. Multiple matches or uncovered subjects violate the rule. Simple integer partitions can be checked statically. Unproven coverage is checked on the relevant live or proposed state.

```strix
:: Sign ^Filter
    is : ^Quantity
    Negative : Value < 0
    Zero : Value == 0
    Positive : Value > 0
```

For a Quantity named q, `@q.Sign` yields the selected declaration. A stored field of the same name takes precedence. Select `^Negative`, `^Zero` or `^Positive`. The group name denotes the decision. `:: _ ^Filter` exposes the outcomes without introducing a property name.

**Ordered cases.** After a `where` test, `else : Next` names the next case. Follow with another `where` to test it. End a chain with an unconditional `else` name. The first passing case wins.

## 10. Actions and state changes

**One invocation of an action proposes one transition of the World.** A
mutation describes the proposed value of one field. The action is the unit
of admission, preview, validation and commitment. One proposal contains
one or more mutations.

An ordinary function supplies a value to its caller. An action supplies its
result to the interpreter through a Universe contract (section 8). This
distinction lets the interpreter examine the consequences before deciding
whether they can become facts. See [Functions and actions](functions.md#functions-and-actions)
for a worked example.

### 10.1 Native action form

```ebnf
targetLine = "target" ":" selectors NL
actionArg  = id ":" primitive NL | ";" id ":" type NL
primitive  = "^Integer" | "^Boolean" | "^String" | "^Atom"
changeLine = "change" ":" ( mutationRow | NL mutationRow { mutationRow } )
mutationRow = mutation { "|" mutation } NL
mutation   = fieldRef "=" expr | fieldRef ( "+" | "-" ) product
fieldRef   = id | "target" "." id
```

An Action supplies one target clause and one change clause containing at least one mutation. Further fields declare typed arguments. The implicit target is first, followed by the explicit arguments in declaration order. A second live participant can supply an input. It does not become a second destination.

```strix
:: Add ^Action
    target : ^Quantity
    amount : ^Integer
    change : Value + amount
```

**Destination.** A native mutation writes one direct, stored field of the target. Integer fields allow assignment or a relative adjustment. Boolean fields and single live links allow assignment only. The replacement identity must satisfy the field requirement. Addressed reads, parent fields, another subject’s fields, multi-destination links and derived properties cannot serve as the destination.

**Grouping.** For an adjustment, the outermost operator must be `+` or `-` and the left operand must be the field itself. Write `Value + (x + y)`. In `Value + x + y` the outer left operand is already a sum. An assignment can instead use `Value = Value + x + y`.

### 10.2 Transition rule

1. Resolve the target and the arguments. Check the selector and any permission policy. Refuse an ineligible operation before evaluating its proposal.
2. Evaluate all mutations against the established state. Check each result against its destination. Apply any numeric settlement policy to each pair of current and proposed integers.
3. Substitute all candidate values in one projected state. Check affected decision coverage, required relationships and World invariants against that projection, including applicable dependencies on other identities.
4. Publish all validated changes together. A failure in any row or check leaves the World unchanged. A preview evaluates a proposal without publishing it.

An action selection establishes that a subject qualifies as a target. It does not classify the subject as an instance of the action, guarantee the supplied arguments or reserve a future successful transition.

### 10.3 One transition with several mutations

Write each mutation on its own line under one empty `change :` binding, or
separate peers inline with `|`. A pipe inside a quoted string or parentheses
stays in its expression. Declaration order determines how the rows are shown.
Every expression, including every helper call, sees the same established
state. Each destination must be distinct. Discovery rejects both `X = 1 | X + 1`
and `X = 1 | target.X + 1` because both rows address the same field.

In `Receive`, `target : ^Shelf` selects the shelf to update. Its fields
are already in scope. The shipment supplies a second live input.

```strix
:: Shelf _
    Count : ^Integer
    Weight : ^Integer
    Receipts : ^Integer

:: Shipment _
    Units : ^Integer
    Weight : ^Integer

:: Receive ^Action
    target : ^Shelf
    ; delivery : ^Shipment

    change :
        Count + delivery.Units
        Weight + delivery.Weight
        Receipts + 1
```

Discovery can identify all three destinations and the reads of
`delivery.Units` and `delivery.Weight` before a shipment arrives.
The new quantity, weight and receipt count take effect together. The
[rotation fixture](../tests/fixtures/actions/rotation.strix) illustrates
the same rule when one proposed write reads another destination.

```strix
:: TurnRight ^Action
    target : ^CanTurn

    change :
        FacingX = FacingY
        FacingY = -FacingX
        Turns + 1
```

Starting from `(0, 1)`, the second row reads the established `FacingX` of
0. The proposed facing is `(1, 0)`. No intermediate facing such as `(1, 1)`
is ever presented for validation. A second invocation would read the new
facing after the first succeeds. This is why repeated calls with `>>`
(section 14.3) have different semantics from several mutations in one call.

Run the [rotation example](../tests/fixtures/actions/rotation.strix) to try both
forms. The inline equivalent of the right turn is
`change : FacingX = FacingY | FacingY = -FacingX | Turns + 1`.

## 11. Questions and result types

### 11.1 Request grammar

```ebnf
request    = [ "@" ] ( pipeline | "(" pipeline ")" )
pipeline   = start { ">>" expr } [ suffix ]
start      = path | type | range | call | "?" [ question ]
question   = name | type | expr | relation
suffix     = "?id" | "?type" | "?concept" | "?exists" | "?has" id
           | "?owner" | "?key" | "?value" | "?count"
           | "?lowest" id | "?random"
```

An outer `@` captures the answer to a request. At the start of a range, `@` instead addresses the first bound. Use `@(` and `)` to capture a compound selection. A bare path can supply a binding. At the prompt, use `@path` to inspect it. A leading question mark is a separate token. A suffix attaches its question mark to the result word. A pipeline takes at most one outer suffix, at the end. Within a function expression, [section 7.1](#71-precedence-grammar) allows a subset of these questions. For example, `card.HP ?type` works there while `?exists` requires a request.

**Source.** `?` enumerates the live population. `? Name` and `? ^Name` select the named source. With no suffix or refinement the prompt prints full records for the first form and a compact list for the second. An action name selects its eligible subjects. A free predicate starts from all live individuals. If it has no candidate read or membership test, it yields one Boolean, even in an empty World. A single symbol following `?` is interpreted as a selector except for Boolean literals.

**Refinement.** `>>` keeps items for which the expression is true, preserving their order. `_` is the current item. A typed source supplies a known field model. A free question can encounter different models. Sections 12 and 15 describe relationship answers and failure behavior.

### 11.2 Result suffixes

| Suffix | Applicable input and answer |
| --- | --- |
| `?id` | Identity-bearing scalar. Return the live ID or definition reference. |
| `?type` · `?concept` | Scalar. Return its type as a concept reference. |
| `?has field` | Subject. Test for a field, including a declared field on a definition without a supplied value. |
| `?exists` | Path. Test whether it resolves. Zero and false exist. A valid population or number sequence exists even when empty. |
| `?owner` · `?key` | Field path. Return the holder or the final field name as an atom. |
| `?value` | Materialize the current answer. |
| `?count` | Return the number of members, ordered items, Unicode code points, numbers or fact rows. |
| `?lowest field` | Nonempty population. Select the first minimum in iteration order. Each compared value must be an integer. |
| `?random` | Nonempty population or number sequence. Select one item on submission. An empty choice fails. |

### 11.3 Paths, locations and answers

A **path** says how to reach a subject. Resolving a field path in a given state identifies a **location** by its holder and final key. Reading the location supplies its **value**, which can itself be an identity. A computed number can have a type without having a field location.

For example, `c1.Owner ?owner` gives the Guard, `c1.Owner ?key` gives the Atom `Owner` and `c1.Owner ?value` gives North. Following the relationship one step further changes the holder. `c1.Owner.Life ?owner` gives North. A tool or function that needs the holder must retain the resolved location until it has answered that question. North's identity alone cannot tell us which card led to that player.

Use these cases to test equivalence in the [tutorial](../examples/tutorial) opening. Compare the kind of answer and what survives a change as well as the printed text. The [declaration, derivation and query examples](subjects.md#from-a-declaration-to-an-answer) extend the comparison to functions, collections and proposed changes.

| Question | Answer | What else expresses it? |
| --- | --- | --- |
| `c1 ?id` | The live ID `c1` | `c1` already supplies the individual here. `?id` additionally requires identity-bearing contents. |
| `c1 ?type` | `^Guard` | `c1 ?concept` is equivalent. `c1.^` follows lineage to `@Guard`. On the definition itself, `Guard.^` gives `@Card`. |
| `c1 ?has HP` | `true` | `c1.HP ?exists` also succeeds here. `Card ?has HP` is true while `Card.HP ?exists` is false. The definition requires HP and supplies no number. |
| `c1.HP ?owner` | The live ID `c1` | A direct fact row carries the holder in its first position. `c1.Owner` follows the game's ownership relationship to North. |
| `c1.HP ?key` | The Atom `HP` | A direct fact row carries the same key in its second position. A longer relationship row can carry an entire path. |
| `c1.HP ?value` | `4` | `fixed : @c1.HP` and `saved : c1.HP ?value` both retain 4. If HP falls to 3, `health : c1.HP` bound at the same time now reads 3. |
| `c1.HP ?type` | `^Integer` | `c1.HP ?concept` is equivalent. `? ^Card.HP -> _` asks for the declared requirement and works even without a live card. |
| `c1.HP ?id` | Invalid operand | The integer has no subject ID. Use the holder and key to identify the field. On `c1.Owner`, both `?id` and `?value` supply North. |

An ordinary name following a dot participates in [path resolution](#51-resolve-a-path). There are no implicit fields named `id`, `type`, `owner`, `key` or `value`. If an author gives `sample` an integer field `id : 42`, `sample.id` reads 42 and `sample ?id` returns the identity of sample. Section 16 leaves the spelling of these questions open.

## 12. Relationship questions

### 12.1 A fact with open positions

```ebnf
relation   = left ( "->" | "<->" ) endpoint | endpoint "<-" left
left       = ( "@" name | type | "_" ) "." ( name | "_" )
endpoint   = address | type | integer | boolean | string | id | "_"
```

Prefix a relationship with `?` to ask about it. A compatible addressed contribution without that prefix can change the World. The source, relationship and destination can be fixed or left open. A fixed path can traverse several successive links. The reverse spelling swaps the endpoints. A symmetric question requires the reverse fact under the same relationship.

### 12.2 Determine the result shape

| Open positions | Example | Result |
| --- | --- | --- |
| None | `? @a.Peer -> @b` | Boolean. True if a matching fact exists. |
| Destination | `? @a.Peer -> _` | Distinct live destinations, or a scalar when the only result is a single non-live value. |
| Source | `? _.Peer -> @b` | Distinct live sources. A result involving non-live sources can require fact rows. |
| Relationship | `? @a._ -> @b` | Fact rows retaining the relationship name. |
| Both endpoints | `? _.Peer -> _` | Fact rows retaining both participants. |
| Type requirement | `? ^Node.Peer -> _` | The declared destination type when the requirement resolves to one type. |

If the relationship itself is open or both ends are open, always return rows. Otherwise, with one open end, deduplicate live IDs in encounter order. When the open end contains non-live values, only a single destination on a fixed source can collapse to a scalar. Other mixed results remain rows. No matches for one open endpoint yield an empty population.

### 12.3 Scope of evidence

A concrete link can exist without a corresponding type requirement. A requirement on a classification applies only to its members and refinements. It cannot be inferred for every instance of the underlying model from one observation.

A relationship question can expose derived facts. For an action `A`, `@A.target` reads the declared selector. `? @A.target -> _` enumerates eligible targets.

Opening the key on a live subject exposes scalar fields as well as links. In the tutorial opening, `? @c1.HP -> _` returns 4. The question `? @c1._ -> 4` returns a row with source `c1`, key `HP` and value 4. If two fields supply 4, the open-key question must preserve both rows. Matching a value alone cannot identify a unique field.

## 13. Bindings, identity and capture

### 13.1 Binding time

A World binding names a request. Before the first declaration of a source file, `name : request` contributes an opening binding. The interpreter evaluates these in order after the declared instances open. The name must be an identifier, distinct from primitive names, Boolean literals and existing nonlocal subjects. File-level duplicates fail. An interactive binding may replace an earlier local binding after the new request succeeds.

The binding stores either a way to find an answer or the answer itself. The form of the request determines which. An outer `@` captures a value. Inside a predicate `@x` identifies an operand and need not freeze the enclosing selection.

| Form | What a later read observes |
| --- | --- |
| `x : a` | The resolved subject. Rebinding a name used during lookup leaves x attached to the original root. |
| `v : x.Value` | The field at read time. Binding the path preserves access to its location. |
| `n : @v` | The scalar obtained at binding time. Later writes to the field leave n unchanged. |
| `readLife : @OwnerLife` | A function reference from the tutorial. A later `readLife c1` follows the owner and reads the current Life. |
| `snapshot : readLife c1` | The integer calculated now. Reading snapshot again retains that result. |
| `s : ^Item` | The members that currently qualify. A named open relationship question can also keep a changing population. |
| `t : @s` | The membership list captured at binding time. The individual records remain live. |
| `m : s ?lowest Size` | The identity with the lowest Size on each read. Capturing `@m` fixes the chosen identity. |
| `k : s ?count` | The integer count when requested. Repeat the request for a new count. |
| `p : s ?random` | One choice. Later reads of p do not draw again. A failed rebinding preserves its earlier answer. |

### 13.2 Aliasing is observable

Suppose a and b have a Value field. These are four requests in order.

```text
x : a
v : x.Value
n : @v
x : b
```

`v ?owner` still identifies a. A later write to a.Value is visible through v. The saved number n stays fixed. Two equal numbers alone cannot establish that their paths designate the same field. Compare holders and keys when field identity matters.

## 14. Ranges, openings and iteration

```ebnf
range       = bound ".." bound [ "step" bound ]
bound       = integer | address
pattern     = { literal } placeholder { literal | placeholder }
placeholder = "{" id [ ":A" ] "}"
```

### 14.1 Integer sequences

Read first, last and optional step as integers. The default step is 1 for ascending or equal endpoints and −1 for descending endpoints. Reject zero or a step pointing away from a different endpoint. Starting with the first value, emit successive terms until the next would pass the last. Equal endpoints yield one value. Thus `6 .. 1 step -2` gives 6, 4, 2.

A request may read an integer bound from a resolvable path. An opening must resolve an addressed bound from a definition field before live instances exist. A sequence is limited to 100,000 values. A bound number sequence is materialized. The sequence `1 .. 6 >> _ % 2 == 0` yields 2, 4, 6.

### 14.2 Repeated realization

```strix
:: Point _
    X : ^Integer
    Y : ^Integer

; {X:A}{Y} ^Point
    X : 1 .. 2
    Y : 1 .. 2
```

Range-valued fields in one opening form a Cartesian product. The first range varies fastest. Expansion above produces A1, B1, A2, B2 in that order. An expanded opening may contain at most 100,000 requests. If more than one instance results, require an automatic ID or a pattern.

Literal portions of a pattern are copied. `{X}` substitutes the decimal field value. `{X:A}` maps 1 through 26 to A through Z. The substituted field must supply an integer. Reject unclosed substitutions, unsupported formats, invalid final names and duplicate generated IDs.

### 14.3 Final action in an interactive request

A prompt pipeline may end in an invocation. Over live IDs, each member supplies the target. Over numbers, `_` supplies the current number to an argument, as in `1 .. 3 >> Add a _`. No result suffix or outer capture may follow or enclose an action.

Select the input list once. Process it in order on a staged World. Each step sees earlier changes. Publish the batch only when every step succeeds and application was requested. An empty list makes no changes. Ordinary value bindings and function expressions cannot perform this operation.

## 15. Failure and conformance

A [diagnostic](diagnostics.md) identifies an Invalid operation, Unknown result or Conflict. Keep its type, source, governing layer, detection phase, message address and evidence together. A diagnostic is available for inspection outside the World.

### 15.1 Distinguish the outcomes

| Condition | Required or observed behavior |
| --- | --- |
| Malformed source | Reject a malformed header, invalid field declaration, duplicate definition or cyclic declared ancestry. |
| Missing dependency | Record an unresolved requirement where discovery permits it. Independent declarations can remain usable. A pending opening reserves its ID and stays outside the live population. |
| Insufficient evidence | A required field inferred from a use constrains what is needed. The use supplies neither a concrete value nor universal proof of a relationship. |
| Missing path | A direct read can fail. `?exists` can return false. A closed link query with no matching fact yields false. An open endpoint can yield an empty population. |
| Missing candidate field | In a heterogeneous search an unmet read can discard that candidate immediately. A known typed source can instead reject an invalid field during linking. |
| Invalid proposed state | Refuse the update. Preserve the previously published state. An unavailable operation differs from a successful no-op. |

### 15.2 Independent conformance case

Start each row with a fresh opening of this complete native file.

```strix
:: Counter _
    N : ^Integer

; c ^Counter
    N : 1

:: Positive ? ^Counter and _.N > 0

:: Dec ^Action
    target : ^Positive
    change : N - 1
```

| Probe | Expected observation |
| --- | --- |
| `? ^Positive ?count` | 1. The identity is c. |
| `Dec c` then `? ^Positive ?count` | 0. The instance still exists and `@c.N` yields 0. |
| `Dec c` twice | The second operation is refused. N remains 0. |
| `v : c.N` and `n : @v` before `Dec c` | Afterwards `@v` is 0 and `@n` is 1. |
| Replace the header of Positive with `:: Positive ? _.N > 0` | Reject the declaration for lack of an initial selector. The free question `? _.N > 0` remains valid. |

Current interpreter limits include 256 tokens per expression, 64 nested expression blocks, a depth bound of 256 and an evaluation budget of 100,000 nodes. These are implementation limits.

## 16. Scope and open decisions

This section is informative. The alternatives below are design questions. They add no syntax to this draft.

### 16.1 Where a design decision is still needed

| Issue | Current behavior | Decision still open |
| --- | --- | --- |
| Missing facts | In a mixed population, a missing read can end a test before an alternative runs. | Should another disjunct still be allowed to establish a match after an unavailable read? |
| Qualified names | The longest matching identity wins. Relationship syntax can force a final link lookup. | Should adding a qualified ID be able to change the meaning of an existing field path? |
| Identity and equality | Equality compares scalar results. Different paths can return equal values. | Which comparisons, if any, should compare locations, derivations or dependencies directly? |
| Questions about a subject | Section 11 records implemented suffixes. Ordinary dotted names remain available to authors. | Which questions need independent notation once paths, fact rows and typed results are accounted for? How should an author retain a calculation separately from its current answer? |
| Evidence | Hosts can inspect decisions, captured reads and projected differences. | Which evidence should be an ordinary value that a later declaration can consume? |

**Observed case.** Extend section 15 with `:: Other _` and `; o ^Other` on separate lines. At opening, `? ^Other or _.N > 0 ?count` returns 2. Reversing the operands to `? _.N > 0 or ^Other ?count` returns 1. The read of N on o ends its test before the second operand runs.

### 16.2 Settled for this draft

A free question may begin with a candidate comparison. A named compact filter requires a selector. The difference is observable and specified in sections 9 and 11. No selector inference is assumed.

A World can be extended with additional declarations. The interpreter retries pending requests and preserves existing live changes on successful extension. A failed extension leaves the current World intact. Replacing or deleting arbitrary declarations during a run has no general source-language semantics.

The native clauses, expression grammar and request forms are available independently of any example project. The selected Universe owns [implicit collection semantics](#84-ordered-membership) through `CollectionPolicy`. Hosts and libraries supply project loading, terminal shortcuts, application initialization, ordered transfer rules and persistence formats.

### 16.3 Implementation references

The [source map](architecture.md#where-this-lives-today) follows the eight responsibilities in §1.4. Start with the [reader](../src/frontend/read.cpp) and [expression grammar](../src/frontend/expressions/) for syntax, or the [compiler](../src/compiler/compile.cpp) and [values](../src/language/values.cpp) for typing.

The [native contracts](../src/language/native.strix) and [Universe linker](../src/language/universe/) establish roles. A [request](../src/frontend/requests.cpp) can use [live subjects](../src/runtime/subjects/), [relationship traversal](../src/discovery/relations/) and [action matching](../src/discovery/operations/). The [integration tests](../tests/integration/) check that authored questions, previews and execution agree.
