# 15. Field identity and link queries

[Contents](README.md) · [Previous · Definitions and individuals](data.md) · [Next · Function evaluation](expressions.md)

## 15.1 Location and value

```text
Play B2 X
B2.Mark ?owner
B2.Mark ?key
B2.Mark ?value
B2.Mark ?id
B2.Row ?type
```

The first three questions about Mark return B2, the Atom Mark and the player X. The identity question gives X too. The field belongs to the square. Its current contents designate the player. The Row field holds a number of type `^Integer`. That number has no independent player or square ID.

The distinction can be tested without a move. Ask `? @B2._ -> 2`. Both Row and Column supply 2. The two fact rows agree on source and value, but differ in key. A projected value alone cannot recover the original location.

In this World the address `@B2.Mark` resolves the root B2 and follows the remaining field. Declaring a distinct qualified identity spelled `B2.Mark` would change that root choice. A relationship question still reserves its final key (9.1).

## 15.2 Link requirements

The board declares `; Mark : ^Mark`. Exactly one live destination must satisfy the requirement (9.2). The board's opening supplies `Mark : blank`. A separate contribution can establish a link with a directed arrow. A reverse spelling presents the same fact from the other end. Writing `<->` asserts both directions under the same key. A reverse question needs no second stored relationship.

```text
? ^Square.Mark -> _
? @B2.Mark -> _
Play B2 X
? @X <- @B2.Mark
? _.Mark -> @X
```

The first answer is the requirement `^Mark`. The second finds blank. After the move the reverse test succeeds and the last question finds B2. The requirement has stayed the same throughout.

Repeated contributions of the same link add no new destination. Two distinct destinations conflict for a single live field. Ordinary references can form a circle because both endpoints already have identities. Cyclic ancestry or a membership that depends on itself has no such starting point.

One observation on an individual establishes a fact about that individual. If every member of a type needs a relationship, declare the requirement on the type. An observed value alone cannot establish the general rule.

## 15.3 Open positions and pairing

Bind the complete result of a search with both endpoints open. Its rows retain more information than either endpoint taken separately.

```text
links : ? _.Mark -> _
links.1.1
links.1.2
links.1.3
```

The first row supplies A1, Mark and blank. Its three positions preserve a source, a key and a destination. A longer relationship can carry a path through several fields.

Now inspect `@Play.target`. It gives the declared selector `^Playable`. Ask `? @Play.target -> _` for the current targets. The first answer explains why the second can change. Neither establishes that a move occurred.

Use `? [Play _ _]` when the result must keep a square together with the player allowed to use it. Independent lists of participants would lose precisely the pairing the caller needs.
