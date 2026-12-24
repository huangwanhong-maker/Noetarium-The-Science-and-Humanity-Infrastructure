---
name: publishable-paper-checklist
description: >-
  Final pre-publication quality gate and automated auditor for publishable academic
  papers in this workspace. Activate whenever drafting, editing, formatting,
  reviewing, or sealing any academic paper (manuscript.tex, sections/*.tex,
  figures/*.tex, or compiled PDF) to enforce clean academic typography,
  affirmative prose, zero em dashes, tight page fill, declarative role-clear
  headings, strict top-of-page float placement, and visual figure verification.
---

# Publishable Paper Final Checklist

Apply this checklist before finalizing or sealing any publishable academic paper in `knowlege-dissimulation-space/` or `docs/discussion/`. The canonical ecosystem copy lives at [15-publishable-paper-final-checklist.md](../../../knowlege-dissimulation-space/00-environment/15-publishable-paper-final-checklist.md).

## Mandatory `[academic paper]` Release Gates

1. **No colorful Markdown-like reference blocks or colored badges:**
   - Remove `tcolorbox` and all shaded/left-bar alert boxes (`keybox`, `formalbox`, `firewallbox`, `thirdpartybox`) and colored inline badges (`\colorbox`, `\fcolorbox`, colored `[Grade A/B/C]` tags).
   - Use standard classical academic LaTeX (`\paragraph{...}`, `amsthm` environments, plain black serif parentheticals) on white paper. Keep color strictly for `#983765` pink citations and URLs.

2. **Affirmative, direct scholarly prose (avoid negative and defensive forms):**
   - Rewrite reflexive negative/defensive phrasings such as *"rather than ..."*, *"not X, but Y"*, *"not merely ... but ..."*, *"instead of X, we Y"*, and *"does not ... rather ..."* into affirmative, direct academic claims.
   - Keep explicit negation strictly for substantive mathematical statements (impossibility theorems, null hypotheses, non-existence proofs) and legal prohibitions.

3. **Zero em dashes:**
   - Permit zero Unicode em dashes (`U+2014`) and zero LaTeX `---` em dashes in `.tex`, `.bib`, and `README.md` files. Use commas, parentheses, colons, semicolons, or full stops. (En dashes `--` remain allowed for numeric ranges.)

4. **Tight content and balanced page fill:**
   - Remove `\usepackage[section]{placeins}`, `\FloatBarrier`, and mid-body `\clearpage`/`\newpage` commands that create sparse or float-only pages.
   - Use tight float fractions (`\topfraction=0.85`, `\bottomfraction=0.20`, `\textfraction=0.12`, `\floatpagefraction=0.95`, `\setcounter{topnumber}{2}`, compact `\textfloatsep`/`\floatsep`) and size tables (`<= 0.48\textheight`) and figures (`<= 0.45\textheight`; TikZ `<= 0.40\textheight`) so substantial prose fills the page beneath every float.
   - Resolve any non-final page below `1,200` characters or any page holding a float without dense accompanying prose.

5. **Declarative, role-clear titles and prose (no questioning forms, no keyword-list titles):**
   - Keep the paper title, all section/subsection/subsubsection/paragraph headings, and body prose strictly declarative. Eliminate questioning-form titles and rhetorical questions.
   - Eliminate keyword-list-like titles composed of comma-, slash-, ampersand-, or colon-stacked term piles. Every heading must express a coherent analytical claim or structural role legible on its own.

6. **Strict top-of-page float placement:**
   - Place every `figure`, `figure*`, `table`, and `table*` with `[!t]` (or `[t]`). Prohibit `[h]`, `[ht]`, `[htbp]`, `[tbp]`, `[b]`, `[p]`, and `[H]`.

7. **Zero figure rendering errors (mandatory visual check, subagent-isolated):**
   - Style TikZ diagrams in restrained classical academic monochrome/subtle-neutral lines with generous node clearance (`>= 8 mm`), non-overlapping orthogonal routing, and `fill=white` behind edge labels.
   - Render Page 1, Page 2, every figure page, every table page, and the final page via `pdftoppm -png -r 150` into `/tmp/qa_<paper>/`, **delegate image inspection (`read_file` on rendered PNGs) to a disposable `research` subagent** (in batches keeping each subagent well below Antigravity's 24 MB inline media request budget so rendered images never accumulate in the main conversation history), verify zero overlapping arrows, zero clipped labels, and clean top-of-page placement, then delete all temporary PNGs.

8. **Prominent License Statement and AI Disclosure Statement near Page 1 or Page 2:**
   - Place dedicated, clearly titled `\paragraph{License.}` and `\paragraph{AI Disclosure Statement.}` notices on **Page 1 or Page 2** (top of Page 2 in academic papers; Page 2 copyright/colophon page in book-length reports and legislative proposals).
   - License standard: **`CC BY-NC 4.0`** (`https://creativecommons.org/licenses/by-nc/4.0/`) for `[academic paper]`; **`CC BY 3.0 IGO`** (`https://creativecommons.org/licenses/by/3.0/igo/`) for `[book-length report]` and `[legislative proposal]`.
   - AI disclosure standard: Explicitly state which AI / language-model / multi-agent workflows assisted preparation, bind verification claims to sealed ledgers, and affirm sole human author responsibility.

9. **Minimalist covers, brand-neutral scholarly framing, standard citations, and elegant substantive abstracts:**
   - Keep book/report covers clean and uncluttered (strictly title, subtitle, author, and understated year/series label; exclude SHA-256 hashes, dataset/unit counts, and internal infrastructure branding such as `"NOETARIUM FLAGSHIP"` or promotional mentions of `"Noetarium"`).
   - Devote every Abstract / Executive Overview strictly to elegant scholarly substance: intellectual background, motivation, objectives, core philosophical and theoretical considerations, methodology, principal conceptual insights, and broad contributions. Exclude citations, internal series numbers (never write `(Monograph XII)`, `Monograph~XIII`, `M-I..M-XIV`, or `completing our three-monograph trilogy`), low-level numeric/parameter clutter (such as sweep arrays like $n \in \{16, 32, 48, 64\}$, grid sizes, seed/step counts, micro-timings, raw percentage dumps, programming-language versions, SHA-256 checksums, and internal codebase names); place granular benchmark numbers and reproducibility minutiae strictly inside the empirical sections, tables, and appendices.
   - Cite all prior or companion works strictly through standard author-year BibTeX citations (`\citep{...}` / `\citet{...}`) with clean standalone titles in `.bib` (never append `(Monograph I)`..`(Monograph XIV)` suffixes or refer to companion papers by internal series numbers in prose, tables, or figure labels).

10. **Comprehensive foundational depth, philosophical clarity, and rich mechanism/procedural figures (zero artificial page cap; >= 40 dense pages for full monographs/standalone program papers):**
    - Never artificially compress major standalone papers to ~18--20 pages; develop full foundational depth (**not less than `40` dense, high-substance pages** for every standalone paper in the 53-paper series, with zero filler).
    - Clearly present necessary background, intellectual lineage, philosophical foundations, self-contained mathematical preliminaries, worked examples, and complete step-by-step proofs.
    - Pair empirical figures with multiple dedicated **mechanism diagrams and procedural flowcharts** (typically 4+ mechanism/procedural figures alongside 4+ empirical figures, totaling 8--10 crisp vector figures) so core structures, transition rules, obstructions, and algorithms are visually clear.

## Execution Workflow

1. **Run the automated pre-flight audit:**
   ```powershell
   python ".agents/skills/publishable-paper-checklist/scripts/audit_paper.py" "<paper-dir>"
   ```
   Review every flagged line across Gates 1 through 6, TeX log `0/0/0/0/0/0` metrics, and per-page PDF density.

2. **Fix all source, heading, prose, and float findings:**
   - Clean up all Gate 1 to Gate 6 hits, rebuild via the paper's `build.ps1`, and re-run `audit_paper.py` until automated checks pass cleanly (`0` hard errors; all defensive-prose and heading warnings reviewed and resolved).

3. **Execute mandatory visual QA (Gate 7):**
   - Use the list of figure and table pages printed by `audit_paper.py` to render high-DPI PNGs in an isolated temporary directory (`/tmp/qa_<paper>/`).
   - Inspect every rendered image via `read_file` for arrow/text overlaps, border collisions, clipped text, top-of-page float alignment, and tight vertical density.
   - Delete the temporary directory completely so zero stray `.png` files remain.

4. **Verify template and provenance seal:**
   - Confirm `Legal_Interpretation_Meta_Framework` compliance (`\pagestyle{plain}`, zero top running header or rule, `#983765` pink citations, clean author + email block under title, un-underlined black bold section titles), 3-pass byte-identical PDFs, synchronized titled PDF copy, updated `README.md`, and zero stray artifacts.
