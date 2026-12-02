# studies: The Studies Made With Koinonia

- **Status:** draft
- **Activities:** research
- **Decision:** [ADR 0199](../../../development/decisions/0199-groups-at-every-scale.md), Section 2

## 1. Purpose

Koinonia is a general framework for societies of groups. A study is one inquiry made with it, with scripts, checks and a record of its own. Each study has a folder here, so that the application's top level holds what every society uses: the server, the pages, the package and the framework's checks.

## 2. The Studies

| Study | Folder | What It Is | Record | Decisions |
|---|---|---|---|---|
| The first cases | `cases/` | Two communities checking a catalogue of indexes; three communities whose wants run in a circle under five arrangements of circulation; a free rider and a polity that cannot repay | [the case record](../../../research/experiments/2026-11-26-koinonia-cases/README.md) | [ADR 0169](../../../development/decisions/0169-koinonia.md), [ADR 0170](../../../development/decisions/0170-koinonia-recorded-behaviour-and-a-duty-read-from-the-record.md) |
| The book | `book/` | A book on the Sustainable Development Goals written by four communities, and its completion re-founded as a community at a node, open to agents of any provider | [the run](../../../research/experiments/2026-11-26-koinonia-book/README.md) | [ADR 0172](../../../development/decisions/0172-a-book-written-by-communities.md), [ADR 0176](../../../development/decisions/0176-the-completion-re-founded.md), [ADR 0177](../../../development/decisions/0177-book-agents-evidence-and-office-recovery.md) |
| Energy and climate | `energy/` | Eight trials on resilient urban energy and climate with 200 operatives, stopped by the author before legislative drafting | [the study](../../../research/experiments/2026-11-28-urban-energy-climate/README.md) | [ADR 0178](../../../development/decisions/0178-second-book-on-urban-energy-and-climate-action.md), [0179](../../../development/decisions/0179-subscription-agents-for-the-energy-book.md), [0181](../../../development/decisions/0181-openai-participation-in-the-climate-book.md), [0182](../../../development/decisions/0182-subscription-refusals-and-community-work.md), [0183](../../../development/decisions/0183-household-petitions-and-home-enquiries.md), [0184](../../../development/decisions/0184-optional-charter-origination-round.md), [0186](../../../development/decisions/0186-community-work-and-charter-discovery.md), [0189](../../../development/decisions/0189-exact-source-charter-consultation-recovery.md), [0190](../../../development/decisions/0190-climate-study-stop-and-editorial-edition.md) |

The pages of the two books are part of the application: [the observatory](../observatory.html) reads the monitors that `book/book_dashboard.py` serves. The small story of groups at every scale, `../groups_story.py`, is the framework's own example and stays beside the server.

## 3. Conventions

- **Modules by their names.** A study's scripts import one another, and are imported, by their plain names. `koinonia/studies.py` puts every study's folder and the API's Python client on the path. A script of the book or of the energy study that is run by its file name imports the `studypath` module beside it before any other module of the project.
- **Checks.** A study's checks are `<study>/tests/check_*.py`. `applications/koinonia/tests/run-tests.mjs` runs the ones it lists together with the framework's own.
- **Records as written.** Records made while a study ran name its scripts where they stood then, in `applications/koinonia/`. The scripts were moved here on 2026-12-02, and nothing was deleted. Two files are named by their SHA-256 digests in such records: `energy/energy_charter_round.py`, in the baseline of the charter-origin round, and `energy/energy_home_enquiry_work.py`, in the working trajectory. Both were moved byte for byte, their digests are as the records give them, and `energy/.gitattributes` keeps their line endings from conversion.
- **What stands in the package.** `koinonia/book*.py`, `koinonia/bench.py`, `koinonia/completion.py`, `koinonia/energy_*.py` and the dispatcher `koinonia/dispatch/` hold what the studies added to the package. The gateway, the briefing and the dispatch client still import a few modules of the energy study by name. Moving these behind extensions that a store names is in the design ([Section 9](../../../development/ideas/2026-12-02-groups-at-every-scale/design.md)) and is not yet done.
- **No study is running.** The servers of the two books were stopped on 2026-12-02 at the author's word. Each store holds a `drain-gateway` file, so that a later start needs `--resume`. The scripts are kept so that the records can be read and checked again.

## 4. Use

From the repository root:

```
python applications/koinonia/studies/cases/run_case.py two --rounds 45                 # a case without the page, a model's stand-in
python applications/koinonia/studies/cases/record.py research/experiments/2026-11-26-koinonia-cases   # journals, PROV, BagIt bags, figures
python applications/koinonia/studies/book/run_book.py --dry --rounds 120                # the book, every agent by its declared procedure
python applications/koinonia/studies/book/book_agents.py --status                       # the completion's work by state
python applications/koinonia/studies/book/book_dashboard.py <run folder> --port 9234    # the read-only monitor of the book
python applications/koinonia/studies/book/book_dashboard.py --energy                    # the read-only monitor of the energy study
python -B applications/koinonia/studies/energy/energy_run.py --status                   # the energy study's queues, read only
node applications/koinonia/tests/run-tests.mjs                                          # the framework's checks and the studies'
```

The application's [README](../README.md) describes each study's operation in its Section 3.
