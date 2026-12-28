# Strix user’s manual

**Which cards need repair?** Five copies of the same card start with different amounts of health. One rule finds the damaged copies. Repair a card and ask the same question again to see how the answer changes.

[Quick reference](syntax.md) · [Try the tutorial](#which-cards-need-repair) · [Write a World](#write-a-world) · [Ask a question](#ask-a-question) · [Follow a relationship](#follow-a-relationship) · [Explain a decision](#explain-a-decision) · [Act on a selection](#act-on-a-selection) · [Work on a project](#work-on-a-project) · [Troubleshooting](#troubleshooting)

## Find help

Enter `:help` at the prompt to see what you can ask. In the inspector, press `:` to open the prompt, then type the whole command including the leading colon. Neovim accepts the same request through `:sx :help`.

| Request | What you get |
| --- | --- |
| `:help commands` | Command syntax with required inputs in angle brackets and optional inputs in square brackets. |
| `:help :preview` or `:help preview` | Usage, an explanation and an example. Examples stay text until you run them yourself. |
| `:help manual` | Numbered sections of this manual, the syntax reference and the standard library guide. |
| `:help Ask a question` | A section by title. You can also type `:help` followed by its number in the index. |
| `:help search binding` | Sections that mention binding. Searches ignore letter case. |
| `:help symbols` · `:help ->` · `:help ?count` | Available marks and their different meanings in context. |
| `:help library` · `:help S.string` · `:help S.string.split` | Native operations, one module or a particular call. |
| `:help world` | A sample of names from the current project and the commands for the full lists. |
| `:help actions` · `:help functions` · `:help filters` · `:help definitions` | The current declarations in one category. |

In the tutorial, use `:help Repair` to read the rule, `? Repair` to find current targets and `:context Repair c5` to check one card. Try `:describe Owner` for the field declaration and `:context c4.Owner` for its value and source.

The command list and the manual are built into Strix. Outside a project use `strix --help manual` or `strix --help search binding`. Rebuild after editing the guides to refresh the embedded text.

## Which cards need repair?

From the Strix checkout, build with CMake 3.16 or later and a C++17 compiler. If you already have a current build, use just the last command.

```sh
cmake -S . -B build
cmake --build build --target strix
./build/strix examples/tutorial
```

The [tutorial project](../examples/tutorial/strix.project) contains five cards and two players. It runs in the standard interpreter. If you only have the executable, start with [Write a World](#write-a-world) for a complete example you can save locally.

At the `>` prompt enter one line at a time. Type `quit` to leave. Reopening the project starts a fresh session.

```text
? ^Card ?count
? _.HP < 4 ?count
? ^Damaged
? ^Damaged and _.Owner == @North
```

The first answer is **5**. Three cards have less than 4 HP. The third question names them, **c2, c4 and c5**. The last question narrows that selection to **c4**, the only damaged card owned by North.

Use `^` to ask which individuals belong to a concept and `@` to address a particular thing. For example, `? ^Damaged` selects the matching individuals and `@Damaged` shows the rule that selected them. Here is the [declaration](../examples/tutorial/cards.strix).

```strix
:: Damaged ? ^Guard and _.HP < ^.HP
```

`_` is the copy being tested. `_.HP` reads its health and `^.HP` reads the health supplied by its declared parent, Guard. A copy with 3 HP qualifies because Guard supplies 4. The rule would still work if you changed that default.

Continue in the same session.

```text
:preview Repair c5
@c5.HP
Repair c5
? ^Damaged
@Repair c5
```

The preview predicts a change from 3 to 4 HP. The next read still gives **3**. After the repair, only c2 and c4 remain in the answer. The last line explains why another repair would fail. The copy now has its full 4 HP, so it no longer satisfies Damaged.

### Use Strix Inspection

Type `:browse` to enter the browser in this session, or start a new one with `./build/strix browse examples/tutorial`. A terminal with curses support gives the interactive view. Redirected output gives a text index.

| I want to… | Keys |
| --- | --- |
| Find the rule and its uses | **w** opens World. Search with **/Damaged**, press **Enter** to finish the search, then **Enter** to follow links. **h** goes back. |
| Examine a row without leaving the list | **Space** toggles the detail pane. Move with the arrows or **j** and **k**. On a leaf, Enter also shows details. |
| Find a particular copy | **i** opens Instances. Search for **/c4**. Left and Right fold or expand trees. |
| Try an operation | **a** opens Actions. On a target press **p**, supply any inputs, then **y** to apply or **Esc** to cancel. |
| Type one of the lines in this guide | **:** opens an empty prompt. Type the complete line, including any initial colon. **Tab** completes a suggestion. Up on an empty line recalls history. A submitted action runs immediately. |
| Examine evidence | **t** opens the input log, **e** shows issues and **u** shows the Universe. **?** opens help. **q** from the list leaves the browser. |

## Write a World

A **Strix World** describes what exists and what follows from it. A **Universe** supplies the contracts that give the rules their meaning. **Strix Discovery** follows the dependencies, even across missing declarations. **Strix Runtime** realizes the individuals and checks each change. **Strix Inspection** lets you look at the declarations, the answers and the evidence.

Save the following as `copies.strix` in a scratch directory. This version of the tutorial needs only the native Filter and Action contracts. It leaves out the players and their links to the cards so you can work with the copies in isolation.

```strix
# Give five copies of one card independent HP.
:: Card _
    HP : ^Integer

:: Guard ^Card
    HP : 4

; c1 ^Guard

; c2 ^Guard
    HP : 2

; c3 ^Guard

; c4 ^Guard
    HP : 2

; c5 ^Guard
    HP : 3

:: Damaged ? ^Guard and _.HP < ^.HP

:: Damage ^Action
    target : ^Card
    amount : ^Integer
    change : HP - amount

:: MissingHP -> ^Integer
    ; card : ^Damaged

    -> @card.^.HP - card.HP
```

Start `./build/strix /path/to/copies.strix` with the path you chose. Inspect the three levels of one value.

```text
@c4.^.^.HP
@c4.^.HP
@c4.HP
? ^Damaged
MissingHP c4
```

| Where you looked | What you found |
| --- | --- |
| `:: Card _` | A **shape**. Each Card needs an integer HP. |
| `:: Guard ^Card` | A reusable **definition**. It supplies 4 HP. |
| `; c4 ^Guard` | A request for one live **instance**. It starts with 2 HP. Its sibling c1 starts with 4. |
| `:: Damaged ? …` | A **filter**. The matching IDs are c2, c4 and c5. No damaged flag is stored. |
| `MissingHP c4` | A **function**. The answer is 2 because the definition supplies 4 and the individual has 2. |

Each `.^` follows one declared parent. `^.HP` in the filter starts from its implicit subject. In the function, write `@card.^.HP` to start from the argument. Compare against a declared value only when that parent supplies one.

### Keep a subject or keep an answer

Continue with the same five copies.

```text
target : c4
health : target.HP
previous : @health
weakest : ^Damaged ?lowest HP
chosen : @weakest
weakest ?id
:preview Damage target 1
@health
Damage target 1
@health
@previous
weakest ?id
chosen ?id
MissingHP weakest
```

| Binding | Before and after preview | After Damage | What it keeps |
| --- | --- | --- | --- |
| `health` | 2 | 1 | A path to the HP field on c4 |
| `previous` | 2 | 2 | The integer read when you bound it |
| `weakest` | c2 | c4 | A selection evaluated again on each read |
| `chosen` | c2 | c2 | One identity whose fields remain live |

The last call returns 3. You passed the selected individual directly into a function. Rebind `target : c1` and try `health ?owner`. You still get c4. Strix retained the original subject when it bound `health`.

A `*` beside HP means the value differs from **this copy’s opening value**. Restoring c4 to 2 clears the mark even though its definition says 4. Capture an opening value before the first change when you need that number later.

### Read and write declarations

- Write one binding per line. Indent the contents of lists, inline records and annotations under their owner. Use whole-line `#` or `//` comments. Names are case-sensitive. A dot can be part of a name.
- `::` introduces a declaration. `;` requests a live instance in source. `; _ ^Guard` lets Strix choose the ID. At the prompt, `; c4` inspects a copy and `:new Guard` creates another from its defaults.
- `:` binds a name. A binding on a definition becomes an expectation for its realizations. Each copy must receive every required field through defaults or its own bindings. Use `^Integer` for signed 32-bit integers, `^Boolean` for true or false, `^String` for quoted text and `^Atom` for a bare name.
- A typed table such as `Counts` can map card definitions to copy counts. Indent `^Card : ^Integer` under `Counts :` for the schema. A value row such as `@Guard : 5` records the count. Each live copy still needs its own opening request. Overriding a table replaces it in full.
- A named row in an ordered collection can inherit a definition. Under `+ Abilities :`, write `Block : ^Ability` and indent its fields one level deeper. A nested field such as `Cost : ^Price` can itself contain `Coins : 2`. Use `@Guard.Abilities.Block` to address the whole row on Guard.
- `->` points to a function’s result type in its header and to the expression in its body. `-> _` asks Strix to infer the result. Inputs follow declaration order. A `;` on an input requires a live individual. `MissingHP c1` fails until c1 satisfies Damaged.
- Functions read values. An Action checks its target and proposes one or more mutations to fields on that subject. Separate them with `|` or write one per line under `change :`. They succeed or fail together. Supply the target first, then typed inputs in declaration order. Write `HP - amount` or `HP + amount` for an adjustment and `HP = value` for assignment. `==` tests equality. This example accepts signed amounts and has no floor. The [Strike example](#read-the-calculation) adds a policy.

For a sequence of actions write `+ change :`. Each row supplies one action or an ordered list. In the [tutorial project](../examples/tutorial/cards.strix), Repair restores 1 HP and RepairPair tries to do it twice.

```strix
:: Repair ^Action
    target : ^Damaged
    change : HP + 1

:: RepairPair ^Action
    target : ^Damaged
    + change :
        [Repair target]
        [Repair target]
```

Try `RepairPair c5` in a fresh tutorial session. The first repair would fill the last missing point, so the second would fail. Both steps are required. The entire request fails and `@c5.HP` still reads 3. To allow one repair when only one is needed, make the second row `S.attempt [Repair target]`.

### Compute a value

Open a fresh `./build/strix examples/tutorial`. Each player has a Ward that absorbs part of an incoming hit. The [Unblocked function](../examples/tutorial/protection.strix) calculates how many points get through.

```text
Unblocked South 5
:preview RaiseWard South 2
Unblocked South 5
RaiseWard South 2
Unblocked South 5
Unblocked South 1
```

The first two calculations both return **5**. The preview leaves the Ward unchanged. After raising it to 2, the same hit deals **3** points. A hit of 1 deals **0**. Unblocked calls Max to keep the result at or above zero.

```strix
:: Max -> ^Integer
    left : ^Integer
    right : ^Integer

    ->
        if : left > right
        then : left
        else : right
```

Call it as `Max 3 5` at the prompt. Inside a function, use parentheses for a compound argument such as `Max (points - player.Ward) 0`. Only the selected branch runs. A local binding is evaluated at most once per call, when used. For the same marks in different scopes see [Symbols](symbols.md).

### Print a value

Use `S.print` from the [Strix standard library](library.md) to see the result of an expression or a question. Try this complete file with `./build/strix example.strix`.

```strix
:: Double -> ^Integer
    x : ^Integer
    -> x * 2

S.print "Double five"
S.print Double 5
```

Inspection displays `Double five` and `10` on separate lines when the World opens. Use `S.write` to keep the next output on the same line, or `S.format "Double five is {}" (Double 5)` to build a string. Calling `Double` later returns the integer to its caller. The file's two lines of output run only at opening.

In the [tutorial](#explain-a-decision), `S.print @North.Life` shows North’s current Life. Use `S.print ? Heal` to list eligible targets. `S.print Heal South` is refused because Heal is an action. Printing a random selection leaves the next draw available to play.

## Ask a question

A leading `?` asks for an answer. With no condition it returns every live individual once. A suffix such as `?count` specifies the result you want. A binding names an answer for use in this World. A declaration names a rule that other declarations can require.

| In a fresh tutorial session | Use it to… |
| --- | --- |
| `? _.HP < 4` | Search across the World. Individuals without HP drop out of this comparison. |
| `low : ? _.HP < 4` | Keep the changing population. Read it with `@low`. |
| `:: Damaged ? ^Guard and _.HP < ^.HP` | Define membership in source. Start with a selector. Group alternatives as `^Guard and (a or b)`. |
| `? @c4.HP < 4` | Test one proposition and get a Boolean. |
| `^Card >> _.HP < 4 ?count` | Start with cards, keep those below 4 HP and count the three matches. |
| `^Card >> OwnerLife _ == 10` | Test each card with a function. The result contains c1 and c4 in source order. |
| `^Damaged ?lowest HP` | Select one individual by an integer field. The first in source order wins a tie. |
| `pick : low ?random` | Choose once from the population bound above. An empty draw fails and leaves an earlier binding intact. |

Use `?id` for the identity, `?type` or `?concept` for its definition, and `?has HP` to check for a field. On a field path, `?owner`, `?key` and `?value` return the holder, field name and current value. A zero or false value still exists. **Use `?count` to check whether a population is empty.** A comparison such as `? _.HP < 4` skips players because they have no HP field.

## Follow a relationship

Start a fresh `./build/strix examples/tutorial`. North owns c4 and South controls it. These two relationships can change independently.

```text
@c4.Owner.Life
OwnerLife c4
? @c4.Owner -> @North
? @c4.Controller -> @North
```

The path and the function both give **10**. The first test returns **true** and the second returns **false**.

Three statements in the [cards](../examples/tutorial/cards.strix), [players](../examples/tutorial/players.strix) and [links](../examples/tutorial/links.strix) files establish the path.

| Source | Meaning |
| --- | --- |
| `; Owner : ^Player` inside Card | Every Card needs one live Player as its owner. |
| `; North ^Player` | Request a Player with the ID North. |
| `@c4.Owner -> @North` | Establish which individual owns c4. |

A name alone establishes no association. Strix resolves the longest known identity first, so a declared ID such as `team.lead` can be a single starting point. Ask `? @c4.Owner -> _` to see the actual link. An ordinary binding such as `Owner : ^Player` would also allow a Player definition. For a relationship that can have several live destinations, use `Owner -> ^Player` and ask for the population.

### Leave part of the question open

| Prompt | Answer in this session |
| --- | --- |
| `? ^Card.Owner -> _` | The declared requirement, `^Player` |
| `? @c4.Owner -> @North` | True |
| `? @c4.Owner -> _` | North |
| `? _.Owner -> @North` | c1 and c4 |
| `? @c4._ -> @North` | The Owner link |
| `? _.Owner -> _` | Five rows preserving sources, relationship names and destinations |

Keep the leading `?` when asking. **Submitting `@c4.Owner -> @North` without it contributes a fact.** A reverse lookup follows the same fact. `<-` writes it in reverse order and `<->` establishes both directions.

### Change control and preserve ownership

```text
current : c4.Controller
chosen : @current
:preview ChangeControl c4 North
@current
ChangeControl c4 North
@current
@chosen
@c4.Owner
```

The preview leaves South in control. Applying the action makes `current` point to North. `chosen` still identifies South. Owner remains North throughout. [ChangeControl](../examples/tutorial/links.strix) takes a second live participant and replaces one relationship.

## Explain a decision

The same project contains two players with different amounts of Life. Start a fresh session.

```sh
./build/strix examples/tutorial
```

Start with [three declarations](../examples/tutorial/players.strix) that work together.

```strix
:: Vitality ^Filter
    is : ^Player
    Alive : Life > 0
    Critical : Life == 0
    Dead : Life < 0

:: Wounded ^Filter
    is : ^Alive
    where : Life < FullLife

:: Heal ^Action
    target : ^Wounded
    change : Life + 5
```

Each Player has exactly one Vitality outcome. Overlaps and gaps are errors. An outcome such as `Dead : else` can cover the remainder. Use a `where` and `else` chain for a first-passing decision. Use `target : ^Alive | ^Critical` to accept either state for one action.

```text
@Heal
@Heal.target
? @Heal.target -> _
@Heal North
VitalityOf South
:preview Hit South
@South.Life
Hit South
@South.Vitality
@Heal South
:relations South
```

1. `@Heal` follows the requirements. **May affect** lists dependencies. The declaration requires Wounded. The live question finds South. North already has full Life.
2. `VitalityOf South` returns `^Alive`. The preview predicts that South will leave Alive and Wounded. South’s stored Life still reads 5.
3. Hit writes 0 to Life. South now has `Vitality : ^Critical`. A function can read `subject.Vitality` directly. No action wrote that property.
4. Heal now fails because South fails Alive. The comparison with FullLife never runs. Critical is part of South’s current lineage. Hit and Revive can both target South.

Use `:log` to find the number beside `VitalityOf South`, then open that entry with `:log 5` if you ran exactly the lines above. The earlier observation still shows Alive and 5 Life after the hit. The preview entry includes predicted changes in membership. The applied action records its calculation and admission check. Looking up either entry leaves the position alone.

### Capture the context of a subject

Use `:context <address>` in either prompt. A leading `@` is optional. Open a fresh `./build/strix examples/tutorial` session and enter these lines in order.

```text
:context North.Life
:context Heal North
Hit North
:context North.Life
:context Heal North
:log 1
```

The first report connects North's 10 Life to the Integer requirement on Player and the value supplied when North opened. The first Heal check fails at Wounded. After the hit, the field report shows 5 and its opening value of 10. The second Heal check succeeds. Only `Hit North` changes the World. The last line retrieves the original report with 10 Life. Use `:log` to find its number in an existing session. The log keeps the most recent 256 inputs.

| Point at | What to look for |
| --- | --- |
| `:context North` | Current record, incoming relationships, memberships and actions, followed by declarations and the opening request when available. |
| `:context North.Vitality` | The selected outcome and the Life read that determined it. |
| `:context Wounded.where` | The `is` clause that supplies the implicit subject and the fields the predicate requires. |
| `:context RemainingLife` | The authored function, its signature, field requirements and direct references. |
| `:context Heal North` | The actual eligibility check, including the failed condition when applicable. Use `:preview Heal North` for a proposed change. |

Try `:context c4.HP` to trace one value through three levels. Card requires an Integer, Guard supplies 4 and the opening request for c4 supplies 2. The report keeps the field note and source locations. Compare `:describe HP` for the field declaration with `:context Guard` for the inherited fields and defaults.

**Required by** lists uses of a field on its model and ancestors. A satisfied type requirement says that the field fits that use. **Observed by** lists values read during a particular decision. A rule can require a field and skip reading it on a given branch.

Context comes from information still available at inspection time. A live binding such as `hp : North.Life` retains the field's location. After `saved : @hp`, `:context saved` can show the saved number and its type. To preserve the declaration and evidence too, run `:context hp` while they are available. The report stays in Inspection and creates no World binding.

### Read the calculation

Restart the tutorial for each column. Enter the lines from top to bottom.

| A target check and a cap | A request and an actual loss |
| --- | --- |
| `Restore South 3` | `RaiseWard South 2` |
| `:preview Heal South` | `:preview Strike South 9` |
| `:preview Restore South 5` | `@South.Life` |
| `@South.Life` | `Strike South 9` |

On the left South is at 8 of 10. Heal proposes **13**. Wounded checks Life before the addition. Restore proposes **10** because [Restorable](../examples/tutorial/protection.strix) limits the amount to what is missing. Both previews leave South at 8.

On the right South has 5 Life and 2 Ward. Of the 9 damage requested, 7 gets past Ward. The proposed Life is −2. The [Strata Universe](../universes/strata.strix) settles the loss at 0, so South actually loses **5**. A rule that rewards actual loss needs the final difference.

## Act on a selection

Open a fresh `./build/strix examples/tutorial`. Select the damaged cards and keep a copy of that list. Then choose the card with the least HP and repair it twice.

```text
damaged : ^Damaged
original : @damaged
@damaged
target : damaged ?lowest HP
chosen : @target
:preview RepairPair chosen
RepairPair chosen
@damaged
@original
target ?id
chosen ?id
```

The selection starts with c2, c4 and c5. Both c2 and c4 have 2 HP, so the first one, c2, wins the tie. RepairPair raises its HP to 4. The live selection now holds c4 and c5, while `original` keeps all three identities. The live minimum `target` points to c4. The captured identity `chosen` still points to c2.

Continue in the same session.

```text
:preview ^Damaged >> Repair
^Damaged ?count
^Damaged >> Repair
^Damaged ?count
```

The counts are **2** and **1**. The preview leaves both cards untouched. Applying the repair brings c5 to full health and leaves c4 at 3 HP.

A Boolean after `>>` filters. An action in the last position runs once per selected item. Strix fixes the list at the start. Each step sees earlier writes. An empty list does nothing. If any step fails, the entire command leaves the live World unchanged.

A range can supply a different amount to each step. Try `:preview 1 .. 3 >> Damage c1 _`. The three hits take c1 from 4 to 3, 1 and −2 in the preview. This action has no lower bound. The tutorial's Strike action demonstrates how to [stop a loss at zero](#read-the-calculation).

## Work on a project

| Opening method | What it loads |
| --- | --- |
| `./build/strix --show-project examples/tutorial/players.strix` | List the selected manifest, Universe and World files without opening a session. |
| `./build/strix examples/tutorial/players.strix` | The whole tutorial, just as if you opened its directory. |
| `./build/strix --no-universe examples/tutorial/players.strix` | A single World file with the native contracts. |
| `./build/strix --universe universes/strata.strix examples/tutorial/*.strix` | A Universe file followed by explicit World files. |
| `./build/strix examples/tutorial` | The project manifest, its selected Universe and the World files under the project root. |

For your own project put one `strix.project` at the root. For example, the tutorial folder sits directly under `examples/` and uses this manifest.

```strix
:: Tutorial ^Project
    Universe : "../../universes/strata.strix"
```

Omit the Universe line to keep the native contracts alone. The path is relative to the manifest and can name a file or directory. Strix reads the other `.strix` files recursively in sorted path order, skipping hidden entries, symlinks and nested projects. Folders introduce no namespaces. Keep scratch copies outside the project.

Run `strix` or `strix --show-project` from a subdirectory to find the nearest `strix.project`. The CLI, browser and [Neovim integration](../nvim/README.md) use the same rules. To choose the exact files yourself, pass two or more World files or use either Universe flag.

For independent Worlds in the same folder, put a `strix.workspace` outside any directory project. Its paths are relative to the workspace. For example, these two Worlds share rules and have their own sources.

```strix
:: North ^Project
    Universe : "rules.strix"
    Source : "north.strix"
    Source : "north-cards.strix"

:: South ^Project
    Universe : "rules.strix"
    Source : "south.strix"
```

Run `strix north-cards.strix` to open both North files. Strix checks the nearest workspace and asks for a member file if a directory matches several groups. A World source can belong to one group. An unlisted source runs on its own.

A group can consist entirely of Universe files. From the Strix root,
`strix --show-project .` lists the two files in the [Contracts workspace](../strix.workspace).
Open either file to inspect both sets of declarations without loading a World
project. Ask `@CollectionPolicy` for the native shape and `@Zones` for Strata's
[collection vocabulary](specification.md#84-ordered-membership).

### Choose what a Universe supplies

Inspect `@Filter`, `@Action` and `@Invariant` in any of these Worlds. See [diagnostics and guarantees](diagnostics.md) for a working example. The [native declarations](../src/language/native.strix) give a Filter an `is` source and a `where` test. They give an Action a `target` and a `change`. Inspect `@Loss` in the tutorial to see how a Universe adds a reusable rule for settling a proposed change.

```strix
:: Loss _
    target : ^Selector
    change : ^Mutation
    settle : @Loss.Settle
```

This is an excerpt from [Strata](../universes/strata.strix). Keep the contract and its policy function in the Universe. Use `:: Strike ^Loss` in the World. Strix recognizes the clause types. Pair a `^Selector` with a `^Predicate` for membership or a `^Mutation` for a write. The integer policy receives the current and proposed values and returns the final value. Use `@Loss.Settle` to inspect the calculation.

### Generate an opening

Save this example as `grid.strix` and open it with `./build/strix grid.strix`. The size of the board determines how many cells Strix creates.

```strix
:: Dimensions _
    Width : ^Integer
    Height : ^Integer

:: Board ^Dimensions
    Width : 4
    Height : 3

:: Cell _
    X : ^Integer
    Y : ^Integer

; {X:A}{Y} ^Cell
    X : 1 .. @Board.Width
    Y : 1 .. @Board.Height
```

This creates 12 cells, A1 through D3. The first range varies fastest. `{X:A}` maps 1–26 to A–Z. Use `; _ ^Cell` for generated IDs instead. Ranges include an endpoint when the step lands on it. `6 .. 1 step -2` gives 6, 4, 2. Each range and each expanded opening has a limit of 100,000 items.

Range bounds in opening fields can read integer defaults before instances exist. World bindings go before a file’s first declaration. For example, put `topRow : ^Cell >> _.Y == 1` at the start of this file and enter `topRow ?count` at the prompt to get 4. These bindings run in source order after the declared instances open. Pass subjects to functions as arguments. Prompt bindings do not become function locals.

### Work with missing declarations

```sh
./build/strix tests/fixtures/discovery/sentry.strix tests/fixtures/discovery/target.strix
```

```text
:issues
@Operative
TargetOf tower
? Operative
Recharge tower
:load tests/fixtures/discovery/operative.strix
:issues
@tower.Charge
tower.Ability scout
@scout.Morale
```

Strix Discovery can infer that Operative needs integer Morale and Movement before the definition arrives. TargetOf can return `@Operative`, but selecting Operatives reports an undefined name. Recharge works independently. After loading, the tower still has 3 Charge. Its assigned ability resolves to Suppress and lowers the scout’s Morale from 8 to 5.

`:load` adds one file and retries pending openings. A pending ID is reserved and absent from `?`. A failed addition leaves the current World intact. Restart to replace a declaration, rescan the project or repeat the opening.

## Troubleshooting

| What you see | What to check |
| --- | --- |
| `(none)` or `[0]` | Check the field spelling and source population. Try a typed source such as `^Card >> _.HP < 4`. Run `:issues` for unresolved requirements. |
| A rule admits the target but the command fails | Preview the full command with its inputs and actor. A target check alone cannot settle arithmetic, control, occupancy or capacity. |
| A population where one ID was expected | Use `?lowest HP` or `?random` for one member. Use `>>` for all of them. |
| An unexpected value after a change | Compare `@target.HP`, `@target.^.HP` and any scalar you captured. Use `; id` to inspect a live copy when its name also denotes a definition. |
| A tutorial rule is missing | Use `:help world` to check which rules are loaded. Opening a single file can leave out declarations supplied by other files in the project. |
| You need the evidence for a previous command | `:log` lists up to 256 inputs newest first. For entry 7, type `:log 7`. Preview and execution have separate entries. Reading an entry does not execute it. |
| You want to reopen a position | `:state` prints instance records. For ordinary records, load them with their definitions in place of the original openings. The imported values become the new baseline. Session bindings, history and ordered zone membership need separate handling. |

[Find help](#find-help) · [Quick reference](syntax.md) · [Standard library](library.md) · [Browser controls](#use-strix-inspection)
