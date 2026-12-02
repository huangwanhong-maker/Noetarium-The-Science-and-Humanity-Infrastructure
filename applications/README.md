# applications: Works That Compose the Domains

*Status: draft.* This directory is an edge at the top of the architecture. It may depend on everything, and nothing depends on it.

## 1. Purpose

An application is a complete program that people use. Where a domain holds the knowledge of one science, an application is organised by purpose, and draws on as many domains as its purpose needs. The Earth Atlas, for instance, shows the work of geography, meteorology, oceanography, geophysics, geodesy and climate on one globe.

Every application says which of the three activities it serves:

- **learning:** it shows how something works, and invites the reader to change it and watch;
- **use:** it gives numbers and pictures that can be relied on;
- **research:** it is the instrument of an open question.

## 2. Organisation

- **One directory per application,** named for what it is, not for a field.
- **Dependencies.** An application uses the domains, the foundations and the shared edges (`data/`, `visualization/`) only through their public interfaces. Its README names the domains it draws on.
- **Its own server and tests.** Each web application has its own local server and port, and its own tests of what is particular to it; the checks of the science live with the domains.
- **Its own data recipe.** `recipe.json` lists the datasets the application fetches and the products it builds, in order. `data/acquisition/recipe.py` runs it from the command line and is the quick start; the server reports it to the page at `/setup` and runs it on request, so that the page can fetch what is missing.
- **Applications do not depend on one another.** Two applications may link to each other's views, as the two atlases do, but neither imports the other.

## 3. Index

