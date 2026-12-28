# Retain a subject or capture its current result

In Strix Inspection press **:** before each command. The line prompt takes
the same commands. Start each tutorial example in a fresh World.

```sh
./build/strix examples/tutorial
```

The [five Guards](../examples/tutorial/cards.strix) share a definition.
For one copy, keep both a field address and the number it holds now.

```strix
target : c1
health : target.HP
previous : @target.HP
:preview Damage target 1
Damage target 1
@health
@previous
```

The preview leaves both reads at 4. Applying Damage changes `@health` to 3.
The integer in `previous` remains 4. Assigning another card to `target` later
leaves `health` attached to c1. An alias of an alias retains the same subject.

## Filter a population

`?` starts with the live individuals in the current World. With no condition,
it returns all of them, including generated copies. Definitions, aliases and
unresolved opening requests add no individuals. A named question reuses the
definition, membership rule or action’s eligibility check.

Try these questions in the [duel](../tests/fixtures/duel/duel.strix).

```strix
?
? ^Alive
? ^Alive and _.Life < _.FullLife
? Wounded
? Heal
? @Heal.target -> _
```

Ada and Bea both qualify as Alive. The last four questions select Bea.
`_` stands for each candidate. `? @Bea.Life < @Bea.FullLife` fixes both
operands and returns a Boolean, even when used in a binding.

```strix
patients : ? Heal
initial : @(? Heal)
:preview ? ^Alive and _.Life < _.FullLife >> Heal
patients >> Heal
@patients
@initial
```

The preview leaves the match untouched. Healing Bea empties `patients`.
`initial` retains Bea’s identity. A later `Hit Ada` makes Ada appear in
`patients`. A final action after `>>` explicitly requests a change.

In the tutorial, `? _.HP < 4` selects `c2`, `c4` and `c5`. A candidate
lacking the requested field drops out when the path is read. Try
`? _.Owner.Life < 10` to follow each card's Owner before comparing Life.
The result contains `c2`, `c3` and `c5`, the three cards owned by South.

### Name a filter

The [tutorial](../examples/tutorial/cards.strix) names a question about
any Guard whose current HP is less than its definition's HP.

```strix
:: Damaged ? ^Guard and _.HP < ^.HP
```

The equivalent expanded declaration spells out the selector and predicate.

```strix
:: Damaged ^Filter
    is : ^Guard
    where : HP < ^.HP
```

Use one form per name. The first selector establishes which individuals
are eligible. `_` denotes the candidate and `^.HP` reads the value on
its definition. Ask `? ^Damaged` for the current members and `@Damaged`
for the rule. Both `Repair` and `MissingHP` require a live member.

## Select one copy from a population

Start with a typed population, narrow it to two individuals and keep one.

```strix
damaged : ^Guard >> _.HP < 4
damaged ?count
pinned : @(damaged >> _.HP == 2)
picked : pinned ?random
picked ?id
:preview Damage picked 1
Damage picked 1
@picked.HP
@pinned
damaged >> _.HP == 2 ?count
```

Three cards start below 4 HP. Of these, `c2` and `c4` have 2 HP. The draw
selects one of those IDs. Preview preserves the choice and the original
HP. After the hit the selected card has 1 HP. Both original IDs remain
in `pinned`, and only one now passes the final test.

- A Boolean after `>>` filters the selection in order. Selectors can also
  narrow a population, as in `^Card >> ^Guard >> _.HP < 4`.
- `?random` draws once. An empty draw fails without replacing a prior binding.
- `?count` gives the current size. Prefix a selection with `@` to retain
  its present members. Their fields remain live.
- Within a predicate, `@target` captures the bound ID when the predicate
  is created. A later read follows that individual's current fields.

## Run an action on each match

In the inspector or line prompt, the final `>>` can invoke an action.

```strix
:preview ^Damaged >> Repair
^Damaged ?count
^Damaged >> Repair
^Damaged ?count
```

The preview shows three repairs. The first count remains 3. Applying all
three raises `c2` and `c4` to 3 HP and `c5` to 4 HP. The final count is 2.

Strix selects the targets once and runs the actions in selection order.
Each action sees the earlier changes. If any action fails, the whole
command leaves the World untouched. Empty selections do nothing.

The current instance supplies the target. You can write it explicitly
as `_` in `^Damaged >> Damage _ 1`. A number can supply a typed input
when you specify a target. For example, `1 .. 3 >> Damage c1 _` deals
1, then 2, then 3 damage. These final actions execute at the prompt.
A binding can keep a proposed action for later.

## Choose once or keep asking

```strix
weakest : ^Damaged ?lowest HP
chosen : @(^Damaged ?lowest HP)
weakest ?id
Damage c4 1
weakest ?id
chosen ?id
```

Both bindings initially select `c2`. After the hit, `weakest` follows the
new minimum to `c4` while `chosen` still refers to `c2`. The
[subject tests](../tests/inspection/subjects.cpp) also cover empty results
and failed draws.

`?lowest` compares one integer field. Ties use the first match in selection
order. A live query can wait for its first match. Capturing a minimum
from an empty selection fails.

