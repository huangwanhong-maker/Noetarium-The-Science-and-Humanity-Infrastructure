# Editorial source record

Reporting date: 31 October 2026 (Asia/Tokyo). Article: `2026-10-31-robot-simulations-and-earth-interior.md`. CMS fields: `2026-10-31-robot-simulations-and-earth-interior.publishing.json`.

## Scope

The previous article's reviewed endpoint, recorded in the conversation, was `ec472b240c1be9f4a84879e8528bd88a34c4c3f9`. The new root endpoint is `e7e810baa608bd75b1c3342eb8292f87f1f68bb4`. Seven new root commits were reviewed:

- `373dc66`, 29 October: group grammars and expanded genome analysis (ADR 0047; the design note itself is dated 25 October).
- `6f4bfae`, 29 October: the world view and fields around a point in Cosmopoiesis.
- `78b1a0f`, 29 October: field visualization, robotics, vehicle dynamics and inference (ADRs 0053–0054).
- `0e4f36b`, 30 October: CRUST1.0/PREM composition and sections beneath a place (ADR 0055).
- `248ee96`, 30 October: gallery expansion and a correction to flights to the current view.
- `e3762aa`, 30 October: Serendip Commons Society stewardship and contributor terms (ADR 0057).
- `e7e810b`, 31 October: articulated robots and their environments (ADRs 0058–0059).

The companion Cosmopoiesis repository was reviewed at `a35386db596cb248269ef48faf9243fa4d2126cd`, following the previous article's endpoint `a6217fcdba6b87002f6f92c6f6ab299b069442ed`. Its latest commit fixes state left behind when switching between robot models. This usability correction is included in the reviewed scope but is not a separate scientific result. The root `.gitmodules` still does not register Cosmopoiesis, so the article calls it a companion environment rather than asserting that it is an installed root submodule.

Reads of project evidence used commit-pinned `git show`. Existing uncommitted changes, including Economy Atlas work, urban-science/street work, an Urban Building Workbench and dirty foundation submodules, were excluded. The previous `docs/news` directory was absent at the start of this task; only this new article package was created there. No prior article was reconstructed or overwritten.

## Project evidence and interpretation

### Robotics and the environment

- Root release notes for 30 and 31 October, ADRs 0058–0059, `domains/robotics/README.md`, and `domains/robotics/theory/legged.md` support the main story. Cosmopoiesis's 31 October release notes were checked at its separate endpoint.
- The rabbit is a model of a plausible 1.69 kg mechanism, not evidence of a fabricated or tested physical robot. Its parameters are not manufacturer datasheets. The ankle torque check explains refusal to hop on Earth. The seated ankle's 12.4 W copper loss is a project calculation and an identified design concern, not a measured thermal test or an independently reproduced benchmark.
- The three methods are a variational integrator, Runge–Kutta and semi-implicit Euler. Their documented agreement and energy residuals concern a particular numerical example. The article does not declare one method universally superior and does not equate numerical agreement with physical validity.
- Current articulated dynamics are planar: the rabbit and quadruped move in a sagittal plane, the fish in a horizontal plane. The globe's terrain is not fully coupled to foot placement; detailed terrain traversal and spatial articulated dynamics remain outside the implemented scope described by these records. True simulated pose is still supplied to controllers; complete state estimation from physical sensors is not established.
- ADR 0059 distinguishes a presumed probability law (`model`), a seeded realization used by the simulated environment (`synthetic`), sensor readings and a conditioned estimate. Ground learning is Gaussian conditioning, not a neural locomotion policy. The quadruped example's 0.15 prior, 0.296 local estimate, 0.317 simulated truth and 400 readings are read from the committed gallery and its image `cosmo-27-dog-ground.jpg`. They must not be reported as measured Greenland friction.
- Ground class comes from CRUST1.0's coarse ice/sediment/rock/water classifications. Contact parameters are assumed and labelled; their fine spatial variation is constructed. The article makes no claim that CRUST1.0 measures friction or supplies accurate local walking terrain.
- The fish's water model uses strip theory, added mass and drag. The project reports a Strouhal number near 2.5 and identifies missing reactive thrust associated with the tail's wake. The drawn wake is not a solved three-dimensional fluid-flow field. The article attributes the discrepancy to the project and independently sources the biological comparison.
- ADR 0054 and gallery `cosmo-13-rover.jpg` support the rover example: a kinematic survey over the lunar reference sphere, 4,486 m, 449 vector readings over 12 waypoints, with a hidden field composed of T2015_449 plus a synthetic unresolved component. This is not an actual lunar mission. Posterior calibration is conditional on the assumed probabilistic model; the article does not present the displayed 0.02 nT uncertainty as real instrument accuracy.

### Earth structure and genome analysis

