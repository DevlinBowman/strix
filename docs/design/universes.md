# 19. Universes and policies

[Contents](README.md) · [Previous · Action execution and replay](change.md) · [Next · Evidence and limits](evidence.md)

## 19.1 Clause roles and alternate names

The author of the game chose the word Play. Why did they write `target` and `change`? Look one level up at the [native contracts](../../src/language/native.strix). These are the relevant fields.

```strix
:: Filter _
    is : ^Selector
    where : ^Predicate

:: Action _
    target : ^Selector
    change : ^Mutation
```

The types give the clauses their roles. The selector establishes a subject. A predicate tests it. A mutation proposes an update. The native Invariant contract also uses a selector and predicate, with the additional requirement that every admitted subject must pass.

A Universe can choose its own clause vocabulary. To try this without changing the game, put this contract in a separate `rules.strix` file outside the project.

```strix
:: Selection _
    over : ^Selector
    test : ^Predicate
```

In a second file named `centre.strix`, write a rule for the centre square.

```strix
:: Centre ^Selection
    over : ^Square
    test : Row == 2 and Column == 2
```

Run the following from the checkout with both files in the current directory. Only the board definitions are needed.

```sh
./build/strix --universe rules.strix examples/tictactoe/board.strix centre.strix
```

Ask `? ^Centre`. It finds B2. The new words express the existing roles of source and test. No change to how Strix compares integers or identifies a square was required. A new kind of semantic operation would require support beyond a change of vocabulary.

## 19.2 Membership and settlement policies

The game runs with native contracts. A World can also select an authored Universe. Policy functions let the author of that Universe determine how a qualifying subject or a proposed integer is treated. The declared signature identifies the responsibility.

| Policy signature | Authority |
| --- | --- |
| Two Booleans to Boolean | Refine membership after the source passed. The predicate is evaluated if the policy needs it. |
| One Boolean to Boolean | Veto an admitted update. A failed target cannot be admitted by the policy. |
| Two integers to integer | Settle a proposed integer given the current and proposed values. |

A policy field supplies a direct function reference. Two policies for one responsibility are ambiguous. A policy remains attached to the Universe that supplied it, including the helpers it calls.

The [Strata Universe](../../universes/strata.strix) defines three useful variations. **Exclusion** removes subjects that pass the exclusion test. **Loss** prevents an increase, limits a reduction to zero and leaves an already exhausted quantity alone. **Gain** prevents a decrease. A maximum value, if one is required, needs its own rule.

Settlement is different from rejection. If a positive value of 5 has a proposed reduction to -3 under Loss, the settled value is 0. A change record can preserve all three numbers. A consumer calculating the amount actually lost needs the difference between 5 and 0.

An invariant has another job. It asks whether the proposed state meets a requirement. It rejects a disallowed result without silently replacing it with a different value. Choose settlement when the agreement prescribes an adjustment. Choose a guarantee when the resulting state would be unacceptable.

## 19.3 Project boundaries and shared meaning

The [manifest](../../examples/tictactoe/strix.project) contains one header. Leaving out a Universe binding selects the native contracts.

```strix
:: TicTacToe ^Project
```

From the checkout, ask which sources belong together. The command lists inputs without executing them.

```sh
./build/strix --show-project examples/tictactoe/moves.strix
```

The answer includes the board, winning lines, moves and analysis. The order in which you read the files is up to you. The compiler can resolve a reference to a declaration in another file. Folders do not qualify the names. Project discovery skips hidden entries, symbolic links and nested projects.

A `Universe` binding in the manifest selects a file or directory relative to that manifest. A `strix.workspace` can group explicitly listed files into several independent Worlds. Use `--no-universe` with explicit World sources to bypass discovery and keep only native contracts. Use `--universe` to supply an additional set.

Inside a session, `:load` adds one file. Reopen after editing an existing definition or changing the project's membership. Opening the same sources in two processes starts two independent games. Their squares have the same spelling and can hold different marks.

For hosts, the compiler can link the reusable definitions once. Runtime can then open several runs. The application decides how to route inputs and where each run ends. Terminal commands, editor sessions and project manifests belong to that surrounding application. The meaning of a legal move belongs to the rules and contracts they load.
