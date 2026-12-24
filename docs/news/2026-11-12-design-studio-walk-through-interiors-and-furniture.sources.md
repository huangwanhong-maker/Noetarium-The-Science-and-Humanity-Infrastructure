# Editorial source record: Design Studio interiors

Prepared 12 November 2026, Asia/Tokyo. The user explicitly requested separate news about interior design after the general Design Studio article. This is a companion feature about the same committed release, not a claim that another release has occurred.

## Scope

- Reviewed root commit: `ac0f7c344486b97fa61645c41b3dc4afef8e52cb`, “The Design Studio: a building drawn by hand, and its street (ADR 0095-0098)”.
- Release baseline: `16783b81eda9a60964ef04d2128f425bd62843db`.
- Related article: `2026-11-12-design-studio-floor-plans-furniture-and-street-sunlight.md`, retained unchanged.
- At review, pending market-studio/markets code and nomos/tyche submodule changes were unrelated and excluded. All implementation evidence was read from the pinned Git objects.
- Only this companion article, its metadata and this source record were created. No commit, push or publication.

## Evidence

| Committed source | Use |
| --- | --- |
| `development/decisions/0096-what-stands-in-the-rooms.md` | Core interior design choices: piece dimensions and use spaces; four checks; room-door reachability; 5 cm grid; 1.6 m eye height; selection and dragging in the scene; procedural models/textures; custom GLB; limitations and future work. |
| `applications/design-studio/README.md` | Final release scope, views, catalogues, file import, draft status and outstanding capabilities. Reviewed in the preceding article turn and retained as context; pinned to the same commit. |
| `domains/architecture/interior/include/architecture/interior/interior.hpp`, opening documentation | Within/apart/use/reached semantics; rectangular pieces; person represented as a disc; reachability in each room; door-swing square approximation; omitted wheelchair turning, stacked pieces and fixture connections. |
| `visualization/js/plan/catalogue.js` | Counted 44 piece declarations: eight garden-group items and 36 indoor types. The earlier interior ADR's 36 describes the indoor catalogue before outdoor additions. |
| `docs/gallery.md`, section 29 | The 29-piece example, living-room view, sofa editing and wardrobe/bed conflict. |

External primary context: Paul Merrell, Eric Schkufza, Zeyang Li, Maneesh Agrawala and Vladlen Koltun, *Interactive Furniture Layout Using Interior Design Guidelines* (2011), authors' project page https://graphics.stanford.edu/projects/furniture/. Read this turn. Supports the existence and nature of earlier guideline-based furniture-layout research. Its user-study results are not attributed to Noetarium, and no first-in-field claim is made.

## Editorial boundaries

- Interior design is treated as a substantive feature in its own right: editing from within, visual models and finishes, furniture usability and geometric circulation.
- A chair's or wardrobe's clear floor is an editable assumption, not an externally validated ergonomic threshold. No comfort, disability-access or statutory compliance certification is claimed.
- Reachability is from the room's own doors, not an end-to-end accessible route from the building entrance. The person is a disc; no wheelchair turning test is implemented.
- The visual walk-through and grid-based reachability analysis are distinct. The article does not claim automatic route-finding around objects during walking or interactive stair climbing.
- Supplied models adapt to piece dimensions. Imported detailed meshes remain rectangles in the domain analysis; vertical stacking is not represented.
- Upholstery choices are supported; arbitrary manual selection of all interior wall/floor finishes is not claimed. Lighting in the screenshots is illustrative rendering, not a measured illumination result. Separate daylight tools in the broader studio are outside this article's scope.
- Future educational/research/household benefits are possibilities, not measured usability gains. No fresh experiment or application test suite was run for the editorial task.
- Technical statements and numerical values are based on committed implementation/documentation. All author/editor/contact information follows the user's standing request.

## Images

The living-room and sofa screenshots were visually inspected this turn; the wardrobe screenshot was visually inspected in the immediately preceding article turn. All three were decoded with Pillow and byte-compared to the reviewed Git objects this turn. All are 1500 × 950 and match their working-tree copies.

| Role | Path | SHA-256 |
| --- | --- | --- |
| Cover and figure 1 | `assets/gallery/design-studio-07-the-living-room.jpg` | `423084f24fb516b6c91a06b801aa662733ae9583e01a2bb0cd75d3461c70ee8c` |
| Figure 2 | `assets/gallery/design-studio-10-a-piece-in-hand.jpg` | `66b9a468d35ca5b0ad00b723a5cc49e4355e811cb4e8c137c80d03ef21283deb` |
| Figure 3 | `assets/gallery/design-studio-04-what-stands-in-the-rooms.jpg` | `cba1a60ddb8f2a0f40f646da4ec29d04bace4a3ce27bb265568d93b23e042db0` |

These examples use the project's models and textures, with MIT attribution. URLs are commit-pinned; remote image delivery was not tested.

## Package validation

- JSON and UTF-8 checks passed; title, 52-word summary, cover and visible end credits agree between files.
- Article is 1,045 whitespace-delimited words including title, date, summary, captions and credits, after removing link destinations; three images.
- All six distinct commit-pinned repository/image paths in the article exist in Git.
- HEAD remained `ac0f7c344486b97fa61645c41b3dc4afef8e52cb`. Companion article is saved locally and unpublished.
