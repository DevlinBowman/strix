# Strix quick reference

[User’s manual](manual.md) · [Standard library](library.md) · [Symbols](symbols.md)

## Keywords and source syntax

`:` binds a name. Write one binding per line. Use `#` or `//` for whole-line comments. Names are case-sensitive. Start each segment with an ASCII letter, then use letters, digits or `_`. A centered dot separates examples here.

| Declarations and values | How to read the form |
| --- | --- |
| `:: Card _` · `:: Guard ^Card` | `::` declares a definition. `_` means no parent here. |
| `; c4 ^Guard` · `; _ ^Guard` | Open an instance with a given ID or an automatic ID. |
| `HP : ^Integer` · `HP : 4` | Require a signed 32-bit integer or supply its value. |
| `^Boolean` · `^String` · `^Atom` | `true` or `false`, quoted text `"Right"`, bare name `Right`. |
| `Description : $text."arrival.txt"` | Capture a text file relative to the source file. |
| `+ Hits : ^Integer` · `+ Hits : 3 \| 2 \| 1` | Require integers or supply an ordered collection. An indented block after an empty colon also works. |
| `+ Abilities :` then `Block : ^Ability` | Name an ordered row on a definition. Indent its fields below it or use an existing reference as the whole row. |
| `Cost : ^Price` then `Coins : 2` | Indent the value under the typed field to define a nested record. |
| `% Ranked \| Review : 'Check damage'` · `- Reason : "Balance" \| Cost : 2` | Separate annotations with a pipe. Indent under a binding to annotate that binding. |
| `Counts :` then `^Card : ^Integer` | Table schema. A value row looks like `@Guard : 5`. |
| `; {X:A}{Y} ^Cell` · `X : 1 .. 4` | With `Y : 1 .. 3`, generate A1 to D3. X varies fastest. |
| `:: Game ^Project` · `Universe : "u.strix"` | Manifest header and optional path in `strix.project`. |

| Names, paths and relationships | What the symbols mean |
| --- | --- |
| `^Card` · `@c4` · `@c4.HP` | Concept, individual, field. Longest known name wins. |
| `@c4.^.HP` · `^.HP` | Follow one declared parent from c4 or the current subject. |
| `Owner : ^Player` · `; Owner : ^Player` | One Player reference. Prefix `;` to require a live individual. |
| `Owner -> ^Player` · `^Card.Owner -> ^Player` | One or more live Players. The second form names the source type. |
| `@c4.Owner -> @North` · `@North <- @c4.Owner` | Both add the same fact. `<->` establishes both directions. |

