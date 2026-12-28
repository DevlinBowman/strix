# External values, ordered collections and annotations

[Symbol library](symbols.md) · [Quick reference](syntax.md) · [Working example](../tests/fixtures/annotations/encounter.strix)

Start the example from the Strix checkout.

```sh
./build/strix tests/fixtures/annotations/encounter.strix
```

South is a Scout with 10 Life. The Scout’s description comes from a file. The author has marked two fields for balance review and supplied three amounts of damage in order.

| Try at the prompt | What to look for |
| --- | --- |
| `@Scout` | The authored definition, including the external source and editorial notes. |
| `@South.Description` | The captured text. |
| `? %Balance` | Two addresses, `@Player.Life` and `@Scout.Hits`. |
| `? %Desert and %Review` | The Scout definition. |
| `? ^Player and %Desert` | South, the live Scout. |
| `@Scout.%Review` | The value of the Review tag. |
| `@Player.Life.-Reason` | The author's explanation of this field. |
| `@South.-CurrentLife` | 10, read through a note pointing to `@South.Life`. |
| `:preview South.Hits >> Damage South _` | Three proposed hits, leaving South at 10. |
| `South.Hits >> Damage South _` | Damage of 3, then 2, then 1. |
| `@South.-CurrentLife` | 4. The note still points to the same field. |
| `:state` | The captured text, ordered values and changed Life. Tags and notes stay in Inspection. |

## `$` · From outside

For a quick file test, run `strix encounter.strix` from [tests/fixtures/annotations](../tests/fixtures/annotations). Enter these lines at the prompt.

```strix
$text."arrival.txt"
saved : $text."arrival.txt"
@saved
```

The first line prints the file immediately without creating a binding. The second captures its contents under a name. If you edit and save the file, submitting `$text."arrival.txt"` again reads the new contents. `@saved` still shows the old contents. When starting from the checkout root instead, use `$text."tests/fixtures/annotations/arrival.txt"` at the prompt.

To operate on the captured string, try `S.string.split (S.string.trim saved) ", " >> S.print _`. The [standard library example](library.md) also shows how to reuse the ordered result.

Inside a source file, use the same operand on a field.

```strix
Description : $text."arrival.txt"
```

The reader takes a snapshot of the file contents including trailing newlines. A source file resolves relative paths inside its own directory. An interactive binding such as `message : $text."tests/fixtures/annotations/arrival.txt"` uses the working directory. The built-in reader rejects absolute paths, escapes through parent directories or symlinks, nonregular files and NUL bytes.

A host can supply more sources when reading a document. Each provider receives the key and the source location. A provider returns a string, signed 32-bit integer or Boolean. The reader treats returned strings as literal data, including any quotes, dollar signs or apparent declarations. Quotes around a key allow spaces and punctuation.

```cpp
strix::Providers providers;
providers["match"] = [](const std::string& key, const strix::Source& at) -> strix::ExternalValue {
    if (key == "round") return 3;
    at.fail("unknown match setting " + key);
};

auto document = strix::readFiles({"encounter.strix"}, providers);
```

Use `$match.round` where an integer belongs. Each distinct provider and key is captured once per source document. Reading the file again makes a fresh capture. Reusing the parsed document, previewing, extending a running World or inspecting a value does not call the source again. A binding retains its authored spelling in `original` when it contains an external operand. Only `text` ships with the command. The host decides what other systems it exposes.

## `+` · Combine in order

In an expression, `+` adds integers, joins strings or extends an ordered collection. Each entry between pipes occupies one position. A collection in one of those positions stays together.

```strix
+ a : 1 | 2
+ b : 3 | 4
+ groups : a | b
```

| Expression | Result | Count |
| --- | --- | --- |
| `a + b` | `1 \| 2 \| 3 \| 4` | 4 |
| `a + 3` | `1 \| 2 \| 3` | 3 |
| `a + +(b)` | `1 \| 2 \| +(3 \| 4)` | 3 |
| `+(a \| b)` or `groups` | `+(1 \| 2) \| +(3 \| 4)` | 2 |
| `+()` | Empty collection | 0 |

