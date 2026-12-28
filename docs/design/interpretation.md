# Appendix A. Interpretation requirements and decision cases

[Contents](README.md) · [Purpose and layers](layers.md)

## A.1 Information, specification and evaluation

**Information established by any part of Strix should remain available to any other part of Strix capable of meaningfully consuming it, with its identity, context and authority preserved.**

This is the design objective. **Current** cases specify observable behavior in the [tic-tac-toe project](../../examples/tictactoe/strix.project). Start each case on an empty board. **Intended** clauses give criteria for future work. **Open** clauses identify decisions that an implementation or a convenient spelling cannot settle by itself.

**Information** distinguishes possibilities relevant to a question. Knowing that a square requires a Mark rules out an integer. Knowing that B2 shows blank distinguishes one legal opening value from others. Knowing that B2 would show X after a move describes a different state.

**To specify** is to describe what would satisfy a request. Fixing a participant narrows the remaining choices. **To evaluate** is to determine what follows from that specification under particular bindings, facts and policies, for the answer requested. A complete specification can fail its check. An incomplete one can have many valid completions.

| View of the same example | What it contributes |
| --- | --- |
| Value | The identity X can be passed to `Count`. |
| Fact | B2 shows X in a particular state. |
| Relationship | B2, Mark and X occupy three distinguishable positions. |
| Expression | `Count X` computes an answer from the current links. |
| Specification | `? _.Mark -> @X` fixes the key and destination and asks for sources. |

**Current.** Follow one rule through four activities. Assert that each square has a Mark and supply blank at opening. Match legal requests with `? [Play _ _]`. Derive whether a particular request would win with `WinningMove B2 X`. Change the board with `Play B2 X`. The opening has nine legal requests, the centre move does not win, and the accepted move leaves eight empty squares.

**Open.** Match may be understood as deriving satisfying bindings. The ability to compute a function forwards does not supply a search over arbitrary inputs. Assert and Change both establish information. Adding a consistent fact requires a different justification from replacing an established fact. Any reduction of the four activities must preserve those differences.

## A.2 Decisions required of a form

Use the following questions to compare any two spellings. Agreement on the immediate printed value is insufficient.

| Decision | Required distinction | Test |
| --- | --- | --- |
| Designation | Which declaration, subject or route is meant? | B2 and A1 both show blank. They are different squares. |
| Access | Which aspect of that subject is requested? | The holder of B2.Mark is B2. Its current destination is blank. |
| Binding | What remains fixed on the next read? | A field path can stay fixed while the link it supplies changes. |
| Evaluation | Which state, inputs and policies supply the answer? | A move can win in a projection while the live board has no winner. |
| Effect | Who may establish a change and at what boundary? | A successful check grants no reservation or permission to skip rechecking. |

**Current.** A path records how to reach something. A resolved field location consists of its holder and key within a run. A value may itself designate another individual. Reading through that individual starts another step. Several routes may reach one location, and several locations may supply equal values.

| Request | At opening | After `Play B2 X` |
| --- | --- | --- |
| `B2 ?id` | B2 | B2 |
| `B2.Mark ?owner` | B2 | B2 |
| `B2.Mark ?key` | Mark | Mark |
| `B2.Mark ?value` or `B2.Mark ?id` | blank | X |
| `B2.Mark ?type` | `^Mark` | `^Player` |
| `? ^Square.Mark -> _` | `^Mark` | `^Mark` |

The final row asks for the declared requirement. The row above it asks for the actual type of the individual reached. `B2.Column ?id` is invalid because 2 supplies no individual identity. `B2.id` would request an authored member named id. Adding such a member must leave the identity question meaningful.

## A.3 Reading an unqualified name

**Intended.** Permit a bare name when its established identity and its position determine what it supplies. A reader must be able to identify the subject, the requested result and any authority to act. A short spelling must not silently acquire a new effect when another declaration enters scope.

**Current.** The enclosing form supplies part of the interpretation.

| Form | Contribution of the enclosing form |
| --- | --- |
| `First` in an Atom position | A literal, like `14` in an integer position. No declaration named First is required. |
| `a.Mark` in Line | The parameter supplies the starting square. The comparison needs the field's contents. |
| `where : Mark == @blank` under `is : ^Square` | The selector supplies a candidate. Mark belongs to that candidate. The compact filter writes `_.Mark == @blank`. |
| `live : B2.Mark` and `held : @B2.Mark` | The first keeps access to the field. The second keeps the current destination. After `Play B2 X`, `live ?value` gives X and `held ?id` still gives blank. |
| `method : @Count` and `once : method X` | The first keeps the function. The second keeps the integer 0. After `Play B2 X`, `method X` gives 1 and `@once` still gives 0. |

