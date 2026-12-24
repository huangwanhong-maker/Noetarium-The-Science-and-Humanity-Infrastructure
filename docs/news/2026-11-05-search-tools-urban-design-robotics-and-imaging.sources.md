# Editorial source record

Research and article date: 2026-11-05, Asia/Tokyo.  
Previous article: `2026-11-01-genome-analysis-expression-models-and-new-york.md`.  
Review interval: `2eee15b64e11414f5f9ae2eea4b2bebe2f6e2d25..c4adfdfde631066623d9be38fe4f126549024a94`.

The article covers 17 root-repository commits recorded on 4–5 November. Its main focus is the search experiments at the end of that interval, with context from the new anatomy, medical-imaging, urban and economics capabilities. It is a reported overview, not an exhaustive changelog.

## Commit scope

| Commit | Addition |
| --- | --- |
| `3ab811c` | Cosmopoiesis registered as a submodule |
| `0c09e9d` | Quantitative economics toolbox and foundations |
| `1e4de99` | Economy Atlas presentation and figure export |
| `9a9a2bb` | Event Spacetime; Urban Science Workbench naming |
| `be342b1` | Body Atlas and anatomy domain |
| `55cc06d` | Place naming, disputed areas and 2D GIS |
| `3661ffa` | Models of the district's historical record |
| `4fee5ea` | eikon, medical imaging and Fabrica |
| `8218f64` | Anatomy gallery presentation |
| `485f82c` | Planning under partial observation, agents and surface maintenance |
| `f2850c3` | Female reference anatomy in Fabrica |
| `42ce8af` | Economy Atlas perception and decision tools |
| `4153cb9` | heuresis search foundation |
| `cfdcbf1` | Configurable robot controller gains |
| `0f4169c` | Fourteen initial search case studies |
| `512477b` | Search-library corrections prompted by experiments |
| `c4adfdf` | Shared district-economy problem and three modelling studies |

Repository text was read with `git show` or `git cat-file` at the reviewed endpoint. Existing uncommitted urban agents, movement, housing and occupancy work, its experiments and its `agents-*` gallery images were excluded. Existing news files were preserved.

## Claim sources

All paths below are relative to the root repository at the reviewed commit. Article hyperlinks pin that complete commit identifier.

| Source | Supported claims |
| --- | --- |
| `development/release-notes/2026-11-04.md` | Fabrica, reference anatomies, separate four-case CT baseline, Event Spacetime, maintenance and economics additions |
| `development/release-notes/2026-11-05.md` | Search collection, experiments, subsequent corrections, Decisions view |
| `development/decisions/0073-the-search-foundation-heuresis.md` | Reusable search, ask/tell separation, keyed randomness, provenance and multiple objectives |
| `research/experiments/2026-11-05-designing-a-district/README.md` | Five objectives; 192 of 209 designs in NSGA-III seed 1; model limitations; figure 54 |
| `research/experiments/2026-11-05-a-district-economy-the-problem/README.md` | One economic problem, 61 frontages, shared assumptions and three representations of people |
| `research/experiments/2026-11-05-a-district-economy-as-a-flow/README.md` | Calibration, conservation, 367 versus 20,000 evaluation comparison, limited identification of directional flows, retail concentration |
| `research/experiments/2026-11-05-a-district-economy-as-a-field-theory/README.md` | Field model, uncertainty, economic objective and reduced access to needs |
| `research/experiments/2026-11-05-a-body-learns-to-move/README.md` | Approximately 28% lower simulated cost of transport; speed; one body, surface and gravity setting |
| `research/experiments/2026-11-05-keplers-third-law/README.md` | Thirty runs per configuration; unit-aware formula search; ephemeris-derived quantities; constraints already narrow the answer |
| `research/experiments/2026-11-05-tuning-an-image-pipeline/README.md` | Two tuning phantoms, three held-out phantoms, failures and successful alternatives; no patient evaluation in this experiment |
| `docs/gallery.md`, sections 13.4, 13.13, 13.14 and 13.18 | Robot, vessel and city figure descriptions and credits |

The Decisions view's design record is linked as the detailed source for the additions summarised in the release notes. The article's numerical claims are supported by the experimental reports. The committed flow-study `results/summary.json` and imaging-study `results/held_out.csv` were also inspected: the former records the changes in modelled surplus, mix and access, while the latter records zero recovery for the best-mean pipeline on held-out phantom 4. No new simulation or independent reproduction was performed for the writing task.

## External primary-source checks