`+(b)` builds a one-item collection containing `b`. Joining it to `a` adds exactly that item. The same rule works at any depth. `groups.2.-1` reads `4`, and `groups >> S.print _` prints one group per line. The operands keep their original values. Try the [runnable example](../tests/fixtures/annotations/combine.strix).

These forms supply the same three entries.

```strix
+ Hits : 3 | 2 | 1
```

```strix
+ Hits :
    3
    2
    1
```

Use `+ Hits : ^Integer` to require a collection of integers on a definition. Use `+` again when supplying or replacing the whole collection. An empty block supplies zero entries. A direct collection without a declared element type accepts scalars, references and nested ordered values. Quotes preserve a literal pipe. A repeated value occupies a new position every time.

Ordered bindings work before the first header, on data definitions and instances, and as named data on rules. Use `#items`, `?random`, `>>` and ordinary addresses. Scalar filtering expects a common item type. Collections of live IDs also support membership tests and `?lowest`. A final action in a prompt pipeline uses the existing ordered, atomic execution path. A collection on an Action is data. It never schedules an invocation by itself.

In C++, `get<Ordered>(fields, "Hits")` returns the stored sequence. A `Nested` entry holds an immutable ordered value. Ranges continue to return `NumberList` and live population filters return `InstanceList`.

## `-` · About this, and `%` · Filed under

Start a metadata declaration on its own line and leave a space after `-`. Use the compact address `@Scout.-Reason` to read the note. Write a single prefix to give several entries the same owner. Pipes inside paired single or double quotes stay in the value.

```strix
:: Scout ^Player
    % Desert | Review : 'Check opening damage' | Ready
    - Message : $text."arrival.txt" | Reason : "Day | night"
```

Ask `? %Desert and %Review` for the tagged address. Read `@Scout.%Review` for its message or `@Scout.-Reason` for the entire string `Day | night`. Each entry has the same meaning as a separate line with the same prefix and indentation.

```strix
:: Player _
    % Character
    Life : ^Integer
        - Reason : "Track each player's remaining health."
        % Balance
```

Align a note with the declaration's fields to annotate the declaration. Indent it under a binding or link to annotate that member. The example attaches Character to Player and Balance to Player.Life. Metadata takes a value. A tag can stand alone or carry a value. A bare tag reads as true. A note can carry a quoted message or a reference such as `- CurrentLife : @South.Life`. Only a read of that note follows its reference. No message prints automatically.

A tag-only question searches directly tagged addresses. Combine tag names with `and`, `or`, `not` and parentheses. Add `?count` to count the matches. A question containing both a tag and a selector searches live individuals, considering tags on each individual and its declared ancestry. A tag on a field never classifies its owner. The resulting addresses are for inspection. Tags cannot admit an action, alter a rule or become a native field.

### Read a note from a live copy

An explicit address looks first on the copy or field, then on the declaring type and its parents. When the field points to another object, its own notes take precedence over notes on that object. For example, `@South.Life.-Reason` reads the explanation on `Player.Life`. Use Tab after `.-` or `.%` to complete a key.

In the [card tutorial](../examples/tutorial/cards.strix), `@c4.HP.-Meaning` and `@Guard.HP.-Meaning` both find the note on `Card.HP`. The two fields have different values. The note explains what they measure. These lookups leave the tag index and `:state` unchanged.

Hosts linking `strix_inspection` can include [inspection/annotations.hpp](../src/inspection/annotations.hpp).

```cpp
auto notes = strix::inspection::annotations(world);
auto reason = strix::inspection::annotation(world, "Player.Life.-Reason");
auto fields = strix::inspection::tagged(world, "%Balance");
auto players = strix::inspection::tagged(world, "^Player and %Desert");
```

The first call returns every attachment with its source location, owner path, mark, key and value spelling. The second resolves one value. If several distinct values occupy the same address, use the attachment list to distinguish them by source. Tag queries return each matching path once.
