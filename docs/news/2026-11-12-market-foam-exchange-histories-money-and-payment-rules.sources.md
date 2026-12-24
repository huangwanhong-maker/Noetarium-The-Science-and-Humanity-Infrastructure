# Editorial source record: Market Foam

Prepared 12 November 2026, Asia/Tokyo.

- Previous covered commit: `ac0f7c344486b97fa61645c41b3dc4afef8e52cb`.
- Reviewed commit: `603433ddcccac19cabda0915450a1819c6c4e166`, “The market foam: a record of movements read as a complex (ADR 0099)”.
- The following Category Studio commit is covered separately. Pending local material is excluded.
- Evidence was read from pinned Git objects. No source changes, commit, push or publication.

## Sources reviewed

- `development/release-notes/2026-11-12.md`: release scope.
- `development/decisions/0099-the-market-foam.md`: eight tools, domain modules, assumptions, checks and remaining work.
- `domains/markets/theory/generative-relational-formalism.md`: the implemented parts of the three working drafts, five amendments, mathematics and limitations. Original draft manuscripts are not deposited here and were not reviewed directly.
- `applications/market-studio/README.md`: user-facing scope and plugin architecture.
- `docs/gallery.md`, section 31: demonstrations and captions.
- Plugin tools `reciprocity.py`, `discrepancy.py`, `division.py`, and the opening of `injection.py`: interpretation of advantage, probability comparisons, allocation and model assumptions.
- Plugin template project and `templates/data/claims.csv`, `templates/data/procedures.csv`: synthetic assumptions and reproducible numerical examples.
- External primary context reviewed: Jiang, Lim, Yao and Ye, Statistical ranking and combinatorial Hodge theory, https://arxiv.org/abs/0811.1067. It informs background only; no claim of novel Hodge mathematics is made. Aumann and Maschler author-hosted PDF retrieval timed out; allocation statements instead rely on the committed implementation and example.

## Boundaries

All demonstrations are synthetic. No observed bargaining power, empirical economic causation, policy forecast, fair-allocation certification or legal recommendation is claimed. Relative advantage depends on the fitted benchmark. Histories and probabilities in the discrepancy example are specified inputs. Market Foam implements parts of a draft formalism; its categorical layer remains future work. Project checks are not independent scientific validation. Future societal/research uses are possibilities.

## Editorial checks

Both selected 1600 x 1000 images were visually inspected, decoded with Pillow, and found byte-identical to their pinned Git blobs. SHA-256:
- `market-foam-01-the-record-as-a-complex.jpg`: `75dd9b70c2d6ec6026995dcf20bd6a8d4d76d3a6ff5ee980c9c60eb3b96fc093`.
- `market-foam-04-dividing-what-is-short.jpg`: `734827d22d5ecd32496b0f44d35fb30d6886dc80f982e21c95f3eef414464335`.

Independent arithmetic from the committed procedures CSV gives award distributions (0.5, 0.5) for both procedures and full-history KL divergence 1.7577796618689758 nats. Enumeration of all six priority orders gives the second claimant a range of 0 to 200; mean allocations are 33.3333, 83.3333, 83.3333. Proportional allocation is 33.3333, 66.6667, 100. The displayed Talmud allocation is 50, 75, 75. No application or scientific test suite was rerun for this editorial task.