**Open.** “Bare designates the thing, `@` requests what it supplies” is a hypothesis about notation. Today `@` can select an address, a binding can capture an answer, and an ordinary call can evaluate without `@`. At the prompt `@Count X` does not perform the call `Count X`. The design must resolve explicit designation, evaluation and capture separately. A general spelling for keeping a calculation with its arguments for later evaluation remains open.

## A.4 The shape of a match

**Intended.** Any kind of information should be eligible for an open position where a value of that kind makes sense. This includes a key, an operation, a participant, a whole relationship or a result. State the candidate domain, constraints, requested positions and whether enumeration finished. An unconstrained integer can require a bound. The search must be able to report that limitation.

**Current.** Fixing a source and value in `? @B2._ -> 2` finds two facts. The keys are Column and Row. A list of distinct values would contain just 2 and lose the distinction. A list of keys would drop the holder. Keep the rows when the next computation needs the association.

| Question at opening | Shape and answer |
| --- | --- |
| `? @B2.Mark -> @X` | Boolean false |
| `? _.Mark -> @X` | Complete, empty selection |
| `? _.Mark -> _` | Nine source, key and destination rows, all pointing to blank |
| `? [Play @B2 _]` | One complete request pairing B2 with X |
| `? [Play _ @O] ?count` | Integer 0. The search completed and O has no legal move. |

**Intended.** Selection, choice of columns, order, multiplicity and reduction are independent decisions. Counting the nine rows, counting distinct destinations and selecting one row answer different questions. Keep a source with each result until the caller can deliberately discard that association.

## A.5 A request, a prediction and an occurrence

An **application** pairs an operation with its argument positions. `Count X` applies Count to X and returns an integer. `[Play @B2 @X]` keeps a particular proposed use of Play. Where an operation comes from an actor's assigned field, the assignment and actor also matter. Writing an actor before a dot cannot generally be replaced by passing that individual as the first argument. The operation may target someone else.

**Current, experimental notation.** Enter these lines in order. The refusal in the middle is intentional.

```text
request : [Play @B2 @X]
prediction : @(request ?changes)
pending : request ?changes
request => Count X
Play A1 X
@Play B2
? request
prediction.1.6
pending.1.6
Play C3 O
? request
! request -> receipt
receipt ?changes
receipt ?reads
Count X
```

1. The projection gives 1. The live board is still empty. The capture fixes the predicted rows. The other binding asks for them again on demand.
2. X plays elsewhere. B2 remains a valid target, but the whole request fails because X has lost the turn. The sixth entry of the first captured row still gives X. Reading the live row reports the unmet player requirement.
3. O plays C3. The request can succeed again. Only `! request -> receipt` executes the stored request. A direct command `Play B2 X` would also attempt it. An ordinary function call requires no extra execution mark.
4. The receipt reports Play, B2, Mark, blank, X and X. The earlier prediction and the actual change agree on this row. Yet the final count is 2, while the earlier projection gave 1. The two evaluations started from different boards.
5. The receipt cannot supply its unrecorded field reads. `receipt ?reads` reports an indeterminate result. An empty list would incorrectly claim the operation read nothing.

**Assignment test.** Add this declaration and opening to a fresh game.

```strix
:: Console _
    Move : ^Action

; pad ^Console
    Move : @Play
```

Bind `direct : [Play @B2 @X]` and `assigned : [@pad.Move @B2 @X]`. Both pass the opening check. Compare `direct ?inputs` and `assigned ?inputs`. Only the second includes the actor pad and the slot Move. The command `pad.Move B2 X` uses B2 as the target. Writing `Play pad B2 X` puts the console in the square position and fails. The assignment contributes information even when both valid requests would leave the same board.

## A.6 Access, dependency and retention

**Intended.** Every semantically meaningful input, intermediate result, check, reason and effect must be obtainable by a consumer with suitable scope and authority. An author may request only the final difference from a calculation with many intermediate steps. Making the steps available during evaluation imposes no requirement to archive every step of every run.

