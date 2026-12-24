# Editorial source record: Category Studio

Prepared 12 November 2026, Asia/Tokyo.

- Previous reviewed commit: `603433ddcccac19cabda0915450a1819c6c4e166`, covered in the companion Market Foam article.
- Reviewed commit: `45ca08d1fde953a59c4be85103ea4da4384f7dd2`, “kategoria, a foundation for categories, and the Category Studio (ADR 0100)”.
- New kategoria gitlink: `065ad1bab8977d660719a07558a3e922e3103b9a`; morphe gitlink: `12307482a34b0aad7eda8736a13f193b88c4d659`.
- Evidence was read from pinned Git objects. No implementation edits, commit, push or publication.

## Sources reviewed

- `development/release-notes/2026-11-12.md`: release scope.
- `development/decisions/0100-kategoria-and-the-category-studio.md`: library architecture, verdicts, independent checking, finite scope, project checks, missing capabilities and distribution caveat.
- `applications/category-studio/README.md`: capabilities, limits and examples.
- `foundations/kategoria/README.md` at its committed gitlink: eight modules, checking scope, bounded presentations and matrix models.
- `applications/category-studio/examples/04-limits-in-a-lattice.cat`: divisors-of-12 product/coproduct example.
- `applications/category-studio/examples/06-data-on-a-schema.cat`: four employees, two departments, manager equation, deliberate invalid data and pullback/Kan extension operations.
- `docs/gallery.md`, section 32: thirteen gallery views and examples.
- David I. Spivak, Functorial Data Migration, https://arxiv.org/abs/1009.1166 (abstract reviewed live): prior work on category-theoretic schemas and three data-migration functors. No claim that Noetarium invented the approach.

## Boundaries and availability

The article distinguishes holds, fails and undecided. Bounded computation is not a claim of decidability for arbitrary finite presentations. Checking a finite model is not a theorem about every model. The implementation is not described as a general-purpose proof assistant or independently verified software. Educational and research benefits remain prospective. The market-foam categorical layer, higher/enriched categories and rewriting with additional monoidal theory laws are not implemented.

ADR 0100 lists public creation of the kategoria repository as outstanding. The local submodule has a GitHub remote, but that alone does not establish public availability. A web retrieval returned cache miss and a read-only git ls-remote failed to connect to github.com. Public clone completeness could not be confirmed; the article describes the committed implementation and does not promise a publicly reproducible installation. No publication action was attempted.

## Editorial checks

Both selected 1600 x 1000 screenshots were visually inspected, decoded with Pillow, and found byte-identical to their pinned Git blobs. SHA-256:
- `category-studio-01-a-commutative-square.jpg`: `ec63e38abcbb18af10b8839169c2a7883b154b5bd16f521a07da808e68049359`.
- `category-studio-06-data-on-a-schema.jpg`: `9382a7e286d318d32518558e69a1d20a49976db2533da2714cc3f74c5c4d4110`.

The data example was checked against the committed script: the rejected assignment makes the music department's manager work in mathematics. The divisibility example has gcd(4,6)=2 and lcm(4,6)=12. No application or mathematical test suite was rerun for this editorial task.

