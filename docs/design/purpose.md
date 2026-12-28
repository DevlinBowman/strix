# 13. Opening and terminal states

[Contents](README.md) · [Previous · Operations and effects](syntax/operations.md) · [Next · Definitions and individuals](data.md)

## 13.1 Opening position and legal requests

Open the [tic-tac-toe project](../../examples/tictactoe/strix.project) from the Strix checkout. Use an [installed command](../../README.md#install-the-strix-command) or replace `strix` with `./build/strix` for a development build.

```sh
strix examples/tictactoe
```

X goes first. Columns are A, B and C from left to right. Rows are 1, 2 and 3 from top to bottom. B2 is the centre. Enter one line at a time.

```text
? ^Turn
? ^Empty ?count
? [Play @B2 _]
? [Play @B2 @O]
Play B2 X
? ^Turn
? _.Mark -> @X
```

The first two answers are X and 9. The third question fixes the square and leaves the player open. Strix returns `[Play @B2 @X]`. The next question fills in O explicitly and gets false. B2 is empty, but it isn't O's turn.

Only `Play B2 X` acts. The player to move is now O. Asking which squares show X finds B2. Nothing in the action needs to maintain a second list of squares owned by X or flip a stored turn flag.

The remaining cases use the same project. Start each section with a fresh board unless it says to continue. Type `quit` and reopen to reset. Source excerpts explain the declarations already loaded. Sections that add a declaration say so explicitly. Some requests intentionally fail to show what the rules protect.

The board uses one live identity for each square and three possible marks, X, O and blank. The lower-case name `game` designates this game. The question `? ^Playing` finds it while play can continue.

## 13.2 Projected and established wins

Start from the empty board and make these four moves.

```text
Play A1 X
Play B1 O
Play A2 X
Play B2 O
```

| Row | A | B | C |
| --- | --- | --- | --- |
| 1 | X | O | · |
| 2 | X | O | · |
| 3 | · | · | · |

X can win by playing A3. O would win on B3 if given another turn. The dots stand for empty squares. Now ask Strix about the position.

```text
Wins X
[Play @A3 @X] => Wins X
@A3.Mark
Play A3 X
? ^Winner
? ^Empty ?count
? ^Playable ?count
```

The first answer is false. X has two in a column. The second is true. In the position that would result from the specified move, X has all three. The third answer still gives blank. Projection left the board alone.

After the fourth command, X is the winner. **Four squares are empty. Zero squares are playable.** The distinction is invisible on the first turn when both questions return the same nine squares. We need it as soon as the game ends.

The declaration for an empty square only asks which mark it shows. The declaration for a playable square adds the requirement that the game is still in progress. One move has changed the answer about four untouched squares. The following cases explain how to write that dependency and how to follow it back to its source.
