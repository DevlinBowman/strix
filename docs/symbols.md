# Strix symbol library

**Start with the relationship SDOS gives a symbol. Let scope tell the reader what that relationship means here.** Reuse the symbol wherever recognizing that relationship helps the reader carry an idea from one part of the language to another.

This is a design guide for [readability through symbols](goals.md#readability-through-symbols). An author should be able to learn something about functions from reading a relation, then recognize the same idea in the result of a call.

## Ask Strix to read a form

Use `:describe +` to compare the contexts for a mark. Use `:describe 2 + 3` to read a particular expression. Strix uses the parsed operands and any available type information to distinguish addition, concatenation and extending an ordered collection. If both types are open, the reading says “combined with”.

A standalone name looks up its declaration in the open World. In the [tutorial](../examples/tutorial/strix.project), `:describe Heal` explains the rule and `:describe Heal South` explains the proposed call. Use `:describe Owner`, `:describe Card.Owner` or `:describe c4.Owner` to read the field declaration. Use `:context c4.Owner` for the current holder, value and source. If several definitions introduce the same field, Strix lists the qualified names. Suggested spellings preserve case and never run a command.

Load [positions.strix](../tests/fixtures/annotations/positions.strix) and ask `:describe @Total`.

```text
Define a function named Total with a return type of Integer.
    With a parameter named items, which must be an ordered collection of values of type Integer.
    Return the following result.
        If the number of entries in items is equal to 0,
        then return 0.
        Otherwise, return the last entry in items plus the result of calling Total with the entries in items from the first position through the second-to-last position.
```

The call remains a call. Reading a form does not evaluate it, submit an action, draw an item or capture a new external value. A standalone line can leave its enclosing scope unknown. For example, `:describe Life : ^Integer` says “Life must be of type Integer.” In the [tutorial](../examples/tutorial/players.strix), `:describe @Player.Life` identifies Life as a property. Use `:describe ; South` to read South's opening request even after a change. Use `; South` to see the current record.

### Where the words come from

The [reading documents](../src/inspection/readings/) use the same [metadata](annotations.md) as other declarations. Look up `@Strix.Equality.-Reading` for the phrase, `@Strix.Equality.-Meaning` for the explanation or `? %Arithmetic` for related entries. Inspection keeps these names outside the World.

```strix
:: Equality ^BinaryOperator
    - Example : "a == b"
    - Meaning : "Compare the two resolved values for equality."
    - Mark : "=="
    - Reading : "{} is equal to {}"
    % Comparison
```

Each context can list one `Mark` or a space-separated set of `Marks`. The symbol index uses the example and meaning. The expression reader fills the slots in the reading with the operands in order, using the formatting rules of `S.format`. Comments and display marks have entries in the index even when they leave no node in a parsed declaration.

A [Universe contract](../src/language/native.strix) can attach a single-slot `Reading` to its declaration and to each selector, predicate or mutation clause. The slot receives the rule name, selector list, condition or proposed change, respectively. Try `@Filter.where.-Reading` and `:describe @Wounded` in the tutorial. A World note with the same key remains a note. Rebuild after editing the embedded native documents.

## One arrow through four scopes

See [Follow a relationship](manual.md#follow-a-relationship) for the use of `.`, `->`, `?` and `_` together and the distinction between an alias and a relationship.

SDOS uses `->` for a **directed relationship**. In the full form, `@source relation -> @target`, the reader can see both ends. In the shorter `relation -> @target`, the enclosing declaration supplies the source. Strix attaches the name to its source with a dot in code. `@c4.Owner -> @North` establishes a link. `? @c4.Owner -> @North` tests it. Inspection can also display a rule and its subject key separated by a space.

At the opening of the [tutorial](../examples/tutorial/players.strix), `:relations South` includes this line.

```text
@Heal target -> @South
```

The source is Heal. The named relationship is target. The arrow leads to South. Now read a function from the same World.

```strix
:: RemainingLife -> ^Integer
    ; subject : ^Alive
    -> subject.Life
```

Ask `RemainingLife South` at the prompt and Strix answers `-> 5`.

| Scope | What supplies the source and relationship? | Where does the arrow lead? |
| --- | --- | --- |
| Relation | `@Heal target` names both explicitly. | `@South`, an eligible target. |
| Function signature | `RemainingLife` names the function. The header describes its result. | `^Integer`, the required kind of result. |
| Function body | The enclosing function supplies the source. The result relation is understood. | `subject.Life`, the expression that determines the result. |
| Invocation | The question `RemainingLife South` supplies the particular call. | `5`, its result in this state. |

The arrow always points from a source toward the other end of a relationship. **Result** is the meaning that direction takes in a function. The function still needs its own rules for checking arguments, evaluating the expression and checking the result. The reader can recognize the direction before learning any of those rules.

## One type reference through several scopes

SDOS uses `^` to refer to a type or concept. Strix carries that idea into **belonging**. A declaration can establish the relationship, an input can require it, a predicate can test it and a path can follow the declared link.

| Working form | What the reader can infer |
| --- | --- |
| `:: Guard ^Card` | Guard is declared as a kind of Card. |
| `; c4 ^Guard` | This particular instance belongs to Guard's lineage. |
| `Life : ^Integer` | A value supplied for Life must be an Integer. |
| `; subject : ^Alive` | The argument must be a live instance that currently qualifies as Alive. |
| `where : not ^Alive` | Test the subject's membership in Alive and negate the answer. |
| `Vitality : ^Alive` in a live view | The Vitality decision establishes that this subject currently belongs to Alive. |
| `@c4.^.HP` | Follow one declared parent link from the copy to Guard, then read HP there. |

The surrounding form supplies the verb. The glyph supplies the relationship. In the last row, the bare `^` has a unique next step because the path follows the declared parent. A subject can simultaneously be Alive and Wounded. Neither membership can redirect that step.

The same reading also tells us where to stop. In `:: Heal ^Action`, **Heal** belongs to Action. In `target : ^Wounded`, **the target** must belong to Wounded. When Heal admits South, no declaration or evaluation establishes that South belongs to Heal.

## Binding and expectation

`:` binds the left name to what the right side supplies. In the tutorial, `owner : c4.Owner` gives the path a local name. `@owner.Life` reads the owner’s current Life. Within `:: Card _`, the binding `Owner : ^Player` requires a Player. The form `; Owner : ^Player` further requires a live individual. The explicit relationship `@c4.Owner -> @North` satisfies that expectation.

## What a live instance receives

In a source file, `;` supplies an opening request to the same instancing operation a host uses when it provides data. The definition supplies defaults. The bindings on the request supply this individual's opening values.

```strix
:: Character _
    Life : ^Integer

:: Player ^Character
    Life : 10

; North ^Player
    Life : 7
```

North opens at 7. The declared parent is Player, so `@North.^.Life` reads 10. If North loses one Life, `; North Life` shows `* Life : 6`. Returning to 7 clears the change mark. The request creates no intermediate `:: North` definition.

A qualified ID such as `team.lead` names one individual in an opening request. The spelling alone supplies no lead binding on team. At the prompt, `; team.lead` inspects that individual and `; team.lead Life` reads a field. The prompt accepts no type clause after the ID.

## Read a line by its parts

In the tutorial, compare `is : ^Alive` in Wounded with `; subject : ^Alive` in RemainingLife. One narrows a Filter's candidates. The other checks a live argument. Both rely on the same decision about Alive. The author can change how Alive is decided in one place.

The [cards example](../examples/tutorial/cards.strix) illustrates how several marks work together.

```text
@c4.^.HP
```

- `@` starts at a particular address.
- `c4` identifies the copy.
- `.` continues the path.
- `^` follows the copy's declared parent.
- `.HP` selects HP there.

That path and `@Guard.HP` reach the same field on Guard by different routes. The current value of `@c4.HP` can change independently.

## Symbol meanings by scope

Read across each row from the SDOS convention to the ways Strix uses it. Consult `sdos syntax` for the working reference and section 54 of the SDOS specification, “Reserved symbol ownership”, for draft and deferred forms. The last column describes current Strix behavior. A reservation in SDOS alone does not make a form available in Strix.

| Mark | SDOS starting point | How scope gives it meaning in Strix |
| --- | --- | --- |
| `^Strix` · `S` | [Standard library](library.md) | The language supplies these operations. In `S.string.split text "," >> S.print _`, the call produces ordered pieces and `>>` applies the next step to each piece. |
| `$` | External identifier | **From outside.** Capture a provider's value at read time, as in `$text."arrival.txt"`. |
| `+` | [Combine](annotations.md) | **Put together according to the values.** Add integers, join strings or extend a sequence. `a + b` joins sequences. `+(a \| b)` keeps both as items. |
| `-` | Metadata | **About this.** `@Card.HP.-Meaning` reads the explanation attached to HP. |
| `%` | Classification | **Filed under.** `? %Balance` discovers tagged addresses. Only Inspection reads those tags. |
| `::` | Declaration | `:: Player _` introduces a shape. `:: RemainingLife -> ^Integer` introduces a function. |
| `:` | Binding | `Life : 10` supplies a value. `Life : ^Integer` supplies a requirement. `change : Life + 5` supplies a computation. |
| `;` | Live or runtime field, draft | `; North ^Player` requests a live instance. `; subject : ^Alive` requires one. At the prompt, `; North` shows one. Only the opening request creates a copy. |
| `#` | Count | **How many?** `#items` counts ordered entries, `#text` counts Unicode code points and `#@South.Hits` counts the entries at an address. |
| `@` | Internal address | `@North` identifies a particular thing. `@items.1` points to the first item, `@items.-1` to the last and `@items.(1 .. 3)` to three positions. `@Wounded.is` follows an authored binding. At the prompt, `@Heal North` inspects eligibility. `Heal North` attempts the action. |
| `^` | Type or concept reference | A named concept supplies the classification. A bare path step follows the declared parent. |
| `.` | Path separator | A dot separates parts of an address. Strix recognizes the longest known identity first, so `Card.Guard` can itself be the starting point. |
| `_` | Open, absent or anonymous position | `:: Player _` supplies no parent. `; _ ^Guard` leaves the ID to the runtime. `-> _` leaves the result type to inference. In `? _.Owner -> @North` the source is open. An anonymous decision leaves its group unnamed. |
| `<-` | Reverse direction | `@North <- @c4.Owner` states the same fact as `@c4.Owner -> @North`. |
| `<->` | Symmetric relationship | `@North.Neighbor <-> @South` supplies the link in both directions. |
| `->` | Directed relationship | A relationship points to a target. A function points to its result, as seen in the signature, body and answer above. |
| `\|` | Inline separator in an ordered binding | `target : ^Alive \| ^Critical` separates alternatives. In an ordered binding the same separator introduces the next item. |
| `?` | Known field with unknown value | `?` filters the live population. A bare `?` returns everyone. `? ^Alive and _.Life < _.FullLife` supplies a condition. `:: Damaged ? ^Guard and _.HP < ^.HP` [names a filter](manual.md#which-cards-need-repair). `? Heal` selects eligible targets. `? @Heal.target -> @South` tests one fact. |
| `*` | Difference from default, draft | In a live view, `* Life : 5` marks a difference from the realized starting value, including any opening override. Restoring it clears the mark. |
| `"…"` | Literal text | `Name : "North"` supplies text. `@North` addresses an identity. |
| `//`, `#` | Whole-line comments | At the beginning of a source line, both introduce a comment. Inside an expression and at the prompt, `#` counts. |

### Other SDOS reservations

| Mark | SDOS meaning | What to preserve when considering a Strix use |
| --- | --- | --- |
| `&` | Alias, shared identity | Two names can designate one thing. A field containing a reference to a thing has its own identity. |
| `` ` `` | Raw literal delimiter, optional | Preserves exact text with minimal escaping. Comparing evaluated numbers would require a separate justification. |
| `=` | Equivalence, deferred | Distinguish equivalence from shared identity. Strix already uses `=` for a proposed assignment inside a mutation and `==` for equality of resolved values. |
| `~` | Approximation | Preserve the difference between an approximate answer and an unknown one. |
| `/`, `..` | Root and parent paths | A container's parent and a declared ancestor can differ. Strix's `.^` follows declared lineage. |

### Scope boundaries

At the start of a member, [`+`, `-` and `%`](annotations.md) introduce order, metadata and classification. Within expressions `+` combines values, `-` negates or subtracts and `%` takes the remainder. In `Life * 2`, multiplication is clear from the expression. In `* Life : 5`, the live record gives the mark its SDOS reading. Parentheses group expressions, as in `Max (points - player.Ward) 0`. A leading colon in `:state` belongs to the prompt's command syntax.

When the same question crosses scopes, preserve its answer and its source. In the [tutorial](../examples/tutorial/players.strix), the prompt shows `@North.Vitality` as `^Alive`. The expression `subject.Vitality` in `VitalityOf North` reads that same decision. The dot follows a property in each scope. Only `Life` needs a stored value to decide Vitality.

## Before adding an operator

Consider c1 and c3 in the [tutorial](../examples/tutorial/cards.strix). At the start, all four paths below yield 4.

| Path | Destination |
| --- | --- |
| `@c1.HP` | HP on the first copy |
| `@c3.HP` | HP on the third copy |
| `@c1.^.HP` | HP on Guard, reached through the first copy |
| `@c3.^.HP` | HP on Guard, reached through the third copy |

After `Damage c1 1`, only the first yields 3. The last two share a destination and preserve different routes. That distinction matters to an explanation even if no authored rule ever compares routes.

**Open design questions.** The following spellings came up in discussion. None is an accepted Strix operator.

| Candidate | Intended question | Decision still needed |
| --- | --- | --- |
| `&=` | Do both designate one identity? | Specify whether a reference-valued field designates the field or its referent. Test with two players referring to one team. |
| `@=` | Are these the same address? | Decide whether an address means the written route, the resolved steps or the final location. Give an authored use that distinguishes it from identity. |
| `^=` | Does the left belong to the concept on the right? | Membership is directional. Decide whether the equals sign suggests symmetry and whether existing `^Name` tests already answer the question. |
| `` `= `` | Do the literal results agree? | Existing `==` compares resolved values. Identify a case it cannot express before extending the raw text convention. |
| `<=>` | Are two computations equivalent? | Identical structure, shared dependencies and guaranteed equal results are three different claims. Specify one before choosing a mark. |

The review question for any candidate is **what does each mark contribute that a reader already understands?** Try the candidate with a declaration, a live copy and a derived result. Change the value while holding the path fixed, then change the path while holding the destination fixed. Keep the distinction in Discovery wherever it matters. Give it author-facing syntax when the author needs to ask that question.
