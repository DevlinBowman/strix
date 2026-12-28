# Strix standard library

Type `^Strix` or `S` at the prompt to list native operations. Use `S.string` to browse the string module or `@S.string.split` to inspect one signature. The full inspection addresses are `@Strix` and `@Strix.string.split`. The names `^Strix.string.split` and `S.string.split` resolve to the same operation.

These names are available wherever Strix runs, like `^Integer` and `^Boolean`. They require no import, Universe declaration or live instance. In Neovim, type `S.` for completion, use `K` on a call to inspect its signature, and use `gd` to visit the native declaration.

Strix can inspect the same registry as data. Ask `? @Strix.math._ -> _` for the module's bindings or `? ^S.math.max._ -> _` for the ordered inputs and result.

## Try the modules together

Run `./build/strix tests/fixtures/annotations/standard.strix` to open the [report example](../tests/fixtures/annotations/standard.strix). The prompt accepts these calls in that session.

```strix
S.print S.format "Damage {}" (S.math.sum hits)
S.collection.sort (S.collection.unique hits) >> S.print _
S.print S.string.join (S.pattern.matches arrival "[A-Z][a-z]+") ", "
S.print S.convert.integer "42"
```

Type a module name such as `S.math` to list its signatures. `+ ^Integer` means an ordered collection of integers. In a library signature, `+ _` accepts an ordered collection with an open item type.

## Read a file and print one phrase per line

Run the [working example](../tests/fixtures/annotations/library.strix) from the checkout.

```sh
./build/strix tests/fixtures/annotations/library.strix
```

```strix
arrival : $text.'arrival.txt'
phrases : S.string.split (S.string.trim arrival) ", "

phrases >> S.print _
^Strix.print phrases ?count
```

```text
Beyond the dunes
a scout calls out
"Who's there?"
3
```

The capture preserves the entire file. `trim` removes the final newline from the copy passed to `split`. The delimiter includes a space, so each phrase starts at the left margin. The original `arrival` is still available. The final two lines iterate over the collection and show its size.

For the same operation directly at the prompt, start Strix in the directory containing the text file.

```strix
S.string.split (S.string.trim $text.'arrival.txt') ", " >> S.print _
```

Use `S.string.split arrival "'"` to split on an apostrophe. To replace commas with newlines in a single string, use `S.print S.string.replace arrival "," "\n"`.

## Strings

| Call | Result |
| --- | --- |
| `S.string.split text delimiter` | `+ ^String` in source order. Each literal match ends a piece. Adjacent, leading and trailing delimiters preserve empty pieces. The limit is 100,000 pieces. |
| `S.string.join items delimiter` | A `^String` with the delimiter between consecutive strings. An empty collection gives `""`. |
| `S.string.replace text search replacement` | A `^String` with each nonoverlapping literal match replaced from left to right. |
| `S.string.contains text search` | A `^Boolean` indicating whether the exact substring occurs. |
| `S.string.trim text` | A `^String` with surrounding ASCII whitespace removed. |
| `S.string.length text` | The `^Integer` count of Unicode code points. Invalid UTF-8 raises an error. |
| `S.string.find text search` | One-based position of the first literal match in Unicode code points. Return 0 for no match. |
| `S.string.upper text` · `S.string.lower text` | Apply Unicode simple case mapping to each code point. These operations are locale independent. |

Splitting and replacement require a nonempty delimiter or search string. The operations treat quotes inside the data as ordinary characters. For example, a comma inside quoted text also splits a piece.

## Collections

Use ordered bindings, named ranges, selected live IDs or the result of an operation such as `S.string.split`. Positions start at 1. Each transformation produces a new result and preserves the source.

| Call | Result |
| --- | --- |
| `S.collection.first items` · `S.collection.last items` | First or last item. An empty collection raises an error. |
| `S.collection.at items index` | One item at a valid position. |
| `S.collection.slice items index count` | Up to `count` items starting at `index`. The count must be nonnegative. Starting one past the end gives an empty collection. |
| `S.collection.append items item` | The original sequence followed by one scalar. The result can have at most 100,000 entries. |
| `S.collection.reverse items` | Items in reverse order. |
| `S.collection.sort items` | Stable ascending order. Values must have the same scalar kind. Strings use byte order. Identities and references sort by name. |
| `S.collection.unique items` | Keep each distinct value at its first position. A Boolean and an integer are distinct. |