A retained observation must identify the relevant subject, evaluation and circumstances. A later recomputation answers a new question. If the requested historical evidence has expired or was never collected, say which information is unavailable. A current answer cannot silently substitute for it.

**Current and intended boundaries.** Bind `request : [Play @B2 @X]` on an empty board. The following questions require different evidence.

| Question | Evidence |
| --- | --- |
| What could depend on B2.Mark? | Trace possible uses through Empty, playable squares, line tests and the turn calculation. A skipped branch may still depend on this field. |
| Which reads occurred? | `request ?reads` exposes supported reads during a checked preview. A read may recur at different stages. |
| What would actually differ? | `request => ? @Turn.is -> @O` gives true. The turn changes. Both `request => Wins @X` and `request => Wins @O` remain false. |
| What did this execution establish? | After `! request -> receipt`, ask `receipt ?changes`. A later count alone cannot attribute a mark to that execution. |

**Intended.** Given a proposed write, expose the rules that may depend on it, the checks required by policy and the answers that demonstrably change. Follow nested operations in both directions. Preserve the parent request, order and participants when attributing effects. A proposed write, a policy adjustment and a published difference can all disagree.

**Inspection test.** Keep the opening prompt quiet and make the vocabulary available through `:help`. In a fresh session, `:describe B2.Mark` and `:describe @B2.Mark` both explain the declared property on Square. Enter `:context B2.Mark`, then `Play B2 X`. The context report saved as `:log 3` still shows blank. A new context report shows X. A rule should consume typed evidence directly, independently of the inspector and its history.

## A.7 Order, success and authority

**Current.** One enclosing action proposes one World transition. Separate the state read by a step from the rule deciding which steps must succeed. Add this declaration to a fresh game.

```strix
:: Reply ^Action
    target : ^Playable
    + change :
        [Play target @X]
        S.first +([Play @B2 @O] | [Play @A1 @O])
```

For `Reply B2`, the second row sees X on B2. O's first alternative fails. The next succeeds on A1. Both marks become established together. Compare four ways to specify that second row.

| Second row or policy | Result for an opening at B2 |
| --- | --- |
| `[Play @B2 @O]` | Required refusal. Neither move survives. |
| `S.attempt [Play @B2 @O]` | Optional refusal. Only X's move survives. |
| `S.first` over the two requests above | One success required. O plays A1. If all refuse, neither move survives. |
| Let a participant choose any legal reply | **Intended.** Preserve the alternatives and chooser. Do not select the first by accident. General choice syntax is open. |

A simultaneous group of field mutations reads one starting state. Ordered rows read staged states. Optional refusal cannot hide a failed invariant or arithmetic error. **Open.** How should an author specify independent commitments, minimum successes or which intermediate effects count as events? A policy allowing partial success must still identify exactly what the enclosing action publishes.

## A.8 Incomplete facts, overrides and disposable runs

**Intended.** Leave a missing requirement visible at the layer that can explain it. A compiler can infer that a field requires an integer. Only an authorized source can provide its value. An absent Wins definition prevents a conclusion about a winner. It leaves the stored marks readable. Preserve the originating requirement, its uses, the detecting phase and any applicable message.

**Open, beyond ordinary withdrawal.** Suppose B2 still shows blank and an author explicitly denies that it is Empty. The predicate still supports membership. Removing a supporting fact, changing the predicate, imposing an exception and asserting a contradiction have different consequences. A future forced contradiction mechanism must identify the authority, scope, priority, surviving evidence and result when the override ends. Ordinary assignment to derived membership remains unavailable.

**Proposed Box.** Run two matches inside a tournament. Each Box sees permitted tournament information, owns a distinct B2 and may accept many moves. A projection inside one match lasts for a question. A Box can span a saved session. On disposal, a deliberately exported score may survive. A stale reference to the first B2 must never resolve to the second. Parent visibility, write permission, nesting, export and resumption remain open.

**Architectural test.** The front end preserves the form. The core and interpreter give it meaning. Discovery reasons over that same meaning. The runtime owns the run and any publication. A Universe supplies reusable policy, a World supplies the game rule and an application composes the parts. An unrelated project using the same names must acquire no behavior from the example. The standard tools must build and run without a particular game's sources, assets or host. Test equivalent collection policies with renamed fields and ordinary fields with the old names.
