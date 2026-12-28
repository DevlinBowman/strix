# Strix in Strix

The [Strix compiler](interpret.strix) reads its own [project](strix.project),
compiles functions into slot graphs, [infers their types](linker/inference.strix)
and [checks their dependencies](linker/discovery.strix). Its output can seed
the next build. The bootstrap tool executes linked graphs on the native engine.
The Strix evaluator can also run the compiler and interpreter as guest programs.

## Build and check the compiler

From the repository root, use the standalone build under `selfhost/`.

```sh
cmake -S selfhost -B selfhost/build -DCMAKE_BUILD_TYPE=Release
cmake --build selfhost/build --target strix-bootstrap --parallel 4
selfhost/build/strix-bootstrap check
ctest --test-dir selfhost/build --output-on-failure
```

1. The [seed tool](tool/seed.cpp) starts with the [C++ compiler](tool/native.cpp)
   by default. The resulting Strix compiler reads each module and links the
   complete source set. The tool stores its typed rows in `build/compiler.inc`.
2. The [loader](tool/graph.cpp) checks the shape of those rows and translates
   one-based slots into the engine's zero-based slots. It copies the inferred
   types and registers the function names in an isolated execution context.
3. `check` rebuilds the compiler with the embedded image and checks every
   row for equality. It separately [compares](tool/compare.cpp) signatures,
   input flags, node types, operands, indirect calls and result slots against
   the native compiler.

Rebuild the target after editing the compiler. The ordinary C++ project build
does not depend on this tool. The build directory holds all generated data.

## Bootstrap from a previous image

Use a separate build directory to keep the seed fixed while editing the
compiler. Supply a trusted, locally generated image because the loader includes
it as C++ data. The seed must understand the language used by the new sources.

```sh
cmake -S selfhost -B selfhost/build/next -DCMAKE_BUILD_TYPE=Release \
    -DSTRIX_SEED_IMAGE="$PWD/selfhost/build/compiler.inc"
cmake --build selfhost/build/next --target strix-rebuild-check --parallel 4
ctest --test-dir selfhost/build/next -R '^standalone_rebuild$' --output-on-failure
cmp selfhost/build/compiler.inc selfhost/build/next/compiler.inc
```

The [standalone check](checks/rebuild.cpp) links only the image, loader,
project reader, interpreter and shared language library. It rebuilds the
compiler, checks that the result is stable and uses that generation to
compile and run `AdjustReading 20`. The answer must be `42`. The final
`cmp` checks byte equality between generations when using unchanged sources
at the same paths. Skip that comparison after editing the compiler.

## Run or compare a program

```sh
selfhost/build/strix-bootstrap run selfhost/checks/span.strix 'Span +(8 | 13 | 3)'
selfhost/build/strix-bootstrap run tests/fixtures/functions/numbers.strix 'Factorial 12'
selfhost/build/strix-bootstrap run '(1 + 2) * 3'
selfhost/build/strix-bootstrap check selfhost/checks/span.strix selfhost/checks/collections.strix
```

The first three commands print `5`, `479001600` and `9`. The last compares a
pair of source files with the C++ compiler. A different slot layout can fail
this strict comparison even when the two functions return the same answer.

`run` loads the embedded compiler, compiles and links the supplied files
and final expression in Strix, then executes the graph. The user program sees
its own functions and the standard library. The compiler has its own catalog.
Compiling the inputs still costs time on every invocation. Once linked, each
call uses the same engine as a function compiled by the C++ reader.

## Inspect a graph

`ParseSource` produces syntax. `CompileProgram` lowers it to a program, and
`ReadProgram` combines both steps. A program contains a name-sorted table of
functions. Each function row holds its name, parameter rows, instructions,
result contract, result slot, declaration line and source path.

For `Twice` in [slots.strix](checks/slots.strix), the input `value` occupies
slot 1. The expression `value + value` emits one instruction, stored in slot 2.

```strix
+("binary" | "+" | +(1 | 1))
```

Both operands refer to slot 1. The compiler reserves local slots before
compiling initializers, so forward references and branch shadowing survive
compilation. A local initializer runs only on first use in each call.

