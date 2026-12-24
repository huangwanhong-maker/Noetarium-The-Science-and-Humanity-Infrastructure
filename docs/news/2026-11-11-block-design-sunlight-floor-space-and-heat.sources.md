# Editorial source record — block design, sunlight, floor space and heat

## Scope

- Previous reviewed root: 887e4b2295b39e876b453c8a8d17ef8b139b636b, the street-change and Brooklyn housing article.
- Reviewed root: 82506ded3b1045e3adc4abf5e5182cda8d344e2f.
- One new root commit, dated 11 November 2026: What could be built (ADR 0089).
- The ADR and study were drafted on 9 November; publication date follows the new commit and current user date, 11 November.
- Root-pinned dependencies: physis f69c3f3cae3c9cc88b79c2a8057dab13bc4e836a; heuresis d267ccdb9c7b3f18a0f08c5777f16e7c87ada277; calx 90aa71044d2199f5da84ec21a89ba7c2a3eeb441; morphe c8b4fc715af6fb4d375205d3a2cc3da60e3f7a3e.
- Existing uncommitted board, Tabula, network/API, visualization and documentation work was present at the initial check. It is outside this article's committed scope and was left untouched, as were earlier news files and the temporary note.
- Local news package only. No commit, push or publication.

## Repository evidence

Substantive reads were from pinned Git objects:
- development/release-notes/2026-11-11.md
- development/decisions/0089-what-could-be-built.md
- applications/urban-science-workbench/plugins/architecture/README.md
- applications/urban-science-workbench/plugins/architecture/layers/design.js (targeted rule presets, measures and balanced-selection logic)
- research/experiments/2026-11-09-what-could-be-built/README.md
- research/experiments/2026-11-09-what-could-be-built/results/summary.json (parsed all run summaries; selected numerical fields inspected)
- domains/architecture/environment/include/architecture/environment/balance.hpp
- api/cpp/science/design.hpp (targeted composition and rule-check passages)
- docs/gallery.md (section 25 and credits)

The older 9 November release notes were also opened during discovery, but are not evidence of this new feature's release date. Physis decision 0025's filename was located; its full text was not used. The architecture ADR supplies the description of the geometry additions.

## External primary source

- Deb, K., and Jain, H. (2014), An Evolutionary Many-Objective Optimization Algorithm Using Reference-Point-Based Nondominated Sorting Approach, Part I: Solving Problems With Box Constraints. DOI 10.1109/TEVC.2013.2281535.
- Author-hosted paper: https://www.egr.msu.edu/~kdeb/papers/k2012009.pdf
- Web search returned the primary paper's abstract describing NSGA-III and nondominated solutions near reference points. Direct opening of the PDF timed out. The article attributes the established algorithm using that primary-source search result and the repository's explicit attribution; it does not claim a full-paper review or invention by Noetarium.

## Visual inspection

Opened locally:
- assets/gallery/design-01-balanced.jpg: first article image and cover. Panel reports approximately 135,000 m² floor versus 181,000 m²; street sunlight 29,700 versus 25,100 m²·h (about +18%); heat 141 versus 97 Wh/m². It shows a passage across the block and compares the six measures. This is a workbench demonstration, not the formal city-model-only study run.
- assets/gallery/design-05-front.jpg: second article image. Shows 128 retained alternatives, six measures relative to a baseline of one, and passage categories. Heating demand has the opposite preferred direction from the other measures. The caption avoids implying a globally optimal or planning-approved set.
- assets/gallery/design-04-studio.jpg: inspected supporting screenshot, not embedded. Confirms captured map plus five chart frames comparing floor area with the other measures in the Studio.

The formal study uses the city model alone; the workbench can add buildings from world tiles. Examples therefore differ in configuration, accessible floor area and some design extremes. Article distinguishes the screenshot from the study and does not combine their numbers.

Public image URLs are constructed from the origin and reviewed commit. Local byte identity is checked below; public HTTP availability is not established by that check.

## Quantitative evidence and boundaries

- Summary JSON contains 20 runs, 14 with nonempty retained sets. Its aggregate rule checks report 35,093 complying building pieces out of 35,093 checked. These include pieces across many candidate designs and runs, not 35,093 independent real buildings or independent external validations. The count is not needed in the article.
- Collins, wall rules, keep 0.5, seeds 1–3: maximum retained floor ratios 0.961616, 0.965388 and 0.982633; maximum street-sun ratios 1.379771, 1.483461 and 1.543257. These support rounded 96–98% floor and 38–54% sunlight gains.
- Best sunlight gains among retained designs with at least four-fifths of baseline floor: 0.160941, 0.100509 and 0.125954, supporting 10–16%.
- Corresponding minimum heating-demand ratios: 1.202549, 1.068852 and 1.158257, supporting about 7–20% more heat per floor area. No retained set reports a design below its as-built heat baseline. The article limits this result to the reported retained designs rather than asserting a theorem over all possible buildings.
- Bourke, wall rules, keep 0.5: maximum retained floor ratio 0.783812. Carlton wall rules: maximum floor ratio 2.001294 and maximum street-sun ratio 1.159021. The latter maxima can belong to different designs; the article explicitly treats them as separate alternatives.
- All rules are declared scenarios, not Melbourne planning controls. Rule compliance within the implementation does not imply legal, structural or construction feasibility.
- Lots are existing building footprints, not cadastral parcels. The measured maxima are search outcomes in that restricted representation, not proven development capacities.
- Street sun is sampled at five solar-time instants, 10:00 through 14:00 on 21 June 2026, and area-weighted. It is not annual daylight, indoor daylight, observed sunshine or a complete outdoor-comfort metric.
- Heat uses a simplified envelope balance with declared 8°C day and 4°C night temperatures, not measured local weather. No thermal storage, ventilation, internal gains, diffuse light or neighbouring-roof shading. No energy-bill, carbon-saving or annual-energy forecast is claimed.
- Street integration is a network measure. Accessible floor area is not a count of jobs, homes, people, service capacity or revealed demand. The new designs are not yet scored by collected preference data from the prior feature.
- Balanced selection rescales each measure over the found set to 0–1, with 0 best, and minimises the worst score. It is a numerical choice sensitive to the found set, not a value-neutral community optimum.
- The study explicitly says search has not converged. Pareto language is limited to found alternatives; no guarantee of a global optimum or exhaustive frontier.
- Source documentation and committed outputs were reviewed; no scientific suite, optimisation run, browser session or empirical validation was rerun for this writing task.

## Editorial validation

Results appended after checking the saved article and metadata.

- Publishing JSON parsed; title, summary, date, cover and end credits match the saved article.
- Root HEAD remains at the reviewed commit; one-commit scope and all four dependency pins verified.
- All nine listed repository sources and every GitHub article citation resolve to existing pinned Git objects.
- Key study counts and Collins floor/sunlight ranges checked against committed summary JSON.
- Three inspected images decode and match pinned Git objects byte for byte:
- design-01-balanced.jpg: 1600 x 950; SHA-256 ef427b3ac48208160dc108bdb767b9088f867c332144cf188e976923390b5266.
- design-05-front.jpg: 1600 x 1000; SHA-256 01f96b1a19bade2899286753bd959c66186c93b6ee156f68e42f34192f48fdb4.
- design-04-studio.jpg: 1600 x 950; SHA-256 332a13366e1e8de03162a442045502875109dc5432b5195263e35bf85968391d.
- Article including title, summary, captions and credits: approximately 1163 whitespace-delimited words. Summary: 49 words.
- Validation is editorial and structural, not a fresh execution or independent validation of the scientific models.