## Integer math

| Call | Result |
| --- | --- |
| `S.math.abs number` | Absolute value. |
| `S.math.min number other` · `S.math.max number other` | Smaller or larger of two integers. |
| `S.math.clamp number low high` | The nearest value inside the inclusive bounds. Reversed bounds raise an error. |
| `S.math.round numerator denominator` | Divide and round to the nearest integer. A zero denominator raises an error. |
| `S.math.sum numbers` | Sum of the integers. An empty collection sums to 0. |
| `S.math.average numbers` | Rounded arithmetic mean. The collection must be nonempty. |

Rounding ties go away from zero. `S.math.round -5 2` returns -3. The ordinary division operator still truncates toward zero. Intermediates use wider integers and results must fit a signed 32-bit integer.

## Conversion

| Call | Result |
| --- | --- |
| `S.convert.string value` | Scalar text. Booleans use `true` and `false`. Atoms, references and live IDs use their names. |
| `S.convert.integer value` | An integer, an exact signed decimal string converted to an integer, or a Boolean converted to 1 or 0. |
| `S.convert.boolean value` | Accept `true`, `false`, 1, 0 or the equivalent case-sensitive string. Other inputs raise an error. |

## Patterns

The pattern module uses RE2 regular expressions. Supply the text first. A Strix string consumes one level of backslash escaping, so write `"\\d+"` for a run of digits. Character classes such as `"[0-9]+"` need no extra escaping.

| Call | Result |
| --- | --- |
| `S.pattern.match text pattern` | Whether the pattern occurs anywhere. Use `^` and `$` inside the pattern to anchor it. |
| `S.pattern.matches text pattern` | Ordered, nonoverlapping matches. A zero-width match advances by a Unicode code point. The limit is 100,000 matches. |
| `S.pattern.capture text pattern` | Capture groups from the first match, in order. With no groups, return the whole first match. No match gives an empty collection. |
| `S.pattern.substitute text pattern replacement` | Replace all nonoverlapping matches. A replacement can refer to capture groups. |

```strix
S.pattern.capture "item:9" "([A-Za-z]+):([0-9]+)" >> S.print _
S.print S.pattern.substitute "item:9" "([A-Za-z]+):([0-9]+)" "\\2 for \\1"
```

The first line prints `item` and `9` separately. The second prints `9 for item`.

## Output and formatting

| Call | Result |
| --- | --- |
| `S.format template value` | A string. Fill each `{}` with one scalar, or pass a collection to fill placeholders in order. Double braces `{{` and `}}` give literal braces. Counts must agree. |
| `S.print value` | Display a read, expression or query and append a newline. |
| `S.write value` | Display the value without appending a newline. |

`S.format` can be nested or bound. Both output operations are terminal. Use `items >> S.print _` for one line per item or `items >> S.write _` for consecutive output.

## Reuse an ordered result

```strix
:: Phrases -> + ^String
    text : ^String
    -> S.string.split (S.string.trim text) ", "

:: Sentence -> ^String
    + parts : ^String
    -> S.string.join parts ", "

S.print Sentence (Phrases "one, two, three")
Phrases "red, blue, red" >> _ == "red" >> S.print _
```

A call can supply an argument to another function, a binding, or the input to an iterator. `>>` applies the next step to each item. In the last line the predicate keeps both occurrences of `red`, so the terminal operation prints two lines.

Inspection runs output statements after loading the World and resolving its bindings. An output statement cannot invoke a World action or consume the World's next random draw. The former bare `print` spelling has been removed.

The [native registry](../library/standard/library.cpp) supplies names, argument types, results and source locations. The [implementation modules](../library/standard/) share this contract. C++ hosts can use `World::callValue` for ordered inputs and results, or `World::call` for scalar calls.
