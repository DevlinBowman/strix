# 5. Change, time and causality

[Contents](../README.md) · [Previous · Inference and verification](inference.md) · [Next · Worlds and runs](runs.md)

## 5.1 Stages of an operation

A declaration describes what an operation can do. An application identifies a use of it. The consequences depend on the state in which it is considered. The design separates the following capabilities so that an author can examine an operation without causing it to occur.

| Capability | Information or effect |
| --- | --- |
| Reference | Identify the operation and inspect its signature. |
| Specify | Retain the operation and its supplied or open inputs. |
| Match | Find complete requests satisfying the supplied positions. |
| Admit | Check a participant against its selector and applicable policy. |
| Evaluate | Compute proposed writes, apply settlement and check the successor. |
| Project | Evaluate a further question with access to the proposed successor. |
| Execute | Recheck against the current state and publish the accepted transition. |
| Record | Retain evidence about this occurrence for later use. |

**Current.** Specified actions can be built, passed as values, inspected, projected and used as steps of another action. The notation for this is experimental. A successful eligibility test can still be followed by incompatible arguments, a failed calculation or a rejected successor. An ordinary function can describe an effect while remaining read-only.

**Intended.** A request should expose the participants, admission evidence, policy decisions, proposed changes and resulting facts to any computation that can meaningfully use them. A stored request may produce a different answer on another attempt. An execution record must preserve what happened on the recorded attempt.

No inspection, hypothetical evaluation or search for a permitted request should silently publish changes. A preview guarantees neither availability later nor exclusive access to any participant.

## 5.2 Read order and atomic publication

There are two independent choices in a coordinated change. **Which state does each calculation observe?** **Which results stand or fall together?** A language needs to express both.

**Current simultaneous changes.** A group of native mutations reads one established state. Each destination is a distinct, writable field of the selected subject. The complete group is substituted in the projected state before validation. Writing through an arbitrary path, editing a parent's default or assigning a computed membership would cross the boundaries of that authority.

**Current ordered changes.** A parent action can invoke actions on different subjects. Each required operation sees the staged result of earlier ones and retains its own checks. A row can compute several requests once and then process them in order. An ordinary refusal can be optional or lead to an explicitly ordered alternative. Arithmetic failure and invalid projected states still matter. The enclosing change is published as a unit.

**Intended.** Authors should be able to coordinate participants, check relationships between them, establish and replace values, withdraw facts, create and remove individuals, and move existing identities between ordered collections. The operation should identify who may initiate it, which participants must agree with its requirements and what happens to every affected relationship.

A derived fact should lose its support when the underlying facts cease to justify it. If another independent reason still establishes the same fact, that reason must be respected. Withdrawing an assertion and making a predicate false are different operations.

**Open.** What may be withdrawn, by whom, and with what effect on dependent references, previous choices and saved results? The current ability to replace certain fields and use host-assisted transfers does not settle general withdrawal or deletion semantics.

## 5.3 States, transitions and events

A state records what holds. A transition relates two states. An occurrence identifies a particular action or event in a run. The difference matters whenever a system is expected to respond to a change.

| Question | Required information |
| --- | --- |
| Does a condition hold? | A subject, a rule and a state |
| Did it become true? | A comparison across a specified transition |
| What caused it? | A link from the transition to the responsible occurrence and participants |
| Has the response already happened? | Identity of the triggering occurrence and a record of the response |
| How long does the effect last? | A start, a scope, an ordering of relevant events and an end condition |

**Current.** Membership can be evaluated in a current or projected state. A preview can show before and after values. An accepted request can retain its effects. The tools can preserve evidence of a submitted command. Those facilities stop short of a general event and reaction language.

**Intended.** Authors should be able to react once to an established transition, express ordered periods and phases, apply continuing effects, expire them after a specified duration and ask about the most recent completed period. A repeated read of a true condition must not fire the response again. Exploring a possible event must leave the live history alone.

**Open.** Which intermediate changes count as observable events in a coordinated action? How should simultaneous responses be ordered, what happens if one fails, and how should cycles be handled? The boundary must be explicit enough for a reader to predict which effects survive a refusal and which evidence is retained.

## 5.4 Attribution of effects

A proposed amount, a policy's settlement, the change actually published and the difference observed much later can all disagree. If another computation depends on an earlier effect, the author needs a way to specify which of these quantities it means.

**Current.** An action's change rows can retain the operation, subject, field, previous value, proposal and settled result. Evidence questions expose inputs, reads, changes and reasons for supported requests. A recorded execution retains inputs, changes and reasons. Nested steps can contribute multiple rows, including repeated writes to one field. An accepted operation can leave a value unchanged.

**Intended.** Give each relevant occurrence enough identity to connect its cause, participants, direct effects and effects of subordinate actions. An author should be able to sum only the changes attributable to a specified invocation, follow an effect through other rules or require a particular earlier operation to have succeeded. A prior success must not satisfy a new obligation that requires a fresh occurrence.

A change in the same field during the same period need not share the same cause. Conversely, effects on several individuals may belong to one initiating action. A final difference alone cannot answer either question. Reconstructing the cause from neighboring lines of a log would make unrelated work affect the result.

**Open.** How should a query select an occurrence, its descendants or the events of a completed period? What happens when evidence has expired or was never recorded? Missing evidence must remain distinct from evidence that the total was zero. Histories need a stated scope and retention policy before other rules can rely on them.