## Ask about a subject

| Request | Answer |
|---|---|
| `target ?id` | A typed identity you can bind and pass to an action |
| `target ?type` or `target ?concept` | The selected copy's type as a concept reference |
| `target ?has HP` | Whether the subject has an HP field |
| `target.HP ?exists` | Whether this path resolves to a value, including 0 or false |
| `health ?owner` | The individual holding that field |
| `health ?key` | The field name as an atom |
| `health ?value` | The current value |

A declaration can have a field before a value is supplied. For example,
`Card ?has HP` is true and `Card.HP ?exists` is false. An explicit request
such as `saved : target ?id` captures its answer. Use `@saved.HP` to read
through the saved ID.

## From a declaration to an answer

Use a fresh [tutorial World](../examples/tutorial). The second column gives
a declaration fragment or a binding to enter at the prompt. Read the two
right columns as separate requests. Introduce `readLife` before using it in `quote`.

| Information | Declaration or binding | Read or derive | Ask |
| --- | --- | --- | --- |
| Integer | `HP : 4` | `@c1.HP` gives 4 | `c1.HP ?type` gives `^Integer` |
| Individual | `; North ^Player` | `@c4.Owner` gives North | `North ?id` gives the live ID |
| Definition | `:: Guard ^Card` | `c1.^` gives `@Guard` | `Guard ?id` gives that definition reference |
| Field | `health : c1.HP` | `@health` gives 4 | `health ?owner` and `health ?key` give c1 and HP |
| Path | `life : c4.Owner.Life` | `@life` gives 10 | `life ?owner` gives North |
| Relationship | `@c4.Controller -> @South` | `@c4.Controller` gives South | `? @c4.Controller -> @South` succeeds |
| Population | `hurt : ^Guard >> _.HP < 4` | `@hurt` includes c2, c4 and c5 | `hurt ?count` gives 3 |
| Function | `readLife : @OwnerLife` | `readLife c4` gives 10 | `readLife ?id` gives `@OwnerLife` |
| Computation | `quote : readLife c4` | `@quote` gives the calculated number | `quote ?type` gives `^Integer` |
| Proposed change (provisional) | `choice : [Repair @c5]` | `S.print choice => @c5.HP` gives 4 | `? @choice` is true. `@c5.HP` still gives 3. |

These rows overlap. A relationship can supply an identity. A path can end at a field whose contents are a function. A collection can retain a whole row for each match. See [paths, locations and answers](specification.md#113-paths-locations-and-answers) for which readings are interchangeable.

**What survives a change?** Start a fresh [duel](../tests/fixtures/duel/duel.strix). Ada opens with 10 Life. The function `RemainingLife` reads its subject's Life. As with `readLife` and `quote` above, keep the function and the result of calling it under different names.

```strix
live : Ada.Life
fixed : @Ada.Life
saved : Ada.Life ?value
readLife : @RemainingLife
before : readLife Ada

Hit Ada

S.print live
S.print fixed
S.print saved
S.print before
S.print readLife Ada
```

The five answers are **5, 10, 10, 10, 5**. The live path reaches the changed field. Both ways of capturing its contents kept 10. Calling the function before the hit also saved 10. Calling the retained function again reads 5. Keeping a function and all its arguments together for later evaluation remains a separate design question for ordinary functions.

## Integer ranges

Use a range in an opening binding or the inspector prompt. Both ends are
inclusive when the step lands on them. The default step is 1 going up or
-1 going down. An explicit step must be nonzero and point toward the end.

```strix
1 .. 10 >> _ % 2 == 0
evens : 2 .. 10 step 2
evens ?count
6 .. 1 step -2
```

The filter and the stepped range both give `2 4 6 8 10`. The count is 5.
The descending range gives `6 4 2`. A binding keeps the resulting
numbers in order. You can filter them again or pick one with `?random`.

An integer range in a `;` field creates one instance per value. Multiple
ranges produce every combination, with the first field varying fastest.

```strix
:: Cell _
    X : ^Integer
    Y : ^Integer

; _ ^Cell
    X : 1 .. 5
    Y : 1 .. 6
```

This opens 30 anonymous Cells. To give them stable names, change the
opening header to `; {X:A}{Y} ^Cell`, as in the [range tests](../tests/inspection/ranges.cpp).
`{X:A}` formats integers 1 through 26 as A through Z. `{Y}` inserts
the decimal integer. Each generated name must be a valid, unique ID.

Opening fields expand before instances exist. Their bounds and steps can
read integer defaults on definitions, such as `@Guard.HP`. Prompt
queries and opening bindings can also read live fields. Each range is
limited to 100,000 values and each opening to 100,000 instances.

## Scope

Opening bindings go before the first declaration header of a .strix file.
They run in source order after the world's declared instances open. Host
setup such as dealing cards happens later. Bind generated IDs in the prompt
or in a file loaded with `:load` after setup.

Bindings belong to one world. Pass them into functions and actions as
arguments. Function bodies keep their existing lexical scope. The new
request syntax is available in opening bindings and prompt input.
`:state` continues to print live instances only.
