# Functions

A declaration gives a computation a name. The header arrow designates the
result type. The body arrow supplies the expression that produces it.

```text
:: Damage -> _
    attacker : _
    defender : _

    -> Max remaining 0

    remaining : attacker.Power - defender.Armor
```

The order of the input declarations gives the argument order. The other
bindings have names and can appear before or after the result. Each call
evaluates a local binding at most once, when its value is needed. Its cache
belongs to that call. A later call reads the current [Strix Runtime State](architecture.md).

## Functions and actions

**A function describes a relationship between values. An action describes a
relationship between states of the World.** An action is a special kind of
function whose result the interpreter treats as a proposed transition.

Both can take inputs, read live subjects and use other functions. The
difference is what happens to the result.

| | Function | Action |
| --- | --- | --- |
| Question | What value follows from these inputs? | What would change if the World accepted this proposal? |
| Result | `->` supplies a value to the caller. | `change` supplies a proposal to the interpreter. |
| Use | Another expression can consume the value. | Preview can show the consequences. Application can publish them after validation. |
| Effect on the World | Calling the function leaves the World unchanged. | A successful application establishes the entire transition. Refusal leaves the World unchanged. |

In the [combat example](../tests/fixtures/functions/combat.strix), `Damage guard1 runner1`
returns 2. Previewing `Harden runner1` shows Armor going from 3 to 4. Calling
`Damage` again still returns 2. Apply `Harden runner1` and the same call
returns 1. The action changed Armor. The function explains what follows
from that change.