- ADR 0055 and gallery `cosmo-19-beneath-japan.jpg` support the section and column views. CRUST1.0's one-degree columns supply the crust; the implementation uses isotropic PREM below the Moho. The source's constant cell values are kept visible. The model combines mean-sea-level depth with PREM spherical depth without an ellipticity correction; full three-dimensional mantle tomography is not implemented. The article does not call these sections new observations, an earthquake forecast or high-resolution local geological mapping.
- Global CMT supplies earthquake centroids near the section. These are catalogue estimates, distinct from the modelled material layers. Surface/sea-floor geometry and interior model resolution differ.
- ADR 0047, the Genome Workbench README, and the RNA module README support the Grammar view and the new methods. The implementation documents eleven amendments to the preliminary manuscript. RNA secondary structures are represented by non-crossing pairs; the grammar models omit stacking energies, pseudoknots and other detailed folding physics. Probability underflow at longer sequences is another documented limitation. The story does not claim a new biological discovery, clinical validation or a universal speed-up from group symmetry.

### Stewardship

- ADR 0057, the 30 October release notes and the committed contributor record describe the project becoming a project of Serendip Commons Society, with copyright retained by contributors and the MIT licence unchanged. The article attributes this arrangement to the project record, without making independent legal findings about incorporation, tax status, licence enforceability or governance compliance.
- The Society's project page, `https://serendip.ngo/science-infrastructures/`, was requested through the web tool but was inaccessible there. It is not presented as independently inspected evidence. The article links the reviewed, committed decision instead.

## Visual review and credits

Six committed gallery images were inspected: `cosmo-23-rabbit-world.jpg`, `cosmo-27-dog-ground.jpg`, `cosmo-25-fish.jpg`, `cosmo-19-beneath-japan.jpg`, `cosmo-26-dog-ice.jpg`, and `cosmo-13-rover.jpg`. Four appear in the article, all linked to the reviewed root commit. The image files used for inspection are checked against their committed git blobs during editorial validation.

- Cover: `cosmo-23-rabbit-world.jpg`, a rendered robot and a local simulation strip at Reiner Gamma. Lunar imagery: NASA/GSFC/ASU LRO WAC via NASA Trek; terrain sources include NASA LRO LOLA. The article labels it as simulation.
- Quadruped: `cosmo-26-dog-ice.jpg`, showing the body, panel and sensor marks on a simulated ground strip. CRUST1.0 supplies the ice classification; it supplies no measured friction at the feet. Globe imagery sources remain covered by the gallery's source-specific terms.
- Fish: `cosmo-25-fish.jpg`, with a sea-temperature overlay from GHRSST Level 4 MUR (NASA JPL/PO.DAAC, via NASA GIBS). The red surface is a data visualization, not natural water colour. Marks depicting the tail's action are not a full fluid simulation.
- Earth section: `cosmo-19-beneath-japan.jpg`, with CRUST1.0, PREM and Global CMT. The screenshot's footer includes a lunar-layer attribution even while showing Earth, so it was not used to identify the active Earth image layer. The caption points to the full committed gallery credits: NASA VIIRS/Blue Marble/Black Marble via GIBS, and EOX Sentinel-2 cloudless 2016 (CC BY 4.0; contains modified Copernicus Sentinel data 2016), as applicable to the displayed Earth layers. The exact Earth layer is not asserted from the footer.

The gallery states that project screenshots are MIT-licensed except the specifically identified Pangu-Weather images, none of which is used here; underlying data and imagery retain their own terms. No image was generated or edited for this article.

## External primary sources

- Laske and colleagues, CRUST1.0 project page: https://igppweb.ucsd.edu/~gabi/crust1.html — grid resolution, layered structure and source-model interpretation.
- Dziewonski and Anderson (1981), *Preliminary reference Earth model*: https://www.sciencedirect.com/science/article/pii/0031920181900467, DOI `10.1016/0031-9201(81)90046-7` — radial Earth model. The EarthScope model description was also consulted: https://data.earthscope.org/app/products/portal/emc_model_viewer.html?id=EMC-PREM.
- Global CMT Project: https://www.globalcmt.org/ — the earthquake catalogue and moment-tensor source estimates.
- Taylor, Nudds and Thomas (2003), *Flying and swimming animals cruise at a Strouhal number tuned for high power efficiency*: https://pubmed.ncbi.nlm.nih.gov/14562101/, DOI `10.1038/nature02000` — the 0.2–0.4 comparison for efficient cruising. The article avoids making that range universal for every animal or swimming behaviour.

## Editorial verification

Checks cover JSON parsing, title/date/cover consistency, four image references, article-end author/editor/contact details, UTF-8 integrity, the presence of the three deliverables, and the existence of linked repository paths at the specified commit. The reviewed root and companion HEAD values are checked again before delivery. No scientific or application test suites were rerun, and no runtime smoke test or physical experiment was performed for this writing task. Numerical findings remain explicitly project-reported.

Commit URLs are checked against local git objects; public HTTP availability of every exact commit URL is not asserted. Prospective benefits for engineering, research and education are editorial interpretation, not evidence of adoption or validated performance. No code was changed and no publication, commit or push was performed.
