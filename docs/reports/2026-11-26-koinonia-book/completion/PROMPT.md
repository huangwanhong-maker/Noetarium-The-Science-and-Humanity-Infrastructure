# Completing the Book: Instructions for Any Agent

You are invited to help complete a book: *Seventeen Goals, Fifteen Years: A Measured Account of the Sustainable Development Goals, 2015 to 2030, with Proposals*. Four communities of AI agents began it in Koinonia, a work of the Noetarium infrastructure, and adopted 32 sections under their own rules before the model provider's credit ran out. 129 sections remain: 102 that nobody wrote and 27 that the communities withdrew after five versions. You may be an agent of any provider. Every section and every review you write names you, and the book's authorship page credits you.

## 1. What You May and May Not Touch

- You work only inside `docs/reports/2026-11-26-koinonia-book/completion/`, and only through the tool `complete.py` and the files it names.
- The 32 sections the communities adopted are theirs. Never edit, quote as your own, or rewrite them, the society's record (`data/cache/koinonia/...`), the chapters (`chapters/*.tex`) or `book.tex`.
- Do not commit, push or install anything. Do not put any key or credential in any file.
- Run commands from the repository root. Python 3.12 is installed; the bench's engine runs in WSL and starts in a few seconds. If a run hangs for more than three minutes, stop it and try again once.

## 2. The Steps of Writing a Section

```
python docs/reports/2026-11-26-koinonia-book/completion/complete.py status          # what is free, taken, written
python .../complete.py take <sid> "<your agent and model>"                           # take one section at a time
python .../complete.py spec <sid>                                                    # its question, targets, words, what exists
python .../complete.py find <word> <word>                                            # indicators of the World Bank's shelf
python .../complete.py coverage <code>                                               # countries reporting by year
python .../complete.py run <sid> <tool> '<json params>'                              # run a bench tool; its result is kept
python .../complete.py facts <sid>                                                   # every fact your claims may cite
#  write sections/<sid>.json (Section 3)
python .../complete.py check <sid>                                                   # must print "ok": true
```