- [JPL planetary and lunar ephemerides](https://ssd.jpl.nasa.gov/planets/eph_export.html): checked the nature of the DE440 ephemeris and its representation of positions and velocities. The article calls the experiment's inputs ephemeris-derived quantities, rather than raw observations or newly discovered celestial dynamics.
- [The Medical Segmentation Decathlon](https://www.nature.com/articles/s41467-022-30695-9), Antonelli et al., *Nature Communications* (2022), DOI `10.1038/s41467-022-30695-9`: primary publication checked for the benchmark's purpose and hepatic-vessel CT data. This paper supports dataset provenance, not the project's reported Dice result. The standalone benchmark website timed out.
- [Human Reference Atlas 3D Reference Object Library](https://humanatlas.io/3d-reference-library): official search result confirmed Visible Human male/female origins; the script-rendered page had no readable body through the web tool. Exact imported anatomy counts were therefore not asserted in the article.
- [City of Melbourne CLUE definitions](https://data.melbourne.vic.gov.au/api/datasets/1.0/blocks-for-census-of-land-use-and-employment-clue/attachments/clue_definitions_1_pdf/) and [CLUE block dataset](https://data.melbourne.vic.gov.au/explore/dataset/blocks-for-census-of-land-use-and-employment-clue/table/): primary source records located for dataset provenance. The article's model interpretations come from the committed experiments.

No secondary news report was used as evidence for scientific results. No interviews or quotations were invented.

## Interpretation and limitations

- Eighteen case-study records include the shared district-economy problem record; this is not a claim of 18 independent validations. The search gallery has 89 figure assets.
- All numerical experiment results are project-reported. Reading a committed result or its documentation is not an independent rerun or peer review.
- The five-objective district experiment uses simplified shadows, heating and walking. Heritage, ownership, costs and planning rules are omitted. The 192/209 count applies to one reported algorithm seed and the defined objectives.
- The 367/20,000 comparison uses equivalent evaluations as defined by the flow study. It compares search methods within one model. Absolute economic values from the three different pedestrian models are not interchangeable; the article does not compare them as measured revenue.
- The field model does not establish people's motives or reliable directional traffic. Economic parameters and attraction effects contain assumptions. Retail concentration is a consequence of those choices, not a recommendation for Melbourne.
- Robot improvement is in simulated cost of transport at similar speeds, not a measured hardware efficiency or a demonstration on lunar terrain. The recorded experiment predates the later controller-gain configuration change; no claim is made that it was rerun after that change.
- The Kepler exercise uses physically constrained expressions and ten ephemeris-derived orbits. It is controlled rediscovery; dimensional analysis makes this search easier by construction. No claim of autonomous discovery of a new physical law is made.
- The vessel-search experiment uses synthetic phantoms only. Some tuned pipelines generalise within that tiny family and others fail. The four-case real CT result is a separate baseline from the imaging release, not a clinical evaluation of the tuned phantom pipelines.
- Anatomy reference bodies do not represent population-wide anatomical variability. The female dataset has documented missing skeletal structures.
- Economic regimes are statistical estimates. The effects of support/restraint and policy rewards are assumptions, not established causal effects or policy advice.
- Public and scientific benefits at the article's end are prospective editorial analysis. Independent replication and broader observational testing remain necessary before those benefits can be demonstrated.

## Images

Both selected images were visually inspected. They are existing committed scientific figures, not generated illustrations or screenshots of uncommitted features.

1. Cover: `assets/gallery/search-54-six-designs.jpg`. Six modelled district designs, same scale. Figure credit: The Science Infrastructures; map geometry © OpenStreetMap contributors (ODbL); building data City of Melbourne CLUE (CC BY 4.0). The caption identifies the illustration as a computational experiment and describes the alternatives and their objectives.
2. Body image: `assets/gallery/search-48-vessel-reconstructions.jpg`. Held-out synthetic phantom 4 and four reconstruction pipelines. Credit: The Science Infrastructures, using eikon phantoms. The all-missed example is the pipeline selected by its mean training score; other methods in the same image recover vessels.

## Delivery

Prepared an article, publishing JSON and this source record under `docs/news/`. No publication, Git commit or push was performed. Scientific suites and application services were not run for this editorial task.

Validation completed: the JSON parses; title, date, category, credits, contact and cover agree with the article; all 12 distinct commit-pinned source/image paths exist in Git. The reviewed tree contains 18 case-study README records and 89 search figures. Article length is approximately 1,250 words including captions, citation labels and credits; summary length is 52 words. UTF-8 decoding found no replacement characters. HEAD remained `c4adfdfde631066623d9be38fe4f126549024a94` through validation, and the origin URL matches the article links.

The selected images match their committed bytes. SHA-256 values:

- `search-54-six-designs.jpg`: `aacfd6373da54fd9f3f9b20efcffd21f30c235a66ce9455602d86e837650ae33`.
- `search-48-vessel-reconstructions.jpg`: `0a86fc8abfbf94c6973244c105d604a54b99537ffa14d81d33f5c55f7ddfe1fc`.

The web reader returned a cache miss for the exact public cover URL. Its Git path, image content and repository URL were verified locally; live public HTTP delivery was not confirmed by that reader. This does not establish that the URL is unavailable to ordinary browsers.
