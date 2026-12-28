# 12. Operations and effects

[Contents](../README.md) · [Previous · Selection and requests](requests.md) · [Next · Opening and terminal states](../purpose.md)

## 12.1 Native mutations

```ebnf
actionBody   = targetLine { actionArg } ( changeLine | steps )
targetLine   = "target" ":" selectors NL
actionArg    = id ":" primitive NL | ";" id ":" type NL
primitive    = "^Integer" | "^Boolean" | "^String" | "^Atom"
changeLine   = "change" ":" ( row | NL row { row } )
row          = mutation { "|" mutation } NL
mutation     = fieldRef "=" expr | fieldRef ( "+" | "-" ) product
fieldRef     = id | "target" "." id
```

This production shows the conventional clause order. An Action requires a selector and a change. The implicit target occupies the first input position. Each explicit argument contributes one further position in declaration order. A live argument may participate in reads. Its mere presence gives the action no authority to write its fields.

**Destination.** Resolve the left side to one direct stored field of the target. Integers admit assignment and relative adjustment. Boolean fields and single live links admit assignment. A live replacement must satisfy the destination requirement. Reject a write to an ancestor, another participant, a computed classification or a multi-destination relationship.

**Delimiter.** In `change : Mark = player` the colon introduces the mutation and the single equals sign separates destination from proposal. In `where : Mark == @X` the double equals sign returns a Boolean. Assignment is available only at a write boundary. A comparison cannot provide that boundary.

**Adjustment.** The outermost plus or minus must have the destination itself on the left. Using grammar names, `field + (x + y)` is one adjustment. In `field + x + y` the outer left side has already become a sum. The explicit assignment form `field = field + x + y` permits a compound right side.

**Transition.** Resolve all inputs and check admission. Evaluate every mutation against the same established state. Reject duplicate destinations. Apply settlement to each supported numeric proposal. Validate the combined projected state, including affected decisions, relationships and invariants. Publish all writes together only on successful execution. A preview stops before publication.

## 12.2 Specified applications, projection and execution

**Experimental syntax.** The following forms are implemented in this edition. Their spelling is provisional. The right operand of `=>` belongs to the expression grammar in 10.2. Execution is a command.

```ebnf
operation    = [ "@" ] path
application  = "[" operation { inputSlot } "]"
inputSlot    = "_" | operand
inquiry      = "?" operand | "?" left "->" ( operand | type | "_" )
evidence     = "?inputs" | "?reads" | "?changes" | "?reason"
execute      = "!" expr [ "->" id ]
```

A direct name designates a declared operation. An assigned address such as `actor.slot` reads the operation supplied by a field on that individual. Keep the actor, slot and resolved operation together. The actor can differ from the target. Recheck the assignment on use (6.2). A reference can also be passed as an input without applying it.

| Form | Kind and interpretation | Observable effect |
| --- | --- | --- |
| `f : @Count` | Retain the callable itself. | No call |
| `n : f @X` | Apply it to X and retain the returned integer. | Current count |
| `op : @Play` | Retain an operation reference. | No move specified |
| `move : [Play @B2 @X]` | Retain operation and inputs. | No move attempted |
| `? move` | Check this complete application now. | Boolean |
| `? [Play @B2 _]` | Find legal completions of the pattern. | Complete applications |
| `move => Count @X` | Evaluate the count in the proposed successor. | Projected integer, live board unchanged |
| `! move -> receipt` | Check again, execute and retain the occurrence on success. | One committed transition on acceptance |

A whole `_` inside the brackets counts as an input. Execution requires a completed application. A candidate field such as `_.Mark` reads a supplied subject. A compound argument must be grouped. A complete request can fail admission, fail during its calculation or violate a guarantee. An ordinary refusal yields false on a complete check. Missing information remains distinguishable from false.

**Evidence.** `?inputs` identifies the operation and arguments. `?reads` reports field observations in a supported trial. A change row from `?changes` carries operation, subject, key, prior value, proposal and settlement, in that order. `?reason` reports the decision and available evidence. An execution record keeps inputs, changes and reasons. Its field reads are unavailable. Asking the retained request again performs a new check against current facts.

## 12.3 Ordered composition