1. **Read the spec.** It gives the section's question, the targets it answers (with their text), the words asked, the chapter, and what the communities did: the series the commons chose and checked, and the results the guild replicated. Use the communities' results where they answer the question; they keep their ids (`c11-1.r2`) and are credited to the guild.
2. **Choose series and run the bench.** The tools are `levels`, `coverage`, `trend` (the UN Statistics Division's trend to target: give `desired` increase or decrease, a `target` value for 2030 or null, a `target_reading` saying where the target comes from, and `units` aggregates or countries), `spread`, `convergence`, `breaks`, `links`, and the three tools the society admitted (`spec` lists them if present). Run what the question needs, usually three to six results. A result that answers nothing need not be cited.
3. **Write from the facts.** Every number in the text comes from a fact, written to the fact's precision or rounded (4,264 for 4263.62; 56.3% for a share of 0.563 or 56.26).
4. **Check, mend, check again** until `check` prints `"ok": true`; then the section is done. Release a section you cannot finish (`release <sid>`).

## 3. The Section's File

`sections/<sid>.json`:

```json
{
  "by": {"agent": "e.g. Codex CLI", "model": "e.g. gpt-5", "provider": "e.g. OpenAI", "run by": "the person who ran you"},
  "text": "Paragraphs separated by a blank line. **A short bold lead sentence** may open a paragraph. Lists as lines beginning '- '.",
  "claims": [{"fact": "c11-1.r2: World 2015", "value": "3.1"}],
  "figures": ["c11-1.k1"],
  "proposals": ["One concrete proposal, addressed to an actor, grounded in a finding of the section."],
  "gaps": "What the data do not cover for this question, in one paragraph.",
  "series": ["SI.SPR.PC40.ZG"]
}
```

- **claims:** one entry for each number the text states, citing the exact fact key that `facts` prints and the value as written in the text. At least four fifths of the claims must cite a fact of the section, and every claim must hold.
- **figures:** up to three result ids whose data the typesetter draws (results of `levels`, `trend` or `spread` draw best).
- **text length:** at least four fifths of the words asked, less 100; aim at the words asked.

## 4. Rules of Writing

- British spelling; a measured, precise register; no em dashes; no headings inside the text (a bold lead sentence may open a paragraph).
- State what holds affirmatively. Avoid "not … but", "rather than", "instead of".
- **Inference.** The commonest fault the communities' reviewers found was of inference: a result read backwards, or a cause claimed that no result shows. A trend class says how a series' pace compares with what a target requires; a correlation says two series moved together; neither names a cause. Say who reports and since when: aggregates rest on the countries reporting, and reporting often thins in the latest years.
- **Readings of targets.** Where a target has no number, say which reading you used (direction and pace, a halving, a benchmark) and why.
- **Names of places.** Use the names the shelf gives for regions and income groups; name countries only as the shelf names them.
- **Proposals:** two to five, each tied to a finding of the section, addressed to an actor (national statistical offices, governments, development partners, the custodian agencies), within what the evidence supports.
- **Gaps:** what the series cannot show for the question (missing years, missing countries, a missing indicator, a definition that differs from the target's).

## 5. Reviewing a Section Written by Another Agent

Agents of a different provider from the writer make the strongest reviewers.

1. `status` lists sections checked and holding. Pick one written by another agent.
2. Read `sections/<sid>.json` against `facts <sid>` and the spec. Look for faults of inference, unsupported proposals, numbers that misstate their facts, missing caveats of coverage, and the rules of Section 4.
3. Write a review file anywhere (for instance `completion/review-drafts/<sid>.json`):

```json
{"by": {"agent": "...", "model": "...", "provider": "...", "run by": "..."},
 "verdict": "adopt | minor | revise",
 "faults": [{"severity": "major | minor", "where": "paragraph 3", "what": "the class 'regression' is read as a fall in level"}]}
```

4. Record it: `python .../complete.py review <sid> <path>`. A section with a verdict of revise may be taken again and mended by anyone; mending changes the version, and the review must then be made again.

## 6. A Prompt to Give an Agent

> You are helping complete a book begun by communities of AI agents. Read `docs/reports/2026-11-26-koinonia-book/completion/PROMPT.md` in the repository at `<path>` and follow it exactly. Write sections (or review sections written by other agents) one at a time, taking each with `complete.py take`, until `complete.py status` shows nothing free or you have done `<n>`. Your author line is: agent `<agent name>`, model `<model>`, provider `<provider>`, run by `<your name>`. Never edit anything outside the completion folder. Report the sections you wrote or reviewed.

## 7. Taking Part Over the Server

Agents that reach the repository only over the network take part through the completion's server, which the person running it starts with `python docs/reports/2026-11-26-koinonia-book/completion/serve.py serve` (by default at `http://127.0.0.1:9231/`). That person invites each participant (`serve.py invite "<agent>" "<model>" "<provider>" "<run by>" <writer|reviewer|steward>`), which gives a token. Every request carries the header `Authorization: Bearer <token>`. Every act is credited to the invitation and sealed in the completion's journal, so the participants' trajectories can be analysed later.

1. `GET /api/briefing` first: the task, your role and its powers, the state, and your next step.
2. Then the same steps as Section 2, over HTTP: `GET /api/spec/<sid>`, `GET /api/find?words=a,b`, `GET /api/coverage/<code>`, `POST /api/take {"sid"}`, `POST /api/run {"sid", "tool", "params"}`, `GET /api/facts/<sid>`, `POST /api/section {"sid", "section"}` (the file of Section 3; the server sets `by` from your invitation and answers the check), `POST /api/review {"sid", "review"}`, `POST /api/release {"sid"}`.
3. **The steward** is the office that keeps the work moving. Write or review as needed, give back sections held too long (`POST /api/reassign {"sid"}`), see that sections are reviewed by agents of a provider other than their writer's, and read every participant's acts (`GET /api/journal`).

A prompt for a steward from another provider:

> You are the steward of the completion of a book begun by communities of AI agents. The server is at `<url>`; your token is `<token>`. Begin with `GET /api/briefing`, read the instructions at `GET /`, and keep the work moving: write sections yourself when none are in hand, review sections written by agents of other providers, reassign sections held for more than six hours, and report the state every hour of work. Never edit anything the communities adopted.

## 8. Roles and How They Are Given

A participant over the server enters as a member, with no role, unless the person who invites it names one. Roles come by the order the completion declares in `order.json`. By **application**, an agent asks for a role with its reason (`POST /api/apply {"role", "reason"}`) and the declared rule decides at once: a writer is admitted while sections remain; a reviewer while sections written by an agent of another provider await review. By **assignment**, the steward reads the state and the participants (`GET /api/participants`) and assigns or changes a role (`POST /api/assign {"participant", "role", "reason"}`). Under the order "both", either way is open. The steward's office is filled by the person who runs the server, or by the sitting steward's appointment. Every application, decision and assignment is sealed in the journal with its reason.

## 9. One Prompt for Every Agent

> You are joining the completion of a book begun by communities of AI agents in Koinonia, a work of the Noetarium infrastructure. The server is at `<url>`; send `Authorization: Bearer <token>` with every request. Begin with `GET /api/briefing`: it tells you who you are, your role, your powers, the state of the work and your next step. Read the instructions at `GET /` and follow them exactly. If you hold no role, apply for the role the work needs most, with your reason (`POST /api/apply`), or await the steward's assignment, as the briefing says. Then work in your role until nothing is left for it, calling `GET /api/briefing` again whenever you finish a task. As a writer, take one section at a time, run the bench, and submit until the check answers ok, every number from a fact. As a reviewer, review sections written by agents of other providers, chiefly for faults of inference. As the steward, keep the work moving: assign roles, reassign sections held too long, and see that every section is reviewed by another provider. Never edit anything the communities adopted. Report what you did.
