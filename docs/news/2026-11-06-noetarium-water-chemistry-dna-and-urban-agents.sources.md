# Editorial source record

Article date and research date: 2026-11-06, Asia/Tokyo.  
Previous article: `2026-11-05-search-tools-urban-design-robotics-and-imaging.md`.  
Reviewed interval: `c4adfdfde631066623d9be38fe4f126549024a94..3e9f46349ee19ef93afcf326a9a52b1437330d7d`.

Four new root commits were reviewed:

| Commit | Scope |
| --- | --- |
| `00aa270` | Planned physical-computing domain and fourteen substrate families |
| `0cfafcc` | Urban movement, housing and occupancy models, studies and gallery |
| `c6f537e` | Programme renamed Noetarium: The Science and Humanity Infrastructure |
| `3e9f463` | Physical-computing formalism and first fluid, chemical and molecular simulators |

The endpoint supersedes the earlier same-day release-note entry saying nothing is computed yet. The current domain status is three implemented draft simulator families, eleven planned families; the general compiler and optional intermediate representation remain future work. The urban studies are dated 5 November in their retained records but entered the reviewed root history on 6 November. They were uncommitted and excluded from the preceding news article.

The current origin URL is `https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure.git`. All new article links use that repository name and the reviewed full commit. Earlier news artifacts are left unchanged.

## Repository sources

All paths below were read from the reviewed Git commit rather than inferred from their working-tree contents.

| Path | Evidence |
| --- | --- |
| `development/release-notes/2026-11-06.md` | Four updates, 9 fluid + 4 chemical + 3 molecular simulators, implementation sequence, urban additions |
| `development/decisions/0077-the-programme-named-noetarium.md` | Exact new name, rename scope, preservation of historical records |
| `README.md` | Current programme title and scope |
| `domains/physical-computing/README.md` | Current statuses, three implemented families, planned compiler and eleven further families |
| `domains/physical-computing/theory/physical-computation.md` | Restricted encoding/readout, accuracy contract, energy/material accounting |
| `domains/physical-computing/computer/README.md` | Implemented contract and cost-account structures; assumptions must be labelled |
| `domains/physical-computing/runtime/README.md` | Simulator interface, provenance, future physical-device boundary |
| `domains/physical-computing/substrates/fluids/README.md` | Maze, wave tank, convection, rotating tanks, droplets, foam, bubble logic and hydraulic economics |
| `domains/physical-computing/substrates/chemical/README.md` | BZ models, coupled cells, reaction-network programs, phase-only electrode model |
| `domains/physical-computing/substrates/molecular/README.md` | Strand-displacement model, seesaw gates, molecular predator–prey model; provisional status |
| `research/experiments/2026-11-06-first-physical-substrates/README.md` | Sixteen figure examples, checks, modelling corrections and explicit limits |
| `development/decisions/0075-agents-in-the-city.md` | Movement/housing/occupancy implementation and what Human flow currently displays |
| `research/experiments/2026-11-05-walkers-of-the-hoddle-grid/README.md` | 3.16 million simulated trips, inherited flow calibration, queues, density-independent route choices, assumed signals |
| `research/experiments/2026-11-05-households-of-the-centre/README.md`, section 6.2 and caveats | All-approved-towers scenario: 29,533 apartments; mean rent change −7.0% over 2027Q1–2030Q4; rebound; calibration limitations |
| `research/experiments/2026-11-05-owners-and-occupiers/README.md` | 1,535 buildings, 2002–2024, incentive comparisons, rejected overall fit and missing post-2020 vacancy shift |
| `data/registry/homes-victoria-rents.json` | Rental dataset identity, coverage, source workbook and archived acquisition |
| `data/registry/melbourne-building-permits.json` | Permit-data provenance; not treated as measured intervention effects |
| `docs/gallery.md`, sections 14 and 15 | Figure meanings, displayed walker count, height scaling, maze assumptions and DNA convergence captions |

## External primary sources

