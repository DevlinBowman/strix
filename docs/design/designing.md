# 21. Derivation through projection

[Contents](README.md) · [Previous · Evidence and limits](evidence.md) · [Next · Interpretation requirements and decision cases](interpretation.md)

## 21.1 Winning moves as derived information

The game already defines a legal move and a win. To find a winning move, we can compose those two meanings. Read the [analysis function](../../examples/tictactoe/analysis.strix) included in the project.

```strix
:: WinningMove -> ^Boolean
    ; square : ^Square
    ; player : ^Player

    move : [Play square player]

    ->
        if : ? move
        then : move => Wins player
        else : false
```

The two inputs supply the identities. The local binding keeps a particular application. The condition asks whether the move would succeed. Only then does the function evaluate Wins for the same player in the projected position. It returns a Boolean. It makes no move.

```text
Play A1 X
Play B1 O
Play A2 X
Play B2 O
^Square >> WinningMove _ @X
^Square >> WinningMove _ @O
@A3.Mark
```

The first selection gives A3. The second is empty. O has two in column B but cannot play B3 on X's turn. The last read still gives blank.

It would be easy to write a separate test for two matching marks and an empty square. That would have to account for the turn, completed games, legal targets and all eight lines again. This function inherits the actual rules of Play and Wins. A change to either rule reaches the analysis through the same question.

This is the design objective in executable form. A fact obtained by considering an action becomes an input to another computation, with no need to publish the action.

## 21.2 Reachability and strategy claims

A winning move now, a possible win later and a forced win are different questions. They differ in whose choices the claim covers.

| Claim | Evidence needed |
| --- | --- |
| X can win this turn. | One legal move whose projected result satisfies Wins for X. |
| X can eventually win along some continuation. | A legal sequence from this position ending in a win for X. |
| X can force a win. | A strategy giving X a successful continuation for every legal reply by O. |
| X can force a win within a given number of moves. | The same strategy, with an explicit bound on each relevant continuation. |

The project directly checks the first claim. The remaining claims describe progressively stronger analysis. Being able to preview one request does not imply a general planning or strategy engine. A search that considers only cooperative replies cannot justify a forced win.

Tic-tac-toe makes the limits of a search easy to state. Under the supplied Play rule, each accepted move fills exactly one empty square, no move clears a square, and no move is admitted after a win or draw. Starting from the empty board, a legal sequence therefore contains at most nine moves. That bound follows from these rules. It would need to be reconsidered if a new operation allowed marks to be removed.

That last conclusion is a reasoning step a reader can check against the declarations. It is not a report that the current interpreter has proved the bound. The distinction is the subject of [Inference and verification](features/inference.md).

The design asks authors to keep one account of the system. The questions can grow more ambitious while the rules that justify the answers remain visible.
