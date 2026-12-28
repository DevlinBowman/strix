# A linker decision written in Strix

When a Universe attaches a function to a role, the interpreter runs
[`Strata.PolicyRole`](../src/language/universe/policies.strix) to decide what
the function can do. This runs before the World exists. For a change, one
Boolean input and a Boolean result describe a guard. Two Integer inputs
and an Integer result describe a settlement policy. A membership policy
takes two Booleans and returns a Boolean.

The [loader](../src/compiler/universe/policies.cpp) compiles that source once.
It runs the linked classifier with the same interpreter used for World functions.
The [linker](../src/compiler/universe/link.cpp)
supplies a Boolean indicating whether the role changes state and a reference
to the attached function. Strix asks for the [contract rows](../src/interpreter/relations/contracts.cpp)
of both the candidate and the classifier itself.

```strix
contract : policy ?type
signature : ? @contract._ -> _
own : ? ^Strata.PolicyRole._ -> _
```

The rule checks that the final key in the candidate's signature is the
same result key it finds in its own signature. Three Integer fields on a
record would otherwise look like two inputs and a result. The rule returns
`Guard`, `Result` or `Incompatible`. The linker binds the chosen slot and
reports duplicate or incompatible bindings at their original source lines.

The [compiler test](../tests/integration/bootstrap/linked.cpp) links
`strix_compiler` without the World runtime. It classifies a function that would divide by zero
if called, rejects the three-field record and calls a function discovered
in the standard library. The [matcher](../src/interpreter/relations/match.cpp)
can follow a known declaration before a World exists. An open source that
needs the whole World gives `Indeterminate` in that context.

## Replay it

From the repository root, run the [inventory session](../tests/integration/bootstrap/session.txt).

```sh
./build/strix tests/fixtures/inventory < tests/integration/bootstrap/session.txt
```

The first three lines load ordinary Strix declarations. Loading the classifier
in the World lets you call it directly. The interpreter's own copy is embedded
at build time and has independent names. A World cannot replace it.

To try the same steps interactively, run `./build/strix tests/fixtures/inventory`
and enter the following lines.

```strix
:load src/language/universe/policies.strix
:load tests/integration/bootstrap/fields.strix
:load tests/integration/bootstrap/roles.strix
S.print (SelectorSlots @Adjustment)
S.print (SubjectsOf @Take)
S.print (ContractOf @Adjustment.next)
S.print (Strata.PolicyRole true @Adjustment.next)
S.print (SettleProposal @Take 2 (-3))
S.print @pen.Count
```

`SelectorSlots` finds the key `subject`. The Take rule requires `^Stocked`.
The function attached to `next` takes two Integers and returns an Integer,
so the classifier answers `Result`. Its policy settles the proposal at 0.
The pen still has 2 units. No operation was performed.

## What crosses the boundary

An open field question gives rows containing the source, key and typed
contents. A selected contract gives the corresponding requirements.
For functions the input rows keep declaration order and the final key
is the Atom `->`. An output statement has inputs only.

| Question in the inventory | What another declaration can use |
| --- | --- |
| `? @pen._ -> 2` | The row containing the individual `pen`, the key `Count` and the Integer 2 |
| `? ^Adjustment._ -> ^Selector` | The selector field `subject` |
| `? @Adjustment.next -> _` | The callable function `@Nonnegative` assigned to `next` |
| `? ^Adjustment.next -> _` | The selected contract `^Nonnegative`, usable for inspection |
| `? ^S.math.max._ -> _` | Two Integer inputs and an Integer result from the standard registry |

An open source in `? _._ -> _` includes supplied role bindings and standard
library modules alongside World data. A population question still ranges
over live individuals. To start with a module and find usable functions,
try these lines after loading the readers.

```strix
candidates : SettlementPolicies (Column (EntriesOf @Strix.math) 3)
S.print candidates
S.print (candidates.1 4 (-3))
```

The matching signatures belong to `max`, `min` and `round`. Calling the
first reference gives 4. Matching a signature does not attach the function
to a role or establish that its behavior is appropriate for that role.

The [field readers](../tests/integration/bootstrap/fields.strix) use the
ordinary question, collection and call machinery. The
[role readers](../tests/integration/bootstrap/roles.strix) follow a rule to
its parent and find the policy there. A policy keeps its Universe and
uses that Universe's helpers even when the World defines functions with
the same names. A selected contract cannot be called. Capturing a
reference to an output statement or an action grants no execution rights.

A binding can keep a function or the result of one call. Continue in the
same inventory session to compare the two.

```strix
S.print (KeysFor @pen 2)
settle : @Adjustment.next
quote : settle @pen.Count (@pen.Count - 1)
:preview Take pen
Take pen
S.print quote
S.print @pen.Count
S.print (settle @pen.Count (@pen.Count - 1))
```

`KeysFor` finds `Count`. The quote for taking one unit is 1. The action
actually requests five units, which would leave −3. The policy settles
the count at 0. The stored quote is still 1, while the same function called
with the current count now returns 0.

## Remaining boundary

Strix classifies policy signatures during linking. C++ still reads the
source, links names, supplies typed rows, checks calls, discovers roles
and controls publication. The contract rows describe types and order.
They do not encode a function body or every condition on its arguments.
A call still checks live identity and membership. The runtime records
scalar field reads made through the evaluator, including nested
relationship reads. Code that reads host storage directly is outside
that record.

This experiment uses the existing spellings for field questions and
bindings. Their long-term interpretation is [open](specification.md#113-paths-locations-and-answers).
The linker needs no action notation or game state.
