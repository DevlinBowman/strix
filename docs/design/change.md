# 18. Action execution and replay

[Contents](README.md) · [Previous · Membership and binding time](membership.md) · [Next · Universes and policies](universes.md)

## 18.1 Request, trial and receipt

```text
move : [Play @B2 @X]
? move
move => Count X
move => ? @Turn.is -> @O
@B2.Mark
! move -> receipt
@B2.Mark
? move
receipt ?changes
```

The first line retains a **specified action**. The request would succeed. Its projection gives X one square and passes the turn to O. The current Mark is still blank. The line beginning with `!` submits the request, rechecks the current board and retains a record of the result.

The next read gives X. Asking whether the same request would succeed now gives false. The receipt still identifies Play, B2, Mark, the previous value blank, the proposed value X and the established value X. The last two agree in this game. A Universe policy can cause proposed and settled values to differ.

| Prompt | Authority |
| --- | --- |
| `@Play B2` | Inspect the square's eligibility as a target. |
| `? [Play @B2 @O]` | Check the entire request, including whose turn it is. |
| `:preview Play B2 X` | Inspect a proposed change and its consequences. |
| `Play B2 X` | Try to execute the move immediately. |

For a test of why rechecking matters, keep the same request in a fresh session, preview it, then play X on A1. B2 is still empty. X no longer has the turn. The earlier prediction was accurate in its state and reserved nothing.

The spellings for specified actions, projection, execution records and evidence questions remain experimental. The distinction between describing, inspecting and executing an operation is fundamental.

## 18.2 Write authority and visibility

A native action selects its target, takes any additional arguments in declaration order and proposes changes to stored fields of that target.

```strix
:: Play ^Action
    target : ^Playable
    ; player : ^Turn
    change : Mark = player
```

The square is the target. The player is a second participant. The change writes one field of the square. The program can read the player without gaining general permission to change it. Replacing the Mark link needs a compatible live identity.

There is one write, so the read order of multiple mutations is immaterial here. It becomes observable when replaying the next move. A single simultaneous proposal could not check a reply in the state created by the first move. Ordered steps are required (12.3).

## 18.3 Atomic replay of two moves

Consider loading two moves from a saved game. We want to check the whole pair before keeping either move. Save this optional extension alongside the game's sources and reopen, or add it with `:load` from a separate file.

```strix
:: Opening ^Action
    target : ^Playable
    ; reply : ^Square

    + change :
        [Play target @X]
        [Play reply @O]
```

```text
? [Opening @B2 @B2]
? [Opening @B2 @A1]
Opening B2 B2
@B2.Mark
Opening B2 A1
Count blank
```

The first pair is impossible. Once X plays the centre, O cannot play there. The second pair is legal. The failed execution may show the staged first move in its explanation. The subsequent read still gives blank. When the second pair succeeds, seven squares remain empty.

A row can compute a collection of requests. That collection is formed once for the row. Each request then runs against the successive staged states. A later row can construct its inputs from the new facts.

`S.attempt` skips an ordinary unmet requirement for each optional request. `S.first` tries ordered alternatives until one succeeds and requires a successful alternative. Neither treats broken arithmetic or a failed invariant as an ordinary refusal. For replay both moves are required. Skipping one would change what was recorded.

A prompt pipeline can end in an action. Its input list is selected once. Steps are checked in order and a required refusal cancels the batch. Preview evaluates the batch without publishing it. The empty list performs no action.