| Application | Serves | Draws on | Status |
|---|---|---|---|
| [Celestial Atlas](celestial-atlas/) — [online](http://173.212.213.207:9200/) | use, learning | metrology, astronomy, geodesy | draft |
| [Earth Atlas](earth-atlas/) — [online](http://173.212.213.207:9201/) | use, learning | geography, meteorology, oceanography, geophysics, geodesy, astronomy, climate | draft |
| [Brain Atlas](brain-atlas/) | use, learning | neuroscience | draft |
| [Spiking Simulator](spiking-simulator/) | use, learning | neuroscience (its C++ engine) | draft |
| [Complex Atlas](complex-atlas/) | learning, research | the foundations morphe and physis (its C++ engine) | draft |
| [History Complex](history-complex/) | research, learning | history (its C++ engine), the foundation morphe | draft |
| [Genome Workbench](genome-workbench/) | use, learning, research | genomics and evolution (its C++ engine, kept alive as workers of a cluster), the foundations calx and morphe; the user's files | draft |
| [Cosmopoiesis](cosmopoiesis-lab/) (its own repository, a submodule) | research, learning, use | metrology, geodesy, astronomy, geophysics, meteorology and the navigation bridge (its C++ engine, kept alive), the foundations physis and calx; the data library's terrain tiles, WMM and space weather; the visualization layer's globe (ADR 0049, ADR 0050) | draft |
| [Economy Atlas](economy-atlas/) | research, learning, use | economics (its C++ engine), the foundations calx, morphe and physis, the geography domain's projections in the page; one's own data; plug-ins in Python and C++ through the API's `science.networks` | draft |
| [Chemistry Workbench](chemistry-workbench/) | research, learning | plug-ins; the first, Symmetry and generation, on the foundations morphe (graph rewriting) and physis (point groups, stranded field theories, reaction kinetics), with its C++ engine kept alive | draft |
| [Urban Science Workbench](urban-science-workbench/) | research, learning | plug-ins; the first, Street Oceanography, on the urban-science domain and the foundations (calx's multitaper and bispectra, tyche's harmonic analysis and co-location, physis's kinematic waves, master equations and reaction–diffusion), reading Melbourne's counts, land use and weather and OpenStreetMap's declared hours; human flow, architecture and cultural analysis planned (ADR 0060) | draft |
| [Fabrica](fabrica/) | learning, use, research | anatomy (frames, parts and systems, measures, sections, vessels, knowledge) and medical imaging, on eikon, morphe and physis through its C++ engine kept alive; BodyParts3D's whole body by system, cards, cuts, a plate in the conventions of imaging, tours (ADR 0066); vessels reconstructed from images and integrated across modalities, with their measures and their agreement with a reference (ADR 0070). The Body Atlas renamed | draft |
| [Market Studio](market-studio/) (Agora until [ADR 0093](../development/decisions/0093-market-studio.md)) | use, research | the visualization layer's `workspace`, `board`, plane of a town and charts; the API's `science.board`, whose modules are its tools, and `science.markets`, the markets domain with the urban-science domain's `access` and peira's survival composed in a C++ engine: projects of market analysis on one's own data, with slices of space and time, fourteen predefined tools and scripts of one's own, layers that move with a clock, charts and boards | draft |
| [Design Studio](design-studio/) | use, learning | the architecture domain's `plan`, `programme` and `rules` through the API's `science/building.hpp`, composed in a C++ engine; the visualization layer's `plan` (the document of a drawn building, its operations, the plan as a drawing, the building in the round) and the GIS's local frame; the data library's reader of any place's buildings and ways; the astronomy domain's Sun: a building drawn by hand on any lot of any street, with its rooms, light, air and access, the rules of a declared scheme one by one, a brief, quantities, cost and heat loss told as it is drawn ([ADR 0095](../development/decisions/0095-the-design-studio.md)); its rooms furnished from a catalogue, each piece found within its room, usable and reached (the domain's `interior`), and the building walked through at eye height ([ADR 0096](../development/decisions/0096-what-stands-in-the-rooms.md)); its outside: a roof, claddings, a garden, elevations, and the sun, the sky and the daylight at its glass (the domain's `shell` and `environment`, on physis's roof; [ADR 0097](../development/decisions/0097-the-shell-of-a-drawn-building.md)); and the street it stands on, in section and along its length (the urban-science domain's `section` through `science/street.hpp`; [ADR 0098](../development/decisions/0098-the-street-a-building-stands-on.md)) | draft |
| [Category Studio](category-studio/) | learning, research, use | kategoria through the API's `science/categories.hpp`, composed in a C++ engine kept alive; the visualization layer's `categories` (diagrams of categories, cones, set-valued functors, derivations, string diagrams): experiments in category theory as a script, each statement answered with its verdict, its evidence and its drawing; eleven examples; scripts of one's own kept ([ADR 0100](../development/decisions/0100-kategoria-and-the-category-studio.md)) | draft |
| [Dynamics Lab](dynamics-lab/) | research, learning, use | kinesis through the API's `science/dynamics.hpp`, composed in a C++ engine kept alive; the visualization layer's `dynamics` (charts, maps of basins and landscapes, eigenvalues, braids, the forms of rules, paths and strands in the round): dynamical systems of every kind declared in one script, nineteen tools run on a system or a record and kept as studies with what they rest on, laws recovered from records, the catalogue's models; sixteen examples, among them case studies of turbulence and of a fluid, its chemistry and a species evolving together; projects kept ([ADR 0103](../development/decisions/0103-kinesis-and-the-dynamics-lab.md)) | draft |
| [Histos Harmonia](histos-harmonia/) | learning, use, research | The history domain's `objects` and `dependence`, musicology and philosophy through the API's `science/histos.hpp`, `sounding.hpp` and `arguments.hpp`, composed in a C++ engine asked one request a process; the visualization layer's `history` (the cone, the loom) and its 2D GIS: a record of historical objects read at a layer (established, attested, proposed) on a loom, a map with a clock and the cone of the object chosen; activities as plug-ins (inquire, present, trace, examine; practise a tuning; follow a dispute), with what is written for them; a guided path for an exhibit; and an archive's desk (what is said and by whom, holdings by their hash with rights, sources, the log, the record verified and packaged). Port 9130 ([ADR 0110](../development/decisions/0110-historical-objects-and-histos-harmonia.md)) | draft |
| [Urban Studio](urban-studio/) | research, use, learning | the API's host for project-based works (`science.studio_host`, `science.workspace`) and engine builder (`science.engines`); the visualization layer's `workspace` (its studio page), `board`, `map`, `toolbox`; plug-ins, the first on the ecology domain through `science/ecology.hpp`, the second on sociology and social provision through `science/society.hpp`, the third on industrial ecology and civil engineering's water through `science/materials.hpp` and `science/water.hpp`, the fourth on nomos's appraisal through `science/appraisal.hpp`: the analysis of cities and the life in them, project by project, with tools brought by plug-ins or written as scripts, boards, and placed tables opened in the Urban Science Workbench as records in space and time; six examples, Melbourne's urban forest, New York's street trees, time and care in Europe, the material stock of Melbourne's centre, the EU's emissions by final demand and EPANET's Net3 ([ADR 0106](../development/decisions/0106-industrial-ecology-founded.md), [ADR 0107](../development/decisions/0107-civil-engineering-founded-water-networks.md), [ADR 0108](../development/decisions/0108-appraisal-futures-and-the-agreement-of-coders.md), [ADR 0102](../development/decisions/0102-the-urban-studio.md), [ADR 0104](../development/decisions/0104-sociology-founded-time-and-relations.md), [ADR 0105](../development/decisions/0105-social-provision.md)) | draft |
| [Archive Studio](archive-studio/) | use, research, learning | the API's host for project-based works, given routes of its own, and the visualization layer's studio page, given views of its own; symploke through the API's `science/linked.hpp`, composed in a C++ engine asked one request a process; the visualization layer's `linked` (graphs, coloured Turtle and SPARQL, Web Annotations); the data library's catalogue of the CESSDA Data Catalogue: an archive as a project, its holdings of every kind kept with their digests, seen, heard or read, described and annotated as linked data, and that linked data drawn, queried, checked by shapes and reasoned over ([ADR 0119](../development/decisions/0119-the-archive-studio.md)) | draft |
| [Law Studio](law-studio/) | use, learning | the API's host for project-based works and the visualization layer's studio page, with routes and views of its own; the law domain (`schemes`, `authority`, `issues`, `norms`, `exhibits`, `proof`) with apodeixis, tekmerion and archeion through the API's `science/law.hpp`, composed in a C++ engine kept running; `science.recognise` and `science.models` for what a language model proposes; the visualization layer's `evidence`; the data library's `legal_texts`: a matter as a project for legal practice, its evidence kept and recognised, the law it is read under stated clause by clause from its official texts, its open terms read with the courts, each question answered with what it rests on, and the plan of proof; international privacy law first ([ADR 0121](../development/decisions/0121-the-law-studio.md)) | draft |
| [Policy Studio](policy-studio/) | use, learning | the API's host for project-based works and the visualization layer's studio page, with routes and views of its own; the policy domain (`change`, `evidence`, `transfer`, `options`, `adoption`) with peira, tekmerion, nomos and tyche through the API's `science/policy.hpp`, composed in a C++ engine kept running; `science.models` for a theory a language model drafts; the visualization layer's `policy`: a question of policy as a project, its theory of change drawn with each claim as far as it is shown, the studies for a claim pooled and graded by a declared scheme, the argument for a place, the options, and the decision to adopt, reject or study first; the BCG trials read for an invented district first ([ADR 0122](../development/decisions/0122-the-policy-studio.md)) | draft |
| [Multilateral Phronimos](multilateral-phronimos/) | use, research | the API's host for project-based works and the visualization layer's studio page, with routes and views of its own; the diplomacy domain (`relations`, `partnerships`) with nomos (voting power, bargaining, the nucleolus) and tyche (ideal points) through the API's `science/multilateral.hpp`, composed in a C++ engine kept running; the visualization layer's `multilateral`: an undertaking among parties of every kind drawn as a round with no head, its relations as threads with what the record does not observe marked as such, its trajectory as strands; a partnership's commitments and each party's benefit by its own criteria; decisions and the arrangement's own diagnostics; the power of the rules bodies decide by; votes and bargaining; the Migration Multi-Partner Trust Fund from IATI and an invented basin partnership first ([ADR 0132](../development/decisions/0132-diplomacy-and-multilateral-phronimos.md)) | draft |
| [Koinonia](koinonia/) | use, research | a general framework for societies of groups (ADR 0199): persons and agents form groups, groups form groups within themselves by one procedure at every depth, and each group makes its own law by bills; a node with a root group whose registrar is a person, a gateway for agents of any provider, and a civic page (the society as rounds within rounds, a hall for each group, the desk, the registry office, the gazette, the household, the founding studio); every act put to a group's own rules by thesmos's fold through the API's `science.communities`; the studies made with it (the first cases, ADR 0169; two books) in `studies/`; port 9230 |
| [Tabula](tabula/) | research, use | the visualization layer's `board`; the API's `science.board`, whose modules get the data library's data and run models on a board; subjects as plug-ins of kinds of note, templates, cards and modules: market analysis the first, with research, the city in three dimensions (the 3D GIS), agents and history (the history domain's canons) ([ADR 0090](../development/decisions/0090-a-board-for-thought.md)); and an agent, a language model that works on a board from what is said, by the board's operations and the plug-ins allowed, with the person's own key ([ADR 0091](../development/decisions/0091-an-agent-on-the-board.md)) | draft |
| Orbital sandbox | learning | astronomy | planned |
| Ephemeris calculator | use | metrology, astronomy | planned |
| Map projections | learning | geography | planned |
| Terrain and watersheds | learning | geography | planned |
| Remote sensing | learning | geography | planned |
| Land-use atlas | use | geography | planned |
| Rotating tank | learning | oceanography, meteorology | planned |
| Ocean-profile explorer | use | oceanography | planned |
| Weather maps | learning | meteorology | planned |
| Atmospheric soundings | learning | meteorology | planned |
| Foucault pendulum | learning | geodesy | planned |
| Tide-predicting machine | learning | tides | planned |
| Tide predictor | use | tides | planned |
| Sight-reduction trainer | learning | navigation | planned |
| Route planner | use | navigation, geography | planned |
| Air–sea exchange | learning | air-sea | planned |
| Energy balance | learning | climate | planned |
| Milankovitch cycles | learning | climate, astronomy | planned |

The two atlases run online on the project's server (the links above), and on any computer with Git and Python in a few lines: the Quick Start of the [repository's README](../README.md#quick-start), or of each atlas's own.

The planned applications in brief:

- **Orbital sandbox:** two-body and n-body motion, Kepler's laws, perturbations.
- **Ephemeris calculator:** tables of positions in any time scale and reference frame.
- **Map projections:** projections and their distortions.
- **Terrain and watersheds:** terrain models, slopes, drainage networks and basins.
- **Remote sensing:** satellite imagery, its correction, band combinations and land-cover classification.
- **Land-use atlas:** population, settlement and land use, mapped and analysed.
- **Rotating tank:** shallow water on a rotating sphere, with Kelvin and Rossby waves; the same dynamics hold in the atmosphere.
- **Ocean-profile explorer:** temperature and salinity profiles from Argo floats.
- **Weather maps:** geostrophic wind, fronts and cyclones on real analyses.
- **Atmospheric soundings:** radiosonde profiles, thermodynamic diagrams and stability.
- **Foucault pendulum:** the rotation of the Earth made visible.
- **Tide-predicting machine:** a digital version of Kelvin's machine, each constituent a wheel and the tide their sum.
- **Tide predictor:** predictions for any tide gauge with a harmonic analysis.
- **Sight-reduction trainer:** a position from star sights by spherical trigonometry.
- **Route planner:** great-circle and rhumb-line routes on charts.
- **Air–sea exchange:** wind stress, heat and gas fluxes, and the growth of wind waves.
- **Energy balance:** the Earth's radiation budget and the greenhouse effect, from a single-layer model.
- **Milankovitch cycles:** the Earth's orbital elements, insolation and the ice ages.