## Check a program in Strix

At the `./build/strix selfhost` prompt, an open input can acquire a type
from a function in another file.

```strix
front : ReadUnit "front.strix" ":: Front -> _\nx : _\n-> Tail x"
tail : ReadUnit "tail.strix" ":: Tail -> _\ny : _\n-> y * 2"
checked : CheckPrograms +(front | tail)
S.print checked.2.1.2
S.print checked.2.1.8
S.print Evaluate checked "Front" +(21)
```

The first parameter becomes `+("x" | "Integer" | true)`. The flag records
that its declaration was open. Field 8 lists the inferred types in slot order,
here `Integer` for both the input and the call. The result is `"Integer" | 42`.

- `LinkPrograms` joins and sorts modules and rejects duplicate declarations.
  `CheckPrograms` also infers contracts and checks all functions. Inference
  constrains callers using each callee's signature. A call with an integer
  leaves a generic identity function free to accept a string on its next call.
- The [scheduler](linker/schedule.strix) revisits earlier operands and forward
  bindings when they gain types. A changed signature starts a new sweep over
  the callers. For large inputs the tool calls `BeginLink` once, then passes
  the returned state to `AdvanceLink` while its first item is `"Linking"`.
- [Constant discovery](linker/constants/walk.strix) follows required operands
  from each function's result. It can reject `x / 0` without calling the
  function. It skips unused bindings and unselected branches, treats unknown
  conditions conservatively and never invokes a call to compute a constant.

## Replay the Strix evaluator

Run from the repository root with the existing `./build/strix` executable.

```sh
./build/strix selfhost/checks/replay.strix </dev/null | ./build/strix selfhost
```

The first process emits a [session](checks/replay.strix) for the second.
Each command runs under the ordinary host limits. The session reads the
interpreter modules as text, [links](link.strix) them, then runs the same
[example](checks/span.strix) at two levels.

```strix
:: Span -> ^Integer
    + readings : ^Integer

    -> S.math.abs (readings.-1 - readings.1)
```

1. Both levels run `CheckPrograms` on the example. The replay compares the
   complete linked results, including every inferred slot.
2. Both the outer interpreter's `Evaluate` and the
   linked program's `Evaluate` receive the same parsed program. With
   `+(-1 | 2147483647)` both must report overflow at the subtraction.
3. The outer interpreter evaluates `Span` on `+(8 | 13 | 3)`. This time the
   linked program's `Interpret` receives the **source text**, the name
   `"Span"` and the arguments. Its reader and evaluator both run inside the
   outer interpreter.
4. Only then does the session load `Span` into the native catalog and call
   it for comparison.

Look for six `"pass"` rows and the final `"+" | +("Integer" | 5)`. The
inner answer is a typed value. The extra `"+"` says that `Interpret` itself
returned an ordered collection. A `"mismatch"` includes both answers.
An `"unfinished"` row means the replay stopped with work still pending.

The [checks project](checks/strix.project) keeps the examples and driver out
of the interpreter's catalog. When adding an interpreter module, include its
name in the appropriate group at the top of [replay.strix](checks/replay.strix).
The host reads literal file paths and the guest receives only their contents.

## Try one call

Start `./build/strix selfhost` and enter these lines at the prompt.

```strix
source : $text.'selfhost/checks/span.strix'
program : ReadProgram source
S.print program
S.print Evaluate program "Span" +(+(8 | 13 | 3))
S.print Evaluate program "Span" +(+(8 | false))
S.print Evaluate program "Span" +()
```

The three calls return `"Integer" | 5`, `"IncompatibleType" | "readings"`
and `"InvalidArity" | "Span"`. The outer collection holds the arguments.
`+()` passes none, and `+(+())` passes one empty collection.

For a smaller example of the interpreter reading its own code, compare
these two calls to the same [precedence rules](frontend/precedence.strix).

```strix
S.print Precedence "*"
S.print Interpret $text.'selfhost/frontend/precedence.strix' "Precedence" +("*")
```

`"*"` is the spelling of the multiplication operator. The first call prints
its precedence, `5`. The second prints `"Integer" | 5`.