```ebnf
steps      = "+" "change" ":" ( stepRow | NL stepRow { stepRow } )
stepRow    = step { "|" step } NL
step       = [ "S.attempt" | "S.first" ] expr
```

**Experimental syntax.** The prefix `+` changes the unit of composition. `change :` contains mutations of one target. `+ change :` contains expressions supplying applications, potentially on several targets. Pipes separate peers in the first case and steps in the second. A pipe inside a constructor stays within the expression.

For each step, evaluate its expression once in the current staged state. If the expression supplies a sequence of requests, fix that sequence before executing its first child. Admit and run each child against the state left by its predecessors. The next step's expression sees the resulting state. Publication remains a single decision for the enclosing operation.

| Step form | On an ordinary unmet requirement | On other failure |
| --- | --- | --- |
| Required request or list | Refuse the enclosing change. | Propagate failure. |
| `S.attempt` with a request or list | Skip the refused child and continue. | Propagate failure. |
| `S.first` with alternatives | Try in order until one succeeds. An empty list or exhaustion fails. | Propagate failure immediately. |

An ordinary refusal has diagnostic type `UnsatisfiedRequirement`. A division by zero, invalid application or invariant violation cannot be treated as a skipped move. A refused child leaves no partial change. Failure of the enclosing request discards its entire staged result. See 18.3 for a replay in which a legal first move would make the reply illegal.

## 12.4 Command and output boundaries

A prompt can submit a direct operation with arguments, an execution command, or a pipeline ending in an action. A direct invocation such as `Play B2 X` attempts execution immediately. `@Play B2` inspects the proposed target. `? Play` selects targets. Neither includes the full player check supplied by `? [Play @B2 @X]`.

A final action over live IDs takes each selected individual as target. Over a number sequence, `_` supplies the current number to an argument. Select the sequence once, then execute in order against successive staged states. A refusal cancels the batch. An empty list changes nothing. No outer capture or result suffix may enclose or follow the final action.

```ebnf
display = library ( ".print" | ".write" )
output  = display ( request | external ) NL | pipeline ">>" display "_" NL
```

Output is terminal. A file runs its output statements once in source order after opening and resolving its bindings. Loading another file runs that file's statements. The prompt reads the current state immediately. `S.print` appends a newline, `S.write` leaves the line open, and `S.format` returns a string for another expression. In a format string `{}` consumes the next value. Double either brace to print it literally.

An output operand may inspect a value, call a function or read a question. It cannot execute an action or consume a random draw. A return expression cannot call `S.print` for a value. A final output stage such as `^Square >> S.print _` prints each item in order. The stage supplies no further input.

## 12.5 Conformance cases

Use a fresh opening of the [tic-tac-toe project](../../../examples/tictactoe/strix.project) for each independent row. Check both the reported result and the state that remains. A failure before execution must leave every square blank.

| Input | Expected observation | Reason |
| --- | --- | --- |
| `? [Play @B2]` | InvalidArity | The player position is absent. |
| `? [Play @B2 _]` | The single completion `[Play @B2 @X]` | Both positions exist and one can be filled. |
| `! [Play @B2 _]` | Indeterminate | Execution cannot choose a player. |
| `? [Play @B2 @O]` | False | The application is complete and O lacks the turn. |
| `? @blank <- @B2.Mark` | True | The reverse spelling tests the directed fact. |
| `? @B2.Mark <-> @blank` | False | The reverse fact is absent. |
| `[Play @B2 @X] => [Play @A1 @O] => Count @blank` | 7 in the nested trial, 9 on the live board | The second proposal uses the successor of the first. |
| `? ^Empty ?count ?type` | InvalidDeclaration | Two outer request suffixes compete for one final position. |

For a stateful check, bind `move : [Play @B2 @X]` and execute `! move -> receipt`. The field `@B2.Mark` must now designate X. The question `? move` must return false. The answer to `receipt ?reason` must still report acceptance. A request and an occurrence can have identical recorded inputs and different current answers.

**Implementation limits.** The current reader limits an expression to 256 tokens and structured expression blocks to 64 levels. Evaluation has a depth bound of 256 and a budget of 100,000 nodes. Range expansion and nested ordered values have their own limits (8.3 and 10.4). Exceeding a limit does not establish that a predicate is false or that no solution exists.
