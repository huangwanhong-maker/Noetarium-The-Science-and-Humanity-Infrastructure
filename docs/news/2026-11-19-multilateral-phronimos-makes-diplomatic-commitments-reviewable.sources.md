# Editorial source record: Multilateral Phronimos makes diplomatic commitments reviewable

Prepared 19 November 2026, Asia/Tokyo.

## Scope

- **Previous reviewed root:** `a97cd7ca7678c4805cbbd03c79c7057cc567ae7b`, “An engagement with a city, from evidence to action (ADR 0131)”.
- **Reviewed root:** `7799daba0074d1656d97ca582edae252d3fce797`, “Multilateral Phronimos and the diplomacy domain (ADR 0132)”.
- **Two commits reviewed:** 95 files changed, 9,950 insertions and 79 deletions:
  - `ca103f0bdea7be46302408e08a40d353700544ea`, “Methods chosen in an engagement, the ontology of facts as data, and a design for Multilateral Phronimos”; and
  - `7799daba0074d1656d97ca582edae252d3fce797`, “Multilateral Phronimos and the diplomacy domain (ADR 0132)”.
- **Preparation:** editorial review only. No build, test suite, server, data download, model call, commit, push or publication was performed for this package.
- **Worktree:** pre-existing modified and untracked law-related work was left untouched. This package adds only its three files under `docs/news/`.

## Repository evidence

Read from reviewed root `7799daba0074d1656d97ca582edae252d3fce797`:

- `development/release-notes/2026-11-19.md`, section 5, and `development/decisions/0132-diplomacy-and-multilateral-phronimos.md`: scope of the diplomacy domain, declared implementation status, its two initial records, its composed foundations and remaining modules.
- `domains/diplomacy/README.md` and `domains/diplomacy/theory/undertakings-and-partnerships.md`: an undertaking's typed relations; the distinction between present, absent and not observed; the decision-record fields; party-by-party benefit; commitment states; and the boundary that diagnostics are signs in a declared record, not empirical findings.
- `applications/multilateral-phronimos/README.md`: the work's draft status; its round, partnership, governance and negotiation views; its caveat that computations follow declarations; its planned scope and its limits.
- `applications/multilateral-phronimos/plugins/charter/templates/basin-partnership/record.json`: the Arda Basin Partnership's statement that every party, figure, decision and vote is invented. All discussion of its bathing-day, catch and model-run examples is therefore explicitly illustrative.
- `data/formats/iati.py`, `data/products/multilateral_cases.py` and `applications/multilateral-phronimos/plugins/migration/templates/migration-fund/template.json`: the Migration MPTF builder reads the publisher's IATI activities into money and participation records; its own notes say it does not include governance, allocation rules or programme results. “Unreported” in the article is limited to this IATI-derived record.
- `data/formats/unvotes.py` and the work README: the General Assembly reader accepts a locally supplied voting file and does not download it automatically; it preserves raw vote codes and declares how abstentions are read.
- `docs/gallery.md`, section 49: captions and boundaries for the screenshots, including the invented-case labels and the stated limits of the IATI record.

## External primary context

Opened live during review:

- **UN Multi-Partner Trust Fund Office, Migration Multi-Partner Trust Fund:** https://mptf.undp.org/fund/mig00
  - The official page describes the fund's support for the Global Compact for Safe, Orderly and Regular Migration; it links governance documents, Steering Committee decisions, financial reports and annual progress reports.
  - This confirms the editorial boundary: absence from the project's IATI import is not a claim that the fund has no governance or results materials elsewhere.
- **IATI Standard, Activity Standard 2.03:** https://iatistandard.org/en/iati-standard/203/activity-standard/
  - Cited for the standard's activity-level structure. The project reader maps participating organisations, dates, transactions and any published result indicators into its own record format; that mapping is the project's implementation, not an IATI endorsement.
- **UN Digital Library, United Nations General Assembly voting data, record 4060887:** https://digitallibrary.un.org/record/4060887
  - Cited for the locally supplied vote file named in the project. The article makes no claim about any particular session, country or voting pattern.
- **UN DESA SDG Actions Platform:** https://sdgs.un.org/partnerships/about
  - Named by the project as the default source for the SMART commitment screen. The article describes that default; it does not treat it as an official assessment protocol for any institution.

## Claim checks and boundaries

- **No institutional evaluation is claimed.** The workspace's diagnostics and benefit readings are declared properties of a supplied record, not findings about actual organisations, misconduct, effectiveness or policy quality.
- **The Arda Basin Partnership is wholly fictional.** No fact, money amount, vote, model output, party benefit or governance result from it is reported as real.
- **The Migration MPTF case is source-bounded.** The project constructs it from IATI activities and explicitly says that those files hold money and participation rather than governance and results. The article describes this limitation and links the fund's official page, which itself provides additional documentation.
- **Formal power and vote displays have narrow meaning.** A priori power belongs to the stated decision rule; vote-derived positions depend on supplied data and declared treatment of abstentions. Neither is represented as observed influence or intent.
- **Implementation status is reported from the repository.** ADR 0132 records 81 checks for the domain, 31 for the workspace and other component checks, but none was run in this editorial session. No independent audit, predictive accuracy, deployment or social-impact claim is made.
- **The release remains a draft prototype.** The planned rules, institutions, events, negotiation, mandates and reviews modules are not claimed as implemented, nor is outcome improvement claimed.

## Media

Three selected gallery images were visually inspected. Each is byte-identical to its blob at the reviewed root (`git hash-object` matched `git rev-parse 7799daba:<path>`):

- `assets/gallery/multilateral-01-round.jpg`, SHA-256 `f1121979125505cc4508d588da85c9b52d15966aaf98195f02b650c54751c44f`: the invented Arda Basin Partnership in the leaderless round view.
- `assets/gallery/multilateral-04-partnership.jpg`, SHA-256 `c48f6e0d68ef3681e4b6c79f0f9109e281993a72177f80be2f48f649a41878f6`: party-specific commitments and benefits in the invented case.
- `assets/gallery/multilateral-12-migration.jpg`, SHA-256 `a0f98a0486c570ba63bfabdb6b84247bd5a3d33e28000e3f698bd4ab0b783654`: the Migration MPTF as the project's IATI reader records it; used as cover and Figure 3.

All repository and image links in the article are pinned to the reviewed root. Screenshots are credited as Noetarium, MIT licence. The article retains the source and scope distinction for the IATI-derived case.

## Package verification

- Title, date, summary, author, editor and contact match in article and publishing metadata.
- The coverage boundary is exactly the user-supplied previous root through reviewed root.
- Three gallery images were visually inspected and hash-checked; their article URLs and cover URL are pinned to the reviewed commit.
- Four external primary-context links are recorded; the live fund source was opened, while the other three URLs are the primary sources identified by the repository and cited conservatively.
- The article contains 1,204 whitespace-delimited words, including title, summary, captions and credits.
