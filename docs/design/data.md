# 14. Definitions and individuals

[Contents](README.md) · [Previous · Opening and terminal states](purpose.md) · [Next · Field identity and link queries](relationships.md)

## 14.1 Definitions and live identity

```strix
:: Mark _
:: Player ^Mark

; X ^Player
; O ^Player
; blank ^Mark
```

A square needs three possibilities. A turn needs two. These lines from the [board](../../examples/tictactoe/board.strix) describe both requirements with one declared parent link. X and O are Players. Both are Marks. The blank symbol can occupy a square but cannot take a turn.

```text
? ^Mark
? ^Player
X ?type
@X.^
@X.^.^
```

The first selection gives O, X and blank. The second contains O and X. The type question gives `^Player`. The last two addresses lead to the definitions Player and Mark. Each `.^` takes one step through declared ancestry. The fact that X also has the first turn does not add a step to that path.

The three legal values of Mark and two legal values of a player input follow from different points in one lineage. Replacing `; Mark : ^Mark` with `; Mark : ^Player` would make the opening value blank incompatible. Changing the argument of Next to accept all Marks would admit blank to a function whose caller promised to supply a player.

## 14.2 Expansion of the board

```strix
:: Square _
    Column : ^Integer
    Row : ^Integer
    ; Mark : ^Mark
        - Meaning : "What this square currently shows."

; {Column:A}{Row} ^Square
    Column : 1 .. 3
    Row : 1 .. 3
    Mark : blank
```

Two ranges in one opening request every combination. The first range varies fastest. The requests begin A1, B1, C1, A2 and continue through C3. The `:A` formatting in the ID turns 1 through 26 into letters. The Column field still contains an integer. Later population listings can have a different order from expansion.

Each square refers to the same blank identity initially. After `Play B2 X` only the centre points to X. The other eight squares still point to blank. This is the difference between changing a link and changing what the link points to.

```text
@B2.Column
@B2.Row
@Square.Mark.-Meaning
Play B2 X
@B2.Mark
@B1.Mark
```

The two coordinates are 2. The note describes the Mark field. It adds no field to the board. The final two reads return X and blank.

When no particular ID is needed, `; _ ^Square` with the same body requests automatic IDs. Explicit names are reserved before allocation. Generated IDs must be valid and distinct. A range can also descend or specify a step. A zero step or a step directed away from its endpoint is invalid.

A range in an opening must be resolvable before live state exists. A range in an interactive request can read an integer from the current state.

## 14.3 Data representation

| Question | Representation required by the game |
| --- | --- |
| Which squares show X? | A live Mark link. Storing the string `"X"` would lose the relationship to the player. |
| Which squares lie in the same column? | Integer coordinates. Rendering a column as a letter in the ID leaves its integer available for comparison. |
| Does a win exist? | A Boolean derived from the eight lines and the current marks. |
| Which moves produced this position? | Ordered applications retaining both participants. A final set of occupied squares loses move order. |

The board stores the current mark and coordinates. The selections Empty and Turn can be derived again from current information. Recovering earlier choices requires a separate record of the run (A.6).
