# Diagnostics and guarantees

Try the [containment example](../tests/fixtures/diagnostics/containment.strix) from the repository root.

```sh
./build/strix tests/fixtures/diagnostics/containment.strix
```

```strix
:: ContainmentRule ^Invariant
    is : ^Container
    where : not ContainsB or not C

    - Message : "C cannot be enabled while B is contained"
    % Container
```

Enter these commands one at a time.

```text
EnableC A
@A.C
@ContainmentRule.where
S.print @ContainmentRule.-Message
? %Container
RemoveB A
EnableC A
@A.C
```

The first attempt preserves C at false. The diagnostic identifies the subject, the proposed change, the predicate, its source location and its message. After removing B the same action succeeds.

## Who owns the answer?

| Property | Example | Interpretation |
| --- | --- | --- |
| Type | `@Strix.InvariantViolation` | A definition in the [native vocabulary](../src/language/diagnostics/definitions.strix) |
| Layer | World | The system that owns the violated requirement |
| Origin | `@ContainmentRule.where` | The binding and source where the requirement was expressed |
| Message | `@ContainmentRule.-Message` | The provider of the displayed explanation |
| Detected by | Strix.Runtime | The phase that established the finding |
| Change | `@EnableC.change` | The attempted write |

Layer and phase are independent. For example, a World function may perform invalid integer division. Strix owns the operation. The originating expression belongs to the World. The reader, Discovery and Runtime report what each can establish. A malformed source can have a physical location before it has a valid Strix address.

A quoted `- Message` on a binding takes precedence over one on the declaration. Resolution continues through applicable parents and supplied roles, then through the specific native diagnostic and its ancestors. Without an authored message, the example uses `@Strix.Conflict.-Message`. Notes and tags are inspection data. They never supply a predicate input, create a World dependency or add an individual to the population. Strix can inspect a note or tag directly and print it through `S.print` or `S.write`.

## Discovery and evaluation

Run `./build/strix tests/fixtures/diagnostics/expressions.strix` and try the following.

```text
:issues
@Broken
Share 12 0
Share 12 3
S.math.round 12 0
@Strix.DivisionByZero
@Strix.DivisionByZero.-Message
```

Discovery checks demanded constant operands using the existing integer and sequence operations. It can establish that the divisor in `Broken.result` is zero before a call. It follows a known branch, skips an undemanded operand and leaves open conditions to Runtime. The last successful Share returns 4. The standard operation reports its registered name `S.math.round`.

An Unknown result can include several contributing uses and inferred requirements. Load [Sentry](../tests/fixtures/discovery/sentry.strix) and inspect `:issues` before loading [Operative](../tests/fixtures/discovery/operative.strix). Supplying the definition resolves the outstanding uses. A false predicate, an empty selection and a skipped branch keep their existing meanings.

## Enforcement and limits

Discovery can detect an always-false invariant or an empty interval in a supported integer predicate. Runtime checks all applicable subjects, including indirect observers, on realization, extension and projected writes. A zone transfer checks the proposed location and field writes together. An unresolved selector stays discoverable. If an established selector admits a subject and its guarantee cannot be evaluated, Strix refuses to publish that unchecked state.

This establishes individual transitions. Proving preservation over all possible runs remains open. The C++ API exposes `Symbols::diagnostic` and `Failure::diagnostic`. A diagnostic keeps its original observations. Occurrence IDs, a live inspection population and language-level recovery syntax are deferred.
