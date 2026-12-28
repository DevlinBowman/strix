# 20. Evidence and limits

[Contents](README.md) · [Previous · Universes and policies](universes.md) · [Next · Derivation through projection](designing.md)

## 20.1 Missing dependencies and extension

From the checkout, start with the board and moves but leave out the winning lines.

```sh
./build/strix --no-universe examples/tictactoe/board.strix examples/tictactoe/moves.strix
```

```text
:issues
? ^Empty ?count
@B2.Mark
:load examples/tictactoe/lines.strix
? ^Turn
? [Play _ _] ?count
```

The decision about whether the game has been won depends on the missing Wins function. Inspection can name the unresolved requirement and show where it came from. The board can still tell us there are nine empty squares and B2 shows blank. Absence of a definition for winning gives us no authority to say that nobody has won.

Loading the missing declarations completes the decision. X has the turn and has nine legal moves. The separate analysis function is unnecessary for establishing those facts. Use the complete project again for the remaining sections.

A missing name can be supplied later. An opening that depends on it can reserve an ID and wait. A conflicting definition, incompatible concrete value or ancestry cycle needs correction. A failed addition preserves the existing World. A successful addition can resolve the missing uses, retry pending openings and preserve live values.

To see what was inferred, start with `:issues` and follow a reported name to its uses. Requirements tell us what information is needed to give an answer. They cannot supply an arbitrary value where information is missing.

## 20.2 False, empty and unknown results

| At the opening | What the answer means |
| --- | --- |
| `? @B2.Mark -> @X` | False. The requested link is absent. |
| `? _.Mark -> @X` | Empty. No square currently points to X. |
| `^Winner ?exists` | True. A valid population can have zero members. |
| `Square ?has Mark` | True. The declaration requires a field. |
| `Square.Mark ?exists` | False. The definition supplies no particular Mark. |
| `? [Play @B2 _]` | One completion. The open position has an available player. |
| `? [Play @B2]` | Invalid arity. The player position is missing altogether. |

A search ending without a match can justify a claim about the specified population. An incomplete search cannot. In particular, leaving a number open may give an indeterminate result when there is no domain of numbers to enumerate.

Try this edge case on the initial board.

```text
? ^Mark or _.Row > 0 ?count
? _.Row > 0 or ^Mark ?count
```

The answers are 12 and 9. There are three Marks, nine squares and one game. In the first question each Mark passes before the read. In the second, trying to read Row on a Mark can end that candidate's test before the alternative runs. Only the squares pass. The game satisfies neither test.

Whether an unavailable read should allow another branch to establish a match is open. A typed source also makes a misspelled field easier to detect. If you intend to test coordinates, begin with `^Square`. A search that merely returned no rows would give you little reason to suspect the spelling.

## 20.3 Evidence at the time of a decision

```text
:context B2.Mark
move : [Play @B2 @X]
move ?inputs
move ?changes
! move -> receipt
move ?reason
receipt ?reason
receipt ?changes
:context B2.Mark
```

The first context report identifies the field, its live holder, the opening value and the source requirement. The inputs identify the operation and participants. The change row identifies the link that would be replaced.

After execution, asking about the request again finds an unmet requirement. Asking about the receipt gives Accepted. Both answers are accurate. One describes an attempt in the current position. The other records an earlier execution.

Use `move ?reads` before the move to examine observations during the trial. A read can occur several times, even with different values in different stages. A static dependency may never be read because a prerequisite failed or a branch was skipped. Use `:log` to reopen a report without replaying the command.

A diagnostic can distinguish the layer responsible for a requirement, the particular declaration or binding where it originates and the phase that detected the failure. A World rule can be the origin of an arithmetic error while Strix defines the integer operation. The [diagnostics guide](../diagnostics.md) explains how a specific message can be supplied on a binding or inherited through a declaration.

A retained observation establishes what was read in that evaluation. It gives no general access to every fact that happened to be true at the same time.

## 20.4 Counterexample to complete coverage

The three columns are numbered 1, 2 and 3. Suppose we write a decision that promises to classify every possible square by column. Save this independent fragment in a scratch file and inspect it with `--no-universe`.

```strix
:: Square _
    Column : ^Integer

:: Position ^Filter
    is : ^Square
    Left : Column < 2
    Right : Column > 2
```

There are no live squares in this file. Ask `:issues`. Discovery can still report a gap at `Column : 2`. The two predicates claim to cover the domain. The declared type admits 2 and neither case accepts it. The number 2 is a **witness**, a specific value that demonstrates the problem.

| Change to the decision | What follows |
| --- | --- |
| Include equality in both comparisons. | Both accept 2. The gap becomes an overlap. |
| Add `Middle : Column == 2` to the original. | Every integer falls into exactly one case. |
| Compare Column with Row instead. | A second field changes the boundary. The same static check may have to leave coverage open. |

The repaired decision covers every integer, including 0 and 4. It still does not enforce that coordinates belong to the board. That is a separate requirement, which can be written as an invariant on Square.

```strix
:: BoardWidth ^Invariant
    is : ^Square
    where : Column >= 1 and Column <= 3
```

Coverage asks whether the classification gives one answer. The invariant asks whether a particular position may exist. A game can need both guarantees.
