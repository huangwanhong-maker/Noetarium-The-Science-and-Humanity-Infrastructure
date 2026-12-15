# The schema of records of acts, as kategoria answers it

Made by `applications/category-studio/tools/draw-schema.mjs` from [records.cat](../records.cat).

| Line | Verdict | Claim | Reason |
|---|---|---|---|
| 10 | holds | Kinds is a category | from 16 generators and 0 equations, completed into 0 rules: 17 objects, 44 arrows; the identities' laws and associativity hold at every instance |
| 28 | holds | Kinds is thin | no two arrows are parallel |
| 29 | holds | Act is a terminal object of Kinds | it has exactly one arrow from every object |
| 33 | holds | Phases is a category | from 4 generators and 0 equations, completed into 0 rules: 5 objects, 9 arrows; the identities' laws and associativity hold at every instance |
| 40 | holds | Phase is a functor Kinds → Phases | it keeps the ends of every arrow, every identity and every composite |
| 60 | holds | Record is a category | from 15 generators and 5 equations, completed into 5 rules: 10 objects, 48 arrows; the identities' laws and associativity hold at every instance |
| 82 | holds | from ∘ ckind = kind ∘ src in Record | a derivation of 1 step by the equations leads from one to the other |
| 83 | holds | performer ∘ kind = role ∘ actor in Record | a derivation of 1 step by the equations leads from one to the other |
| 90 | holds | Cycle is a functor Record → FinSet | it keeps every identity and every composite, element by element |
| 120 | fails | AgentAccepts is a functor Record → FinSet | it does not keep the composite role ∘ actor = performer ∘ kind: the two ways act differently |
| 144 | fails | Mistyped is a functor Record → FinSet | it does not keep the composite from ∘ ckind = kind ∘ src: the two ways act differently |
| 171 | holds | RecordPlaced is a category | from 17 generators and 5 equations, completed into 5 rules: 12 objects, 61 arrows; the identities' laws and associativity hold at every instance |
| 195 | holds | Place is a functor Record → RecordPlaced | it keeps the ends of every arrow, every identity and every composite |
| 201 | holds | Place is full | every arrow between images is an image |
| 202 | holds | Place is faithful | it tells apart every pair of parallel arrows |
| 204 | holds | CyclePlaced is the left Kan extension of Cycle along Place | computed pointwise, it is a functor, and it is universal against each of 13 functors tried (the representables and the constant 2) |
| 205 | holds | CycleAgain is a functor Record → FinSet | it keeps every identity and every composite, element by element |

## Diagrams

- [The kinds of event, ordered by specialisation](kinds.svg)
- [A record of acts as a typed event-coupling-primitive complex](record.svg)
- [One cycle of a record on the schema](cycle.svg)
- [A record whose events are placed in workspaces with the version of their machinery](recordplaced.svg)