## Check agreement

```sh
./build/strix selfhost < selfhost/checks/agreement.txt
./build/selfhost_tests "$PWD"
```

The [Strix session](checks/agreement.txt) compares whole result rows, tests
diagnostics and generates 100-item collections, 100-argument calls and
100-declaration programs. Inspect its
printed rows for failures. The interactive host can exit successfully after
reporting an error. The second command runs the existing [native parity
suite](../tests/selfhost/parity.cpp) when that test binary has been built.

## Where the work lives

| Responsibility | Entry points |
| --- | --- |
| Read functions, branches and expressions | [Tokens](frontend/tokens.strix), [source](frontend/source.strix), [scopes](frontend/scopes.strix), [expressions](frontend/expressions.strix), [positions and items](frontend/sequences.strix) |
| Compile syntax into slots | [Functions](compiler/functions.strix), [bindings](compiler/bindings.strix), [expressions](compiler/expressions.strix) |
| Combine files and select an entry point | [LinkPrograms](link.strix), [Interpret and Evaluate](interpret.strix) |
| Infer and check a linked program | [CheckPrograms](linker/program.strix), [calls](linker/calls.strix), [slots](linker/slots.strix), [discovery](linker/discovery.strix) |
| Execute one request or resume pending work | [Evaluation](language/evaluate.strix), [steps](language/steps.strix), [operators](language/operators.strix) |
| Check signed 32-bit integers | [Literal reader](frontend/integers.strix), [arithmetic](language/integers.strix), [bounds](limits.strix) |
| Bind arguments, cache locals and detect cycles | [Inputs](language/inputs.strix), [calls](language/calls.strix), [frames](language/scopes.strix), [types](types.strix) |
| Inspect standard contracts and call functions | [Registry](library/registry.strix), [references](library/references.strix), [invocation](library/invoke.strix) |

`ReadProgram` returns `+("Program" | functions)` or a diagnostic row.
The compiler supports pure functions, recursion, local scopes, short-circuit logic,
integer arithmetic, escaped strings, ordered values, one-based positions,
inclusive slices and a limited set of registry questions. Negative positions
count from the end.

## What the bootstrap reveals

- **Ordered values.** The host rejects both `+() ?type` and `+(1) == +(1)`.
  [IsOrdered](language/values.strix) compares `+(value)` with `+() + value`
  using `S.collection.unique`. Only an ordered value expands in the second
  expression. [The checks](checks/compare.strix) also use `unique` for
  structural comparisons. These are useful cases for a language-level
  shape query and ordered equality.
- **Execution limits.** [ReadBatches](frontend/batches.strix) and
  [Advance](language/evaluate.strix) split work to control call depth.
  `Evaluate` and `Interpret` allow [512 guest steps](limits.strix) per
  invocation. The replay uses `BeginCall` and resumes the outer evaluation
  across up to 80 requests of 192 steps each per example. Its state is
  `+(work | frames | answer)`. An empty work stack means the answer is final.
  Compiled calls bypass this guest step budget. Host depth, expression and
  collection limits still apply, including when compiling a large source file.
- **Native calls.** The registry supplies names, input contracts and arity.
  Strix still spells out calls with one, two or three arguments separately.
  The guest rejects effect-only entries such as `S.print`. An out-of-range
  literal returns `MalformedExpression` and arithmetic overflow returns
  `IntegerOverflow` inside the guest. A failing library call such as
  `S.convert.integer "bad"` still raises a host diagnostic.
- **Diagnostics.** `ReadProgram` and `Interpret` let the evaluator check
  values on demand. The tool always runs Strix discovery before executing
  a program. Reader errors carry the physical line. Linked graph errors
  use the declaration line. Static checks cover the function subset and
  report the first failure. The native compiler also records dependency traces.
- **Language coverage.** Both paths handle the function subset. General
  definitions and field queries, relationships, Worlds and actions remain
  outside this compiler. A previous image can replace the initial C++ seed.
  The project reader, image adapter, execution engine, value representation
  and standard library still depend on C++. The shared language library
  includes native reader code. The comparison command also links the
  original compiler for independent verification.