The [action contract](specification.md#10-actions-and-state-changes) gives
the interpreter responsibility for admission, validation and publication.
An author can express the consequence once and use it for both preview and
play. The current expression evaluator cannot invoke an action as an operand.
The [composition goal](goals.md#current-objective) is to let expressions
describe actions and use their projected results. Publishing changes to the
live World still requires execution authority.

## Try Strix Discovery

Run this from the Strix project directory.

```sh
./build/strix --no-universe tests/fixtures/functions/combat.strix
```

Inspect `@Damage`. Subtraction requires an integer `attacker.Power` and
`defender.Armor`. Inspect `@Max` to see the two integer inputs discovered at
the call site. Max has no definition yet. The type of its result is still
open. Add [numbers.strix](../tests/fixtures/functions/numbers.strix) and try
the following commands in the same session.

```text
:load tests/fixtures/functions/numbers.strix
@Damage
Damage @Stone_Guard @River_Runner
Damage guard1 runner1
Harden runner1
Damage @Stone_Guard runner1
CanHurt guard1 runner1
Double 6
Factorial 5
```

Damage now has an inferred integer result. The three calls return 4, 2
and 1. The live runner started with extra armor, and the Harden action
increased it again. CanHurt returns true. Double returns 12 and Factorial
returns 120.

## What qualifies as an input?

| Declaration | Accepted argument |
| --- | --- |
| `value : ^Integer` | An integer |
| `subject : ^Unit` | A definition or instance classified as Unit |
| `subject : _` | An open input constrained by its uses |
| `; subject : ^Unit` | A live Unit |
| `; subject : ^Alive` | A live instance that currently satisfies Alive |
| `; subject : _` | A live instance with the required properties |

At the prompt, use `@Name` for a definition argument and a bare ID for a
live instance. A leading `@Name` on its own still inspects a symbol. Available
values on a definition can be read even if some unrelated fields remain open.
Reading an unbound field produces a diagnostic with the name and source line.
Live inputs give a function read access. Only an action changes state.

### Membership on a live input

```strix
:: RemainingLife -> ^Integer
    ; subject : ^Alive
    -> subject.Life
```

In the duel, `Alive` is an outcome of `Vitality` on `Player`. Discovery can
infer that `subject.Life` is an integer before a player exists. At each call
the evaluator checks the actual instance against `Alive`. A `^Wounded`
player qualifies because Wounded requires Alive. The group `^Vitality`
and the action `^Heal` cannot serve as live input types.

The requirement also applies through a helper call. If a filter reaches
a call whose live input fails the check, that candidate fails the filter.
A skipped call imposes no check. Preview evaluates calls against the
proposed values and leaves the live instance alone.

## Indentation is for readers

Leading spaces and tabs have no effect, including inside tables and conditional
expressions. Each declaration starts with `::` or `; id ^Type`. A parameter
such as `; subject : ^Unit` has a binding colon. A table starts with an
empty binding and consumes rows whose keys begin with `^` or `@`.

A conditional occupies a value position and takes three clauses in order.
This entire function can be written flush left.

```text
:: Max -> ^Integer
left : ^Integer
right : ^Integer

->
if : left > right
then : left
else : right
```

Each clause supplies one expression. A clause can itself contain another
conditional or local bindings followed by a result arrow. That arrow finishes
the local block. A branch can see the outer bindings, and names introduced
inside it stay local. Strix Inspection indents the structure for readability.

```text
:: Factorial -> ^Integer
    value : ^Integer

    ->
        if : value <= 1
        then : 1
        else :
            previous : value - 1
            product : Factorial previous

            -> value * product
```

Both branches contribute dependencies. Only the selected branch executes.
A call to a missing function in the other branch can stay incomplete while a
known path runs. Structural errors and incompatible static types still matter
when linking the whole declaration.

## Expressions

- A header ending in `-> _` or just `->` leaves its result type open.
  Strix infers types from operators, named inputs, results, fields and calls
  where possible. Unconstrained values can retain their runtime type.
- Use `Double value` for application. Application binds tighter than arithmetic.
  Group nested calls and compound arguments, as in `Double (Double value)`
  and `Max (x - y) 0`. In source, group a negative argument as `Double (-3)`.
  The prompt takes positional values directly, including `Double -3`.
- Operations from tightest to loosest are unary `-` and `not`, then
  `* / %`, then `+ -`, comparisons `== != < <= > >=`, `and`, `or`.
  Logical operands must be Boolean. Both `and` and `or` short-circuit.
- Arithmetic checks the signed 32-bit range. Division truncates toward zero.
  Overflow and division by zero produce source diagnostics.
- Scalar results include integers, Booleans, strings, atoms, definition
  references and live identities. Bare words in an Atom result can designate
  atoms. An unbound name in an ordinary call creates a symbol on first use.
- This interpreter limits a single expression to 256 tokens and 64 nested
  blocks. Evaluation stops at 256 levels of expression depth or 100,000
  evaluated nodes per request. A cycle in a demanded local binding reports
  the binding directly.

## Expressions on a subject

The [Strix evaluator](../src/interpreter) can run independently.
The [Strata Universe](../universes/strata.strix) gives a rule's expression
a subject. Here is a rule for a Unit with integer Life, Power and Armor.

```text
:: Vulnerable ^Filter
    is : ^Unit
    where : Life > 0 and Armor < Power

:: Strike ^Action
    target : ^Vulnerable
    change : Life - (Power - Armor)
```

In a rule, `Life` reads the current subject's Life. `@Life` addresses an
identity named Life. To follow the subject's declared lineage, use `^` as
a path segment. In the [lineage example](../tests/fixtures/lineage.strix) both
copies of Ada share one definition.

```strix
:: Wounded ^Filter
    is : ^Player
    where : Life < ^.Life

:: Restore ^Action
    target : ^Wounded
    change : Life = ^.Life
```

For `; Ada_2 ^Ada`, `^.Life` reaches the same value as `@Ada.Life`.
It follows the declared link even when Ada_2 also satisfies `^Wounded`.
A copy that starts at 7 with a definition of 10 will restore to 10.
The change marker still compares its current value to 7.

Each step follows the actual definition or its declared parent.
Strix Inspection shows the authored type when a shape leaves a field
open, as in `@Player.Life` returning `^Integer`. A numeric expression
needs a concrete value there. This is why the [duel](../tests/fixtures/duel/duel.strix)
uses `FullLife` for players created directly from the Player shape.

A function can take a live identity and refer to its definition.

```strix
:: DefinedLife -> ^Integer
    ; player : ^Player
    -> @player.^.Life
```

In that function, `@player.Life` and `player.Life` read the current value.
The prompt accepts `DefinedLife @Ada_2` as well as `DefinedLife Ada_2`.
Use `@Ada` to address the definition itself. Addresses are read-only in
expressions. A mutation writes a field on the selected subject.

Strix chooses the longest known identity before following field names.
An exact declaration such as `@Card.Stone_Guard` takes precedence.
When a definition and instance share a spelling, `@` selects the definition
consistently, including for field paths. Use `; id` to inspect the live
instance or assign the copy a distinct ID. Names are case-sensitive.
The prompt can address generated IDs too.

A predicate must produce a Boolean. Each mutation names one Boolean, integer or single live binding on
the selected subject. With 10 Life, 8 Power and 3 Armor, Strike proposes
5 Life. Use parentheses around a compound amount.

| Change | Proposed value |
| --- | --- |
| `change : Life - 5` | Five less than the current Life |
| `change : Life + 5` | Five more than the current Life |
| `change : Life = 1` | Exactly 1 |
| `change : Locked = false` | Unlock the selected item |
| `change : Controller = player` | Set the selected card’s live Controller to the supplied Player |
| `change : Life = FullLife` | The subject's own FullLife |
| `change : Life = ^.Life` | The Life supplied by this subject’s definition |
| `change : Life = @Bea.Life` | The current Life of the instance Bea in the duel |

A single `=` designates the field to update in a mutation. The right side
must match the field type. Integer adjustments and settlement policies
require an integer destination. `==` compares two values. A preview
checks the same proposal and membership changes without writing live state.

The [control example](relationships.md#changing-a-live-binding) supplies a second participant through `; player : ^Player`. The action can read that individual and write a single live binding on its target. The declared type still applies after the change.

A single `change` can supply several mutations. In the
[rotation example](../tests/fixtures/actions/rotation.strix), both axes read the
original facing. A turn succeeds only if the resulting facing satisfies
`Cardinal`. No temporary variable or intermediate write is needed.

```strix
:: TurnRight ^Action
    target : ^CanTurn
    change :
        FacingX = FacingY
        FacingY = -FacingX
        Turns + 1
```

Each row takes one expression. A named function can provide local bindings
or a multiline conditional. See [the transition rule](specification.md#102-transition-rule)
for validation and settlement.

## Membership and named outcomes

A bare name reads a field. Inside a predicate, `^Name` tests whether the
same subject belongs to that selector. For example, an independent filter
can exclude everyone selected by Alive.

```strix
:: Inactive ^Filter
    is : ^Player
    where : not ^Alive
```

This follows the complete selection, including its source and any policy
supplied by the universe. A missing selector leaves the filter incomplete.
`not` negates a Boolean answer. It cannot turn a missing answer into a match.

The [duel](../tests/fixtures/duel/duel.strix) groups the states of one subject under
`Vitality`. Each key names a filter.

```strix
:: Vitality ^Filter
    is : ^Player
    Alive : Life > 0
    Critical : Life == 0
    Dead : Life < 0
```

`Vitality` names the decision. Strix Inspection shows its selected outcome
on the player, for example `Vitality : ^Alive`. Use the outcome `^Alive` in
an `is` or `target` clause. The same declaration with `:: _ ^Filter` leaves
the decision unnamed and exposes the same outcomes.

Read a named decision on a live subject with the same dot used for a
stored field. The [duel](../tests/fixtures/duel/duel.strix) includes this function.

```strix
:: VitalityOf -> _
    ; subject : ^Player
    -> subject.Vitality
```

Try `VitalityOf Bea` and `@Bea.Vitality`. Both yield `^Alive`. After `Hit Bea`,
both yield `^Critical`. Ada still yields `^Alive`. The inferred result type
is `^Filter`, the role that declared the outcomes. The result refers to the
selected declaration, so `subject.Vitality == @Alive` compares identities.
In a predicate, `^Alive` already asks that membership question directly.

A stored field with the same name takes precedence. Otherwise the decision
is read-only and requires a live subject that qualifies for its source.
Outside that source, inspection shows `(none)` and an expression that needs
the value reports an error. An anonymous decision provides no property name.

Exactly one condition must hold for every matching player. Moving a line
leaves the result unchanged. An overlap or gap is a problem in the rule.
A non-player never enters the decision. All three names refer back to
the same source. Here `not ^Alive` includes both Critical and Dead.

A single state can use `else` as its value. For example, replace the last
line with `Dead : else`. That state applies only when every explicit test
fails, wherever the line appears. Two passing tests still conflict.

Use `|` to accept any of several selectors over the same subject model.

```strix
:: Hit ^Action
    target : ^Alive | ^Critical
    change : Life - 5
```

`Hit Bea` checks one instance. Matching more than one eligible filter
still results in one change. A filter can use `is : ^Alive | ^Critical`
to narrow the same set. All references are resolved independently.

For an ordered decision, the `where` form still accepts `else`.

```strix
:: Alive ^Filter
    is : ^Player
    where : Life > 0
    else : Dead
```

In this form, an `else` followed by another `where` gives the next name
its own condition. The first passing test wins. A final `else` covers
the remainder. Indentation is optional in both forms.
