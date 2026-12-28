# Relationships and open questions

**Language reference.** Strix exposes inferred relationships as facts. A declaration can supply a fact, a rule can establish it and a question can leave any participant open. Each route refers to the same individuals.

**`:` binds a name to what the right side supplies. `->` establishes a directed relationship. A definition makes the bindings it declares expected of its realizations.** The scope supplies that expectation. The symbols keep their meanings.

[Foundational premise](architecture.md) · [Symbols](symbols.md) · [Subjects and capture](subjects.md) · [Inference goals](goals.md)

## 1. Establish a relationship

The [relationship tests](../tests/inspection/relationships.cpp) follow a Unit
called Scout through its Owner to that player's Shield. When the enclosing
declaration supplies the source, the author can write the relationship there.

```strix
; Scout ^Unit
    Owner -> @Ada
```

With the individuals already declared, the author can supply the same fact independently.

```strix
@Scout.Owner -> @Ada
```

These two spellings contribute the same ownership fact. A running World also accepts addressed contributions on allocated IDs, including cards dealt by a host. Each contribution retains its source location. The dot attaches Owner to its source. The arrow supplies the destination. The left side identifies the relationship even when its destination is still unknown.

A general declaration can constrain the participants. These declarations constrain every matching subject. The second block supplies facts about particular individuals.

```strix
^Card.Owner -> ^Player
^Card.Controller -> ^Player
^Player.Shield -> ^Shield
^Shield.HP : ^Integer
```

```strix
@Scout.Owner -> @Ada
@Scout.Controller -> @Bea
@Ada.Shield -> @first
@first.HP : 20
```

Ada owns Scout and Bea controls it. Ada's Shield is a specific individual.
Each player can have a different copy of the same model. A qualified
instance name alone supplies no such association.

## 2. Preserve the scope of a fact

The match above establishes that Scout has an Owner, that its Owner is Ada and that Ada is a Player. Given Scout's Card lineage, this demonstrates a Card with a Player as Owner. General guarantees need evidence that applies to all relevant individuals.

Consider three alternative definitions of Owner.

```strix
:: Card _
    Owner : ^Player
```

| Declaration in Card | What a realized Card must supply |
| --- | --- |
| `Owner : ^Player` | One binding satisfying Player. A definition reference or a live individual can satisfy it. |
| `; Owner : ^Player` | One live Player. The marker specifies what the binding must designate. |
| `Owner -> ^Player` | At least one live destination. Every destination must satisfy Player. |

A definition can supply a default for an ordinary binding. A request can supply the value itself. With `Owner : ^Player`, use `Owner : @SomePlayerDefinition` for a definition reference, `Owner : Ada` for a live name or `Owner -> @Ada` for an explicit link. A live field also accepts `Owner : @Ada`. Following an identity through a binding preserves access to its fields.

`^Card.Owner -> ^Player` contributes the same requirement as `Owner -> ^Player` inside Card. A contract on a classification such as `^Permanent.Controller -> ^Player` applies when the subject satisfies Permanent. A function taking `; unit : ^Permanent` can rely on the Controller contract. Refinements of Permanent inherit it. A function taking an arbitrary Card needs independent evidence. A projected change that would admit a subject without its required Controller fails before publication.

For a single Owner, the [tutorial](../examples/tutorial/cards.strix) uses `; Owner : ^Player`. Two contributions pointing to Ada agree. Two different individuals conflict and the diagnostic identifies both contributions. Where several destinations are permitted, ask for the population. A scalar read cannot silently pick one.

`; Shield : ^Shield` in Player requires a live Shield. `; Ada.Shield ^Outpost` requests an individual with a qualified ID. Only an explicit binding or relationship connects it to Ada. The individual may equally well be named `first`. Forward and circular links work because Strix indexes the participants before realizing them.

## 3. Discover requirements through traversal

```strix
@Scout.Owner.Shield.HP
```

In the example, Owner leads to Ada, Shield leads to first and HP yields 20. The evaluation records the reads on Scout, Ada and first. Inspect the function for its requirements and `:relations Ada` for incoming and outgoing links.

An author can also start with the consumer.

```strix
:: ShieldHealth -> ^Integer
    ; card : ^Card

    -> card.Owner.Shield.HP
```

For this read to succeed, the supplied Card must expose Owner. Its destination must expose Shield. That destination must expose HP, which must supply an Integer. Discovery retains these obligations at the use even while intermediate types are unknown.

| Evidence available | What Discovery can say about the path |
| --- | --- |
| Function alone | `card` is a live Card. The path must yield an Integer. Both intermediate types remain open. |
| Add `^Card.Owner -> ^Player` | The required Shield step now concerns a Player. |
| Add `^Player.Shield -> ^Shield` | The required integer HP now concerns a Shield. |
| Supply a particular match | Follow the live individuals and check the result against the requirements. |

An observed link can support a particular call. Its presence on one Card establishes no guarantee for other Cards. Discovery revisits the same expression as the author adds declarations. Inspect `@ShieldHealth` and `:issues` to see the path and any missing or incompatible step. An undefined participant leaves a request pending. A fully resolved question about a different owner can return false.

## 4. Ask about any position

**`?` filters. `_` leaves a position open.** With no condition, `?` returns the entire live population of the World. When a question supplies a condition, the open positions determine what the answer contains. A fully specified proposition returns a Boolean. A pending relationship remains unresolved.

