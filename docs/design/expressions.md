# 16. Function evaluation

[Contents](README.md) · [Previous · Field identity and link queries](relationships.md) · [Next · Membership and binding time](membership.md)

## 16.1 Counting through a relationship

The [move rules](../../examples/tictactoe/moves.strix) need to know how many squares show a particular mark. We can ask the relationship question inside the calculation.

```strix
:: Count -> ^Integer
    ; mark : ^Mark

    -> (? _.Mark -> @mark) ?count
```

The first arrow points to the result type. The arrow beginning the body introduces the computation. The third arrow belongs to the question. The function follows a relationship in reverse, then asks how many sources it found. Lower-case `mark` is the input. Upper-case `Mark` is the field.

```text
countMarks : @Count
before : countMarks X
Play B2 X
countMarks X
@before
Count blank
```

The first binding keeps a function reference. The second keeps the integer returned by one call. After the move, calling the function again gives 1. The earlier result is still 0. Eight squares remain blank.

The three uses of `->` compose without changing direction. The signature constrains the computation to an integer. The search inside that computation preserves the source IDs. Applying `?count` consumes the selection and supplies the required integer. Without the suffix the result would have the wrong kind.

## 16.2 Evaluation order and demand

X moves when both counts are equal. O moves when X has played once more. The function below answers only that part of the turn rule. The full rule also checks that the game is still in progress.

```strix
:: Next -> ^Boolean
    ; player : ^Player

    xs : Count @X
    os : Count @O

    -> (player == @X and xs == os) or (player == @O and xs == os + 1)
```

The return expression has the following structure. Indentation here represents the parse tree. Each row beneath a binary operator supplies one operand.

```tree
or
    and
        ==  player  @X
        ==  xs      os
    and
        ==  player  @O
        ==
            xs
            +  os  1
```

On the empty board, `Next @X` evaluates the first player comparison, then demands both counts. Both are zero. The left conjunction succeeds and the second conjunction is skipped. For `Next @O`, the first comparison fails, so the comparison of the counts in that branch is skipped. The second branch demands both counts and compares 0 with 1. It fails.

After `Play B2 X`, the same second branch compares 1 with 1 and succeeds. The count bindings are local to each call. No input other than the player must be supplied. For a finished game, `Next` can still return a count-based answer. Turn excludes every player by checking Playing before it needs that answer.

## 16.3 Order and position

A list of moves has a first move, a last move and a replay order. A list of squares returned by a search need not have that order. Use an ordered value when position itself matters.

```text
moves : +(@A1 | @B1 | @A2 | @B2)
#moves
@moves.1
@moves.-1
@moves.(1 .. -2)
@moves.(-1 .. 1)
S.print S.format "Moves listed {}" (#moves)
Count blank
```

The list has four entries. A1 is first and B2 last. The prefix contains the first three. The reverse begins with B2. The final answer is 9. Constructing a list of squares never plays the moves.

For the slice `@moves.(1 .. -2)`, substitute the length 4 in the negative-position rule of 9.1. The last included position is `4 + (-2) + 1`, or 3. The result contains A1, B1 and A2. For `@moves.(-1 .. 1)`, the endpoints resolve to 4 and 1. The result contains B2, A2, B1 and A1, in that order.

In the output statement, `#moves` supplies the integer 4, `S.format` inserts it into the string, and `S.print` consumes the string. Only the final operation writes output. The count of blank squares confirms that evaluation left the board unchanged.
