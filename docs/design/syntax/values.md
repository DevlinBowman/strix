# 10. Functions and expressions

[Contents](../README.md) · [Previous · Paths and relationships](paths.md) · [Next · Selection and requests](requests.md)

## 10.1 Signatures, blocks and demand

```ebnf
function    = signature { input | local } result { input | local }
input       = [ ";" | "+" ] id ":" ( type | "_" ) NL
local       = id ":" value | ordered
result      = "->" ( expr NL | NL conditional )
value       = expr NL | NL ( conditional | block )
block       = { local } result
conditional = "if" ":" value "then" ":" value "else" ":" value
```

The signature (8.1) declares the result constraint. `-> ^Integer` requires one integer. `-> + ^Integer` requires an ordered collection of integers. `-> + _` leaves the item type open. An omitted result type or `-> _` permits inference. A result **expression** is still required in the body.

**Parameters.** At function level a binding to `_` or a type declares an input. A qualified standard operation beginning with `^Strix.` is a computation. Each parameter consumes one argument in declaration order. `;` requires a live identity and `+` requires an ordered value. An open type preserves those requirements. A current membership requirement is checked for the supplied individual at the time of the call.

**Locals.** Collect the names of a block before linking its expressions. Forward local references are allowed. Duplicate names in one block fail. Nested blocks see their outer scope. Their own locals do not escape. Parameters are confined to the function's outer level. Each block supplies one result. A second result at that level is invalid. An absent result can leave a declaration incomplete.

**Structure.** An empty result line can introduce the ordered triple `if`, `then`, `else`. An empty clause can introduce a nested triple or a local block ending at its own result. The clauses and result arrows determine the boundaries. Indentation makes the boundaries visible. A missing `then` cannot be repaired by indenting its intended value.

**Evaluation.** Evaluate ordinary arguments from left to right before entering the function. Evaluate a local at most once per invocation when demanded. A demanded dependency cycle fails. The condition must yield a Boolean. Only the chosen arm runs. Both arms still constrain names and types during linking. Recursion creates a fresh call scope.

## 10.2 Expression grammar and association

```ebnf
expr        = disjunction [ "=>" expr ]
disjunction = conjunction { "or" conjunction }
conjunction = comparison { "and" comparison }
comparison  = sum { ( "==" | "!=" | "<" | "<=" | ">" | ">=" ) sum }
sum         = product { ( "+" | "-" ) product }
product     = projected { ( "*" | "/" | "%" ) projected }
projected   = primary { projection }
primary     = ( "not" | "-" ) primary | call | operand
operand     = literal | booleanTest | candidate | parentRead | "#" operand
            | ( address | name | "(" expr ")" | constructor | application ) [ access ]
            | inquiry
booleanTest = type
constructor = "+" "(" [ expr { "|" expr } ] ")"
projection  = "?id" | "?type" | "?concept" | "?has" id | "?count"
            | "?owner" | "?key" | "?value" | evidence [ access ]
```

Read the grammar from the outer operation down to its operands. Each repeated infix level groups from the left. The recursive right side of `=>` groups from the right and has the weakest binding. Thus `move => Wins @X or Wins @O` evaluates the entire disjunction in the proposed successor. Writing `(move => Wins @X) or Wins @O` returns to the original state before evaluating the second alternative.

In predicate scope a `booleanTest` such as `^Playing` tests current membership. A candidate read is distinct from a relationship hole (9.3). Calls and names overlap syntactically. Apply the resolution and argument rules in 10.3. Application, inquiry and evidence are defined in 12.2. A request-level pipeline, assignment or execution command cannot be inserted as an ordinary infix expression.