- Qian, L. and Winfree, E. (2011), *Scaling Up Digital Circuit Computation with DNA Strand Displacement Cascades*, Science 332, 1196–1201, DOI `10.1126/science.1200520`. [Author-hosted paper](https://www.dna.caltech.edu/Papers/seesaw_digital_circuits2011.pdf) read for the established mechanism and digital-circuit context. The PDF begins with the tail of an unrelated article; the Qian–Winfree title and abstract begin at lines 97 onward of its extracted text. The article attributes the original experimental achievement to those authors, not to Noetarium.
- Soloveichik, D., Seelig, G. and Winfree, E. (2010), *DNA as a universal substrate for chemical kinetics*, PNAS 107, 5393–5398, DOI `10.1073/pnas.0909380107`. [Primary publication](https://doi.org/10.1073/pnas.0909380107) search result read for the reaction-network construction and scaling/convergence qualifications. The PMC copy's direct open encountered a browser challenge; no claim is made to have inspected an inaccessible passage.
- Fujii, T. and Rondelez, Y. (2013), *Predator–Prey Molecular Ecosystems*, ACS Nano 7, 27–34, DOI `10.1021/nn3043572`: primary bibliographic entry located while checking the molecular simulator's provenance. The article does not make a substantive claim about this paper's experimental results.

The broad initial searches returned secondary material; it was not used as scientific evidence. No quotations or interviews were invented.

## Interpretation boundaries

- The physical-computing additions are numerical models running on conventional computing hardware. No newly constructed water, chemical or DNA device is reported. Generic device integration and a general task compiler are future work.
- Sixteen simulator examples are not sixteen validated technologies. Their checks compare model implementations with selected mathematical relationships or published model results; no independent test suite or experiment was rerun for this article.
- The capillary maze is a perfect maze with a unique connecting path. The figure does not demonstrate shortest-path selection among multiple routes, nor a speed advantage over ordinary algorithms.
- Fading memory in the wave tank concerns departures from the conserved mean water level. No new trained recognition or prediction benchmark is claimed.
- Chemical wave images illustrate a model. A spiral-like image is not itself a quantitative validation. The article reports the boundary-condition pitfall from the experiment record.
- DNA gates use declared model rates rather than sequence-derived reaction rates. Fuel/rate convergence is a simulator result on example networks, not an experimental accuracy or energy measurement.
- Energy and material accounting is a framework. The article makes no claim of measured energy savings, environmental superiority or a completed life-cycle assessment, and does not equate a critical-material supply list with environmental harm.
- Only the walkers currently appear as moving agents in Human flow. Housing and occupancy are case studies with figures; the article does not claim all three are interactive map plug-ins.
- Simulated walkers are not tracked people. Aggregate calibration and agreement with a related model are distinguished from independent predictive validation. Signals, congestion kinematics and festival demand include assumptions; the street-regime case also has a degenerate reward favouring closure.
- The housing percentage is a mean relative change for the all-approved-towers scenario, not a 7% effect of each individual tower. It is neither a forecast nor a policy recommendation. The model partly derives demand from calibration rents, lacks leases and cannot reproduce all low-income Census households.
- The occupancy model is rejected by an overall Hansen test and misses the vacancy increase after 2020. No observed owner decisions, rent contracts or causal incentive responses are claimed. Its planner's bound is for a simplified decoupled problem, so the headline 97–98% figure was not used.
- Future research, education and public benefits are prospective editorial analysis, not measured impact.

## Images

Both selected images were visually inspected and read with their committed captions:

1. Cover: `assets/gallery/physcomp-06-a-maze-solved-by-flow.jpg`. A numerical capillary network with its flowing route highlighted. Credit: Noetarium. No third-party observational dataset is depicted.
2. Body: `assets/gallery/agents-30-walkers-at-a-busy-hour.jpg`. The Human flow workbench at the illustrated simulated Wednesday hour, with 5,621 modelled walkers. Buildings are shown at one-fifth height. Credit: Noetarium; map © OpenStreetMap contributors (ODbL); pedestrian observations City of Melbourne. It does not show real people being tracked.

The chemical-wave figure `physcomp-10-a-broken-wave-curls-into-a-spiral.jpg` was also visually inspected but is not used in the article. No generated illustrations were used.

## Delivery and validation

Prepared a local article, publishing JSON and this source record. No publication, Git commit or push was performed. Existing article packages were preserved. No scientific suites or services were launched for the writing task.

Validation completed: the publishing JSON parses; the article agrees with its title, date, category, cover URL and end credits. All eleven distinct commit-pinned source/image paths in the article exist in the reviewed Git tree. Both selected working-tree images match their committed bytes. UTF-8 decoding and final newlines were checked, with no replacement characters. HEAD stayed at the reviewed endpoint, and Git status showed only the existing untracked `docs/news/` directory. The package contains an approximately 1,200-word article and a 52-word summary.

Image SHA-256 values:

- `physcomp-06-a-maze-solved-by-flow.jpg`: `af4a0ebbd26c44ff0f29723a112d071c0132311b8b92acc130302398c103fa85`.
- `agents-30-walkers-at-a-busy-hour.jpg`: `6734963a3856b63a3dc4abfaf46f56346be6e579caa9594132fc2341ce746daf`.

The web reader returned cache misses for the renamed repository page and exact raw cover URL. The remote URL, Git paths and image contents were checked locally; live public HTTP availability was not confirmed by that reader. This is not evidence that the URLs fail in an ordinary browser.
