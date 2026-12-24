# Editorial source record — service access, street networks and population

## Scope

- Previous reviewed root: 7a23ac45a6af170617eaa286a0186874bd8caa68 (geometric syntax article).
- Reviewed root: e7dc11f9c52e8185accc7dd235cf8d0389698f71.
- Three subsequent root commits:
  - 8863a9592b07b3584cc1f7936cac35dca7be72db: street configuration and Melbourne walkers, ADR 0084.
  - 89129e25f21a241749c0b2004ab47027d83dcf7e: peira stage two and demography, ADR 0085.
  - e7dc11f9c52e8185accc7dd235cf8d0389698f71: access to services, ADR 0086.
- Submodule pins: morphe c8b4fc715af6fb4d375205d3a2cc3da60e3f7a3e; peira b2e6cc2771e88a81ccb22575acb382e565ef326d; tyche 0dd2e833fa48b02379a156dd5951b0465f35fca6; nomos ba218ce959ef31c6c2f7292406fa7374e7f851d3; heuresis d267ccdb9c7b3f18a0f08c5777f16e7c87ada277.
- Local article preparation only. No commit, push, publication or source-code changes. Existing news files and the unrelated temporary note are left untouched.

## Reviewed repository sources

Root sources at the reviewed revision:
- development/release-notes/2026-11-09.md
- development/decisions/0084-the-configuration-of-streets.md
- development/decisions/0085-demography-on-peira.md
- development/decisions/0086-access-to-services-and-unmet-need.md
- research/experiments/2026-11-08-street-configuration/README.md
- research/experiments/2026-11-08-street-configuration/results/results.json (targeted fields parsed)
- research/experiments/2026-11-08-street-configuration/analyse.py (targeted regression and held-out score implementation)
- applications/urban-science-workbench/plugins/access/README.md
- applications/urban-science-workbench/plugins/access/layers/services.js (targeted service classification and supply approximation)
- data/acquisition/services.py (targeted population-window extraction)
- domains/demography/README.md
- docs/gallery.md, sections 21 and 22

Peira at its pinned revision:
- README.md
- quasi/README.md
- graphs/README.md
- cohorts/README.md

## Visual evidence

Opened and visually inspected these local images, with Git-object byte identity checked below:
- assets/gallery/access-01-melbourne-care-foot.jpg: cover and first article image. Shows health, on foot, 15 minutes; 651,312 included people; 166,043 beyond the window left out; 55% within reach; 168 mapped health-service buildings. Hatching and window exclusion are explained in the caption.
- assets/gallery/config-04-against-walkers.jpg: second article image. Left panel has 87 counters; right panel is the separate 16-counter comparison, with walking-model held-out R-squared -0.80 and configuration approximately zero. The caption keeps those samples distinct.

Public image URLs are constructed from the repository origin and reviewed commit. Local object existence and image integrity do not establish public HTTP availability; that was not verified for this package.

## External primary sources

- Luo, W., and Wang, F. (2003). Measures of spatial accessibility to health care in a GIS environment: Synthesis and a case study in the Chicago region. Environment and Planning B: Planning and Design, 30(6), 865–884. https://doi.org/10.1068/b29120
  - Bibliographic record opened: https://repository.lsu.edu/geoanth_pubs/413/
  - The record confirms authorship, title and publication details; it does not provide the full article. The project's implementation account supplies the two-step calculation details. The article attributes the established method rather than claiming invention by Noetarium.
- JRC GHS-POP R2023A catalogue: https://human-settlement.emergency.copernicus.eu/ghs_pop2023.php
  - Opened to confirm the product family. The source code identifies the 2025, 30-arcsecond raster. Article calls these population estimates, not a contemporaneous enumeration.
- Official SDG 9.1.1 metadata: https://unstats.un.org/sdgs/metadata/files/Metadata-09-01-01.pdf
  - Consulted for the rural-access definition. The article omits this secondary feature because the implementation approximates all-season roads using road classes and does not establish actual passability.

## Claim boundaries

- Accessibility is potential reach to mapped, classified buildings, with floor space as a supply proxy. It is not observed treatment access, actual clinical capacity or a direct estimate of unmet medical need.
- Melbourne 55%, road 100%, shops 83% and Freetown 37% are rounded project-reported demonstrations in particular loaded windows. Do not treat them as municipal statistics or rank cities' health systems using them.
- People beyond loaded street coverage are excluded, not classified as unserved. Missing facilities can reduce apparent access; travel simplifications, centroid placement and other modelling choices can shift it in either direction.
- Walking is fixed-speed, road speeds are free-flow by class. No traffic, signals, gradients, one-way restrictions, ferries, public transport or opening hours. Floorspace is footprint area times estimated storeys, not measured staffing or appointment availability.
- The pedestrian study is draft project research. Its four primary tests are documented in the project record, not independently registered preregistration. The article says none passes correction for multiple comparisons; it does not say all exploratory results are null.
- Primary NAIN 800 m: rho 0.2241, fitted R-squared 0.02277, leave-one-out R-squared -0.02886, Holm-adjusted p 0.14799. A selected edge-safe exploratory subgroup has a weak positive held-out score; no blanket claim that every configuration test scores below zero.
- The 87-counter analysis and older-model 16-counter comparison are distinct. The earlier temporal fit of 0.72 is not spatial predictive performance. The -0.80 result concerns daily totals across locations in the new held-out comparison.
- Central-city sampling, network clipping and footpath-to-segment matching limit generalisation. No claim of refuting Space Syntax or proving that destinations causally explain the residuals.
- Peira supplies estimators and graph operations under assumptions. It does not automatically identify causes or verify effects of any particular real policy.
- Demography has mathematical checks and controlled examples; real demographic-table ingestion and migration are listed as future work. Demographic projections are not yet connected to the service-access display.
- No scientific suite, simulation, data acquisition or browser application was rerun for this news task. Scientific findings and check counts remain attributed to the committed project records.

## Editorial validation

Validation results are appended after checking the saved article and metadata against Git objects.

- Saved JSON parsed successfully; title, summary, visible credits and cover match the article.
- Root HEAD and three-commit scope verified. All five submodule pins match root Git links.
- 12 reviewed root sources and four peira sources match pinned Git objects after normalising Windows line endings.
- Every GitHub article source link resolves to an existing local Git object. Both images decode and match pinned Git objects byte for byte.
- access-01-melbourne-care-foot.jpg: 1500 x 950; SHA-256 16e6527823338ff0208341ed960126226d6e2c114e35d04bf70451c403de8093.
- config-04-against-walkers.jpg: 1600 x 1000; SHA-256 1b7dd975e732dc04e6be25b00899a7885b8cf50a425bc5369317bc585095a85d.
- Article length including title, summary, captions and credits: approximately 1156 whitespace-delimited words. Summary: 49 words.
- Validation was editorial and structural; scientific results were not independently reproduced.
- At the final status check, peira also contained concurrent uncommitted work in quasi/include/peira/quasi/staggered.hpp and a new interference/ directory. These files were not edited by this news task and are outside its committed review scope. Root HEAD and peira HEAD remained at the reviewed pins.