| Operator group | Operand contract and result |
| --- | --- |
| `not`, unary `-`, `#` | Invert a Boolean, negate an integer or count entries or code points. `#` takes one operand. Group the result of a call before counting it. |
| `*`, `/`, `%` | Integer product, quotient truncated toward zero, remainder with the dividend's sign. Zero divisors and overflow fail. |
| `+`, `-` | Checked integer sum or difference. Plus also combines two strings or extends an ordered left operand (10.4). |
| `==`, `!=`, `<`, `<=`, `>`, `>=` | Compare resolved scalar values. Ordering requires integers. Equality of identities does not compare all their fields. |
| `and`, `or` | Boolean operations. Skip the right operand of a false conjunction or a true disjunction. |
| `=>` | Evaluate the right side under the successful proposal described by the left. Publish no writes. |

In `xs == os + 1 and player == @O`, first group `os + 1`. The comparisons yield two Boolean terms. Their conjunction checks the count difference and player together. Chaining order comparisons would compare the first Boolean result with the next integer. Write two comparisons joined by `and`.

## 10.3 Application boundaries and suffixes

```ebnf
call       = callee { argument }
callee     = name | library "." name | callablePath
callablePath = ( name | address ) [ access ]
library    = "S" | "^Strix"
argument   = operand | "not" primary
```

A direct function name can denote a zero-input call. A resolved local, parameter, address or indexed operand can supply a callable reference when followed by arguments. The callable must designate a function. Grouping an arbitrary expression does not by itself turn the following values into a call. A bare name in subject scope can read the subject's field. A known input or local takes precedence there.

**Argument boundary.** Consume successive argument operands up to a binary operator, question suffix, separator, closing delimiter or end. A nested call that takes arguments needs grouping. The parser need not know an authored function's eventual arity to group its operands. Check arity against the resulting argument list.

| Expression | Grouping and consequence |
| --- | --- |
| `Count @X + 1` | Add one to the integer returned by Count. |
| `S.math.max (Count @X) (Count @O)` | Each grouped call supplies one integer argument. |
| `Count @X - 1` | Subtract one from the result. |
| `Count @X -1` | The separated sign attached to a digit begins another argument. Count takes one, so this call fails. |
| `S.collection.first +(@A1 \| @B2)` | The attached opening parenthesis makes the ordered constructor a single argument. |
| `(Count @X) ?type` | Complete the call before projecting its result type. |
| `Count (@B2.Mark ?value)` | Project the field value before passing it to Count. |

The special argument starts `-3` and `+(` require separation from the preceding operand and adjacency to the digit or opening parenthesis. Once a registered standard operation has consumed its declared arity, the parser stops treating these prefixes as extra arguments. Use grouping when a negative number or a sum could otherwise change the call boundary.

**Postfix order.** Complete the primary, including its path positions and any unary operation, before consuming expression projections. A question on an argument belongs inside its parentheses. Multiple expression projections must each accept the previous result. To index an ordinary projected result, group it first. The four evidence projections permit an immediate positional step. Outer request questions follow a separate rule (11.3).

## 10.4 Composition of ordered values

The position of `+` selects one of three constructions. In a member prefix it makes the binding ordered. Before a parenthesized list it constructs a value. Between expressions it combines the resolved operands. The separator `|` belongs to the nearest form admitting entries. It is never Boolean disjunction.

Given `moves : +(@A1 | @B1)`, the following results distinguish extension from construction.

| Expression | Outer count | Contents |
| --- | --- | --- |
| `+()` | 0 | No entries |
| `moves + @A2` | 3 | A1, B1, A2 |
| `moves + moves` | 4 | A1, B1, A1, B1 |
| `moves + +(moves)` | 3 | A1, B1, then one ordered pair |
| `+(moves \| moves)` | 2 | Two ordered pairs |
| `+(moves \| moves).2.-1` | Inapplicable | B1, one identity reached through the second pair |

An ordered right operand to binary `+` contributes its outer entries. A scalar contributes one entry. Each constructor operand contributes exactly one entry regardless of its depth. Preserve order and duplicates. Neither operation changes the input. A constructed value is limited to 100,000 positions including nested entries and 64 nesting levels.

A string plus a string produces concatenated text. Integer plus integer produces a sum. There is no implicit conversion between these cases. Position, range, count and iteration consume the resulting value according to its kind.