An [inline filter](subjects.md#filter-a-population) can express the same selection as a named rule. In the duel, `? ^Alive and _.Life < _.FullLife` selects exactly the individuals satisfying `? Wounded`. The declaration `:: Wounded ? ^Alive and _.Life < _.FullLife` gives that question a name. It establishes the same membership as the duel’s `:: Wounded ^Filter`. Other declarations can require `^Wounded`.

| Expression | Question or result in the example |
| --- | --- |
| `@Scout.Owner -> @Ada` | Establish the ownership fact. |
| `@Scout.Owner` | Follow the relationship to Ada. |
| `? @Scout.Owner -> @Ada` | Does Ada own Scout? True. |
| `? @Scout.Owner -> _` | Who owns Scout? Ada. |
| `? _.Owner -> @Ada` | Which individuals does Ada own? |
| `? @Scout._ -> @Ada` | Which relationships lead from Scout to Ada? |
| `? _.Owner -> _` | Which source and destination pairs establish ownership? |
| `? @Scout._ -> _` | Which relationships and destinations follow from Scout? |
| `? _.Owner.Shield -> @first` | Whose Owner has first as their Shield? |
| `? _.Owner.Shield.HP -> 20` | Whose Owner's Shield has 20 HP? |

An open source asks for inverse traversal. It implies no symmetry. `@Ada <- @Scout.Owner` spells the same directed fact in reverse. `@Ada.Neighbor <-> @Bea` supplies both directions. A symmetric question checks both directions. Use `.` to continue a path, `@` for a particular address and `^` for a concept. `? ^Card.Owner -> _` asks about the contract. An open position alone supplies no command.

At the prompt or in a World binding, a question with one open endpoint can yield a population of individuals, a single scalar or a type. Leaving the relationship or both endpoints open yields rows that preserve the source, path and destination. An open key on a live individual includes scalar fields as well as links.

In the [tutorial](../examples/tutorial), ask which fields on `c1` supply 4.
The only answer here is HP.

```strix
facts : ? @c1._ -> 4
facts.1.1
facts.1.2
facts.1.3
```

The first row supplies `c1`, the Atom `HP` and the Integer `4`. If you
already have the field, [ask for its holder, key or value](specification.md#113-paths-locations-and-answers)
directly. If you only know the value, keep all matching rows. For example,
`? @c1._ -> @North` finds both Owner and Controller.

Ordinary functions can consume these rows. For example, [`SelectorSlots`](../tests/integration/bootstrap/roles.strix) asks which field in a role's contract requires `^Selector`. The answer is `target` for Action and `from` for Exclusion. The [bootstrap walkthrough](bootstrap.md) follows a rule from its selector to the function assigned by its Universe.

The same questions apply to inferred facts. In the duel, `? Heal` and `? @Heal.target -> _` both use the action’s admission check. The following commands inspect, preview and then act on those individuals.

```strix
patients : ? @Heal.target -> _
@patients
:preview patients >> Heal
patients >> Heal
patients ?count
```

A preview leaves the answer intact. After healing, the live question reflects the new eligibility.

## Aliases and relationships

In a subject binding, `:` names what the right side supplies. A bare subject retains a live address. Completing a scalar with `@` captures its current value. Completing an individual retains its identity and its fields remain live.

```strix
shield : @Ada.Shield
health : shield.HP
before : @shield.HP
Damage @Scout.Owner.Shield
```

In the relationship tests the action takes 5 HP from Ada's Shield.
`@health` reads 15 and `@before` reads 20. Bea's Shield still has 20 HP.
If a qualified ID shares a spelling with a path, [address lookup](coverage.md#does-the-dot-identify-a-name-or-follow-a-link)
can reach a different individual.

An alias gives an existing subject another name in scope. A directed relationship establishes a fact between participants that can be queried from either end. Naming Scout twice must never add a second owned Card to Ada's results.

```strix
card : Scout
@card.Owner -> @Ada
? _.Owner -> @Ada
```

The answer includes Scout once. A live binding such as `health : card.Owner.Shield.HP` follows the path when read. `before : @health` retains the number. `owned : ? _.Owner -> @Ada` follows current membership, while `saved : @owned` retains the chosen identities. The individuals in either result remain live.

## Changing a live binding

Declaring a second Controller would conflict with the single live binding on Card. An action explicitly changes that binding. The [tutorial links](../examples/tutorial/links.strix) supply this action.

```strix
:: ChangeControl ^Action
    target : ^Card
    ; player : ^Player
    change : Controller = player
```

Start `./build/strix examples/tutorial` and follow the same card through two changes.

```strix
same : ? @c4.Owner -> @c4.Controller
previous : @same
:preview ChangeControl c4 North
ChangeControl c4 North
@same
@previous
ChangeControl c4 South
```

North owns `c4` and South initially controls it. The preview shows the
proposed Controller. After the first action, `@same` reads true and the
captured `@previous` still reads false. The second action restores the
opening Controller. Neither change affects Owner.

The destination must be a single live binding such as `; Controller : ^Player`. A definition alone cannot satisfy a live argument. A multi-destination relationship has no implicit choice of which link to replace. Under [Strata](../universes/strata.strix), ordered collections supply `Location`. Changes to membership go through a transfer.


## Check the same links from both ends

```strix
@c4.Owner.Life
? @c4.Controller -> @South
? _.Owner -> @North
? _.Controller -> @South
OwnerLife c4
```

The path and the function return 10. North owns `c1` and `c4`. South
controls `c2`, `c3`, `c4` and `c5`. Changing `c4`'s Controller updates
only the latter query. The [Discovery tests](../tests/inspection/relationship_discovery.cpp)
add contracts in stages and check projected consequences. The
[collection tests](../tests/integration/strata/collections.cpp) also check
the reverse lookup after a transfer with a custom Universe.