| Functions and expressions | How to read a function |
| --- | --- |
| `if` `then` `else` · `and` `or` `not` · `true` `false` | Conditional clauses, Boolean operators and literals. |
| `^Strix` · `S` · `S.string` | Browse the [standard library](library.md). Other modules are `S.math`, `S.collection`, `S.convert` and `S.pattern`. |
| `S.string.split "one,two" "," >> S.print _` | Split into an ordered collection and print each item on a separate line. |
| `@items.1` · `@items.(i + 1)` · `@items.-1` | Read the first, next or last position. A named sequence also accepts `items.-1` for the last item and `items.(1 .. -2)` for everything preceding it. |
| `@text.(1 .. 3)` · `@items.(1 .. -2)` · `@items.(-1 .. 1)` | Take the first three characters, omit the last item or reverse the collection. Both endpoints are included. [Working example](../tests/fixtures/annotations/positions.strix). |
| `a + b` · `a + +(b)` | Join two ordered collections or append `b` as one group. Integers add and strings concatenate. |
| `+()` · `+(a \| b)` | Construct an empty collection or a pair. Each expression supplies one entry. |
| `#items` · `#@South.Hits` · `#text` | Count ordered entries or Unicode code points. At the prompt, `#^Player` counts a selection. |
| `S.print "Hello"` · `S.print 2 + 3` · `S.print ^Player ?count` | [Inspect a value](manual.md#print-a-value) at the prompt or once when a file opens. `S.write` omits the final newline. |
| `S.print S.format "Total {}" (S.math.sum hits)` | Insert the sum of an ordered collection into a string. |
| `S.pattern.matches text "[0-9]+" >> S.print _` | Print each run of digits in source order. |
| `:: Max -> ^Integer` · `-> _` · `->` | Declare the result type or leave it open with either shorter form. |
| `x : ^Integer` · `x : _` · `; x : ^Alive` | Typed, inferred or live input. Arguments follow declaration order. |
| `delta : x - y` · `-> Max delta 0` | Bind a local. Return a value with `->`. |
| `->` then `if : x > y` · `then : x` · `else : y` | Four lines, in this order. Only the selected branch runs. |
| `Max (x - y) 0` · `Double (-3)` | Group compound arguments. Calls bind before arithmetic. |
| `- not`, `* / %`, `+ -`, tests, `and`, `or` | Tightest first. Tests use `== != < <= > >=`. Logic short-circuits. |

| Rules and Universe vocabulary | Where each word gets its meaning |
| --- | --- |
| `:: Low ? ^Card and _.HP < 3` | Named filter. Start with one selector. Group `or` inside parentheses. |
| `:: Low ^Filter` · `is : ^Card` · `where : HP < 3` | Same test on three lines. `is` selects and `where` tests. |
| `Alive : Life > 0` · `Dead : else` | Peer outcomes require exactly one match. `else` covers the rest. |
| `where : Life > 0` · `else : Dead` | Ordered alternative. The first passing test wins. |
| `:: Hit ^Action` · `target : ^Alive` | Use `target : ^Alive \| ^Critical` to allow either. |
| `change : Life - 5` · `change : Life = 1` | Adjust with `+` or `-`. Assign with `=`. Compare with `==`. |
| `change : X = Y \| Y = -X` | One proposal. Use one row per field under `change :` or separate the mutations inline. Every row reads the original state. |
| `+ change :` then `[Repair target]` | Evaluate one action or a list per row. Apply in order. A refusal rolls back required steps. |
| `S.attempt [Repair target]` · `S.first options` | In an ordered change, skip refused actions individually or take the first acceptable alternative. |
| `^Selector` with `^Predicate` or `^Mutation` | Universe types give meaning to `is` and `where` or `target` and `change`. |
| `^Exclusion` · `from` · `unless` · `keeps` | Strata removes excluded subjects using its Boolean policy. |
| `^Loss` · `^Gain` · `settle` | Loss stops at zero. Gain blocks decreases. Both use `settle`. |

## Questions and commands

From the checkout, run `./build/strix examples/tutorial` for the player, card and relationship examples. The [tutorial](manual.md#which-cards-need-repair) explains the opening values. Examples with tags or ordered items assume the corresponding fields and annotations.

| Inspect or select | What comes back |
| --- | --- |
| `; South` · `; South Life` · `@South.Life` | Live record, one field, current value. `*` marks a change since opening. |
| `@Heal` · `@Heal South` · `VitalityOf South` | Rule definition, eligibility trace, function result. |
| `?` · `? Alive` · `? ^Alive` · `^Alive` | All live IDs, detailed matches, then two compact forms. |
| `$text."tests/fixtures/annotations/arrival.txt"` | Read and print a file relative to the prompt's working directory. |
| `? %Balance` · `? ^Player and %Ranked` | Inspect tagged addresses, or live Players carrying a Ranked tag directly or through their declared types. |
| `@Player.Life.-Reason` · `@Scout.%Review` | Read an attached note or tag value. |
| `? Heal` · `? @Heal.target -> _` | Eligible targets. `@Heal.target` alone shows the declared selector. |
| `? @South.Life < 10` · `? _.Life < 10` | Test South or find matching subjects. `_` is the candidate. |
| `^Card >> _.HP < 4 ?count` | Filter from left to right, then count. Three cards start below 4 HP. |
| `6 .. 1 step -2` · `1 .. 5 >> _ % 2 == 0` | Descend by two (6, 4, 2) or keep the even numbers (2, 4). |

| Bind a name or add one result suffix | What the answer retains |
| --- | --- |
| `hp : South.Life` · `before : @hp` · `@before` | Keep a live path, capture its value, read the saved number. |
| `team : ^Alive` · `fixed : @team` | Changing membership or fixed IDs. Their fields stay live. |
| `South ?id` · `South ?type` · `South ?concept` | Identity, then two spellings for the individual’s definition. |
| `South ?has Life` · `South.Life ?exists` | Field present or value available. Zero and false both exist. |
| `hp ?owner` · `hp ?key` · `hp ?value` | The holder, the field name as an atom, the current value. |
| `team ?count` · `pick : team ?random` | Test size with `?count`. Draw once from a nonempty group. |
| `low : team ?lowest Life` | Recompute the minimum on read. The first tied member wins. |
| `saved : @(team ?lowest Life)` | Fix the ID now. Its fields can still change. |

| Ask about a link | Keep the leading question mark. Omitting it can add a fact. |
| --- | --- |
| `? @c4.Owner -> @North` · `? ^Card.Owner -> _` | Test a specific link or read the required type. |
| `? @c4.Owner -> _` · `? _.Owner -> @North` | Find owners of c4 or individuals owned by North. |
| `? @c4._ -> @North` · `? _.Owner -> _` | Find connecting relations or list all Owner facts. |

| Run an operation or manage a session | Effect |
| --- | --- |
| `proposal : [Heal @South]` · `? proposal` | Keep a request and check whether it would succeed. |
| `proposal => @South.Life` · `! proposal` | Read Life in a preview, then perform the stored request. |
| `:help` · `:help manual` · `:help world` | [Find help](manual.md#find-help) on commands, language topics and names in the current project. |
| `:preview Hit South` · `Hit South` | Preview without applying, then apply. Target precedes extra inputs. |
| `1 .. 3 >> Damage c1 _` | Run the final action for each number. A refusal cancels the batch. |
| `:relations South` · `:state` | Show connections or print current records. |
| `:context North.Life` · `:context @Heal` · `:context Heal North` | [Capture context](manual.md#capture-the-context-of-a-subject) for an address or check a rule against an individual. The session log keeps the report. |
| `:describe +` · `:describe @Hit` · `:describe #items == 0` | [Compare a mark's meanings or read a declaration or expression in English](symbols.md#ask-strix-to-read-a-form). |
| `:issues` · `:load more.strix` · `:new Player` | List problems, add a file or open a copy if defaults suffice. |
| `:log` · `:log 3` · `:browse` · `quit` | List inputs, inspect entry 3, open Inspection, leave the prompt. |
| `strix [path]` · `strix --show-project [path]` | Find the project containing a directory or file. Omit the path for the current directory. `--show-project` lists the selected inputs without running them. |
| `browse` · `--universe u.strix` · `--no-universe` | Put `browse` first after `strix`. Follow either flag form with explicit World files to bypass discovery. |
| `w u i a e c t` · `/` · `?` · `:` · `q` | World, Universe, Instances, Actions, Issues, Collections, Input log. Then search, help, prompt and exit. |
| `j k` · `Enter` · `Space` · `p` · `y` · `Esc` | Move, follow, inspect, preview, apply or cancel. |
