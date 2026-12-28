# 17. Membership and binding time

[Contents](README.md) · [Previous · Function evaluation](expressions.md) · [Next · Action execution and replay](change.md)

## 17.1 Expansion of a compact filter

```text
? @B2.Mark == @blank
? _.Mark == @blank
^Square >> _.Mark == @blank
? ^Empty
```

The first question fixes both operands and answers true. The second tries individuals in the population. The third starts with a known type and tests its members. The fourth makes the condition available by name. All three selections find nine squares at the opening.

Under the native Filter contract the following are alternative spellings. The game uses the first.

```strix
:: Empty ? ^Square and _.Mark == @blank
```

```strix
:: Empty ^Filter
    is : ^Square
    where : Mark == @blank
```

The two declarations impose the same prerequisite and compare the same field. A heterogeneous search may encounter subjects without that field. Naming the selector makes the domain explicit and gives the linker a subject model.

The declaration of Turn combines one selector, a closed relationship test and a function call in a single line.

```example
:: Turn ? ^Player and (? @Playing.is -> @game) and Next _
```

| Component | Context supplied to the next component |
| --- | --- |
| `:: Turn ?` | Introduce a compact Filter. The first question mark belongs to the header. |
| `^Player and` | Restrict the domain to Players. The first `and` separates the source from the predicate. |
| `(? @Playing.is -> @game)` | Ask whether the game is in progress. Both endpoints are fixed. The group yields one Boolean. |
| `and Next _` | The second `and` combines two Boolean operands. The selector supplies this player to Next. |

The underscore denotes a Player even though the preceding test concerns the Game. The inner question has its own participants and returns only truth. It never replaces the outer candidate. On a terminal board the first test fails for both candidates, so the second operand never needs a call.

## 17.2 Ordered and exclusive outcomes

A square can be both Empty and Playable. Those descriptions overlap. The game itself should have one result at a time. The [move rules](../../examples/tictactoe/moves.strix) use an ordered decision.

```strix
:: Won ^Filter
    is : ^Game
    where : Wins @X or Wins @O
    else : Drawn
    where : Count @blank == 0
    else : Playing
```

Read this in order. If either player has a line, the game is Won. Otherwise, a full board is Drawn. All remaining games are Playing. The first passing test wins. Order has an observable purpose. A player can complete a line on the ninth move. Testing board fullness first would wrongly call that game a draw.

A different construct is useful when the author intends the cases to be mutually exclusive. This optional declaration would give every square one derived property.

```strix
:: Contents ^Filter
    is : ^Square
    ShowsX : Mark == @X
    ShowsO : Mark == @O
    Unmarked : else
```

These are **peer outcomes**. Each eligible subject must match exactly one. Reordering peers has no effect. A fallback covers a gap but cannot repair an overlap. With this extension `@B2.Contents` gives `^Unmarked` before the first move and `^ShowsX` after `Play B2 X`. The field Mark supplies the fact. Contents is derived from it.

An anonymous decision can use `:: _ ^Filter` when only the outcome names are needed. A failed source never qualifies through a fallback. An unresolved predicate supplies no justification for choosing the remaining case.

## 17.3 Binding time and retained state

Start from an empty board and try to predict the last six answers.

```text
square : B2
mark : square.Mark
before : @mark
free : ^Empty
opening : @free
total : free ?count
square : A1
Play B2 X
mark ?owner
@mark
@before
@free
@opening
@total
```

| Binding | After the move | What was kept |
| --- | --- | --- |
| `mark` | X, held by B2 | The path kept its original root when square was rebound. |
| `before` | blank | The mark read at binding time |
| `free` | Eight squares | A selection whose membership can change |
| `opening` | All nine squares | The original identities. B2 now shows X. |
| `total` | 9 | The count when the question was asked |

An outer `@` on a binding captures the answer. Inside a predicate, `@blank` identifies an operand. It does not freeze every result of the predicate. Capture a compound request with `@(…)`. Saving the current members of a population preserves their identities. To preserve a past number, capture the number itself.

In a fresh session, `first : ^Empty ?lowest Row` selects the first minimum in iteration order. After a move on that square the live minimum can change. `chosen : @first` fixes whichever individual was selected at binding time. A bound `?random` makes one choice from a nonempty input and keeps it.

To tell whether two bindings mean the same thing, change the field, rebind the root or alter the population and ask again.
