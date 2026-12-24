# Koinonia: A Reading for Error

An independent reading, on 2026-11-26, of `applications/koinonia/` against
`docs/reports/2026-11-26-koinonia/sections/03-society.tex`, `04-circulation.tex` and `05-record.tex`, with the
propositions' proofs. Line numbers are those of the working tree on that day. Nothing was edited but this file; no
model was called and no server was started on port 9230.

Severity: **error** (shown to give a wrong result, in a recorded run or a constructed one), **likely error** (wrong by
reading, not run), **weakness** (works as written, but departs from the specification or can mislead), **remark**.

How findings were checked. Scripts in the session's scratchpad
(`C:\Users\Micro\AppData\Local\Temp\claude\be240b710108005c\6645860d-ac58-43f0-968d-fc70c04ef08d\scratchpad\`:
`invariants.py`, `clerks.py`, `limit.py`, `need.py`, `clock.py`, `revoke.py`, `seals.py`; temporary) ran the cases with the stand-in (`cases.stand_in`,
`science.models.Stub`, `Ledger(None)`) and checked, round by round, the net positions the league's debts imply against
those the recorded services imply; the clerks were also given declared debts and asked to decide from one state, as in a
round. The recorded runs read are those under `data/cache/koinonia/societies/` as they stood at 15:00 that day (a
parallel session was rewriting them; `four-96-provision-stand-in` stopped at round 3 in that rewrite).

## 1. Summary

| Severity | Count |
|---|---|
| error | 6 (F1, F2, F3, F4, F5, F16) |
| likely error | 3 (F6, F7, F17) |
| weakness | 10 (F8–F15, F18, F19) |
| remark | 3 (F20–F22) |

The three most serious: F1–F2 (the clerks use one unit of debt twice in a round, so set-off, clearing and assignment
change net positions, contrary to Propositions 2 and 3, once in a recorded run); F3 (the notary attests as "declined"
checkers that take work abroad in the same round, so an honest community is put in default); F5 (two envoys proposing
the same arrangement in one round block the league's council for good).

## 2. Circulation Against the Specification

### F1. A debt is paid by a claim that was set off, and a claim being repaid is assigned (error)

`koinonia/circulation.py` 192–205. Recorded in `three-envoys-from-credit-1` and `-2`, round 15, under transferable
credit, with these units outstanding: `s-guil-01` (guild owes commons), `s-comm-01` (commons owes guild), `s-guil-02`
(guild owes cooperative), `s-coop-02` (cooperative owes commons).

- The guild's clerk released `s-comm-01` in set-off (line 195), then chose the same claim for an assignment (line 200
  checks neither `_used` nor what set-off released). The assignment was refused ("the commitment is closed"), but the
  delivery that pays `s-guil-02` "by" it (line 205) is a separate act and was admitted.
- In the same round the cooperative's clerk assigned `s-guil-02`, the claim the guild was paying, to the commons; in
  round 16 the commons' clerk accepted it (line 191 accepts any presented debt to it), discharging a debt for which no
  service and no claim was ever given.

Net positions over these units: commons +1, guild −1, cooperative 0 before; all 0 after. Under the specification
(set-off of the commons–guild pair; the guild holds no claim on a third and cannot pay by assignment; the cooperative's
assignment makes the guild owe the commons) they stay commons +1, guild −1. The guild's debt vanished, against
Proposition 3, and `account()["repaid"]` counts `s-guil-02` as repaid.

Fix: let the payment be one act with the assignment, or deliver only if the assignment is admitted; mark claims used in
set-off and assignment; never let a creditor assign a debt its debtor is presenting.

### F2. Set-off, clearing and repayment use one unit twice across clerks (error)

`circulation.py` 180–223. Every clerk decides from the same league state; `_used` marks are private to one clerk's call
(popped at line 221), and set-off marks nothing. Constructed with three clerks deciding from one state and their acts put
to the league together (scratchpad `clerks.py`):

- **Set-off with clearing** (cleared credit). Debts commons→guild, guild→commons, guild→cooperative,
  cooperative→commons. Set-off releases both commons–guild units; the cycle commons→guild→cooperative→commons is also
  cleared from the same state; the guild's second release of the same unit is refused, the other two cycle releases are
  admitted. N goes from {commons +1, guild −1, cooperative 0} to all 0, against Proposition 2.
- **Repayment with set-off** (credit). Commons owes guild one, guild owes commons one, and commons serves guild. The
  commons' clerk delivers its oldest debt as repayment (line 186) while the guild's clerk releases that same debt in
  set-off (line 194, first match, no `_used` check). After two rounds D is empty; it should hold "guild owes commons
  one". The commons' service is lost. With the roles swapped the order of agents makes the delivery refused, and the
  result happens to be right: the outcome depends on the order of clerks in `s.agents`.

The three-case runs from a fixed arrangement show no set-off, so these arise where mutual debts appear: after an
assignment, after a change of arrangement, or from the clerks' lag (F9).

### F3. The notary attests checkers that take work in the same round (error)

`circulation.py` 99–120; definition `04-circulation.tex` 39–45; Proposition 5. The notary decides from the state at the
round's start, as every agent does, so a checker whose last job closed in the previous round is counted idle in the very
round in which it offers abroad. In the recorded `four-96-provision-with-duty-stand-in`, the commons, which never
declines, is attested 9 times (rounds 10, 27, 31, 37, 43, 49, 55, 61, 67), and in every one of them its checkers
offered abroad that round (round 27: `loom/checker` and `cedar/checker` both offered to the polity). With δ = 2 one
attestation of value 2 suffices, and the commons is in default in 24 rounds from round 28. The cooperative is likewise
attested in rounds in which both its checkers offered (18, 27, 35, 46, 49, 58, 61, 70). `06-cases.tex` 85 says the
notary attests "the cooperative's idle capacity"; it also attests the commons'. Proposition 5's second statement ("one
of its checkers sat idle while work it could do ... lay open") is therefore false of the implementation, though true of
the attestations by definition: the definition does not say when "had no work in flight" is read. Attest after the
round's acts are admitted, or count a checker only if it put nothing forward in that round.

### F4. The default window is three rounds, not four (error)

`circulation.py` 41–43 (and 305). `in_default` sums attestations with `turn > s.turn - WINDOW`. It is read while agents
decide in round r, when the latest attestations in the league's record are those of round r − 1 (round r's are not yet
admitted). The sum therefore runs over r − 3, r − 2, r − 1: three rounds, not the definition's four
(Σ over r−W < s ≤ r, applied in the next round). In the run of F3 the commons is in default in 24 rounds as the code
reads it, 32 under the definition; the cooperative 33 against 39. The envoy's "last four rounds" (line 305) shows three.

### F5. Two envoys proposing the same arrangement in one round block the council (error)

`circulation.py` 376–380, 288–292, 355–361. The compact's text is `circulation: <word> (from round <turn>)`, so two
envoys proposing the same arrangement in the same round write the same compact under two ids. The first enactment is
admitted; the second is refused every round after ("the compact is ratified already"), its proposal stays open, and
`envoy_options` offers no "propose" while any proposal is open. Recorded in `three-envoys-from-credit-1`: `p2-guild` and
`p2-cooperative` both "circulation: cleared credit (from round 15)"; `p2-cooperative`'s amend is refused in rounds
17–24 and no proposal is made after round 15. The council can never change the arrangement again.

### F6. An arrangement is enacted on its proposer's vote alone (likely error)

`circulation.py` 355–361; thesmos `procedures.hpp` 102–106 counts the share among ballots cast, with no quorum. The
envoy enacts as soon as its proposal is ripe and holds a majority of the ballots cast. In the same recorded run, round
17: `p2-commons` ("provision with duty") was enacted with one vote of three (only its proposer had voted), while the
other two envoys' "no" votes in that round were refused as coming too late; in the same round `p2-guild` ("cleared
credit") was enacted too. Two contradictory compacts were ratified at once, and `in_force` (line 56, `named[-1]`)
takes whichever the agents' order submitted last. `04-circulation.tex` 18–19 and `03-society.tex` Table 1 say "a
majority counted by community"; a majority of the members, or a quorum, is presumably meant.

### F7. Provision with duty does not serve by need, and "open work" counts work not yet arrived (likely error)

`agents.py` 271–272. The order by need (`-left`) is applied only when `in_force == "provision"`, not under "provision
with duty", which the definition (vi) makes "as provision". And `left` counts every unsettled batch of the community,
including batches whose `from` round has not come, so in the fourth case the polity (12 batches, released one every
six rounds) ranks above a community with more work actually open. The code also puts home first, which definition (v)
does not state.

### F8. Gift and provision are the same run in every case (weakness)

The only behavioural difference between gift and provision when no earlier debts exist is the order by need of F7.
In the cases no checker ever has two places abroad with open work at once, so that order never acts: the recorded
`three-60-gift-stand-in` and `three-60-provision-stand-in` journals are byte-identical, and the fourth case under the
two gives the same services (scratchpad `need.py`). The paper's rows for gift and provision (Tables of `06-cases.tex`)
report one run twice; "Gift and provision serve by need" (`06-cases.tex` 123) is not exercised.

### F9. The limit is passed by services accepted but not yet entered (weakness)

`circulation.py` 71–79, 147–164, 180–188. A service is found after the round in which it is accepted, and its debt is
entered by the clerk in the next round, so for at least one round agents read a bilateral position that omits it. Trace
of the triangle under credit (scratchpad `limit.py`), round 11: `loom/checker` and `cedar/checker` offer to the
cooperative reading b = 2 < L = 3 while two services of the commons to the cooperative were already accepted and not
entered; the cooperative ends owing the commons 5 with L = 3, the commons owing the guild 5. The remark after
Proposition 1 (lines 70–74) attributes the excess only to "offers in flight at that moment"; the entry lag is a second
cause, and Proposition 1's bound "at most L" holds only if a debt is entered when its service is accepted.

### F10. Withholding is not recorded, and later agents read it within the same round (weakness)

`circulation.py` 87–95; `agents.py` 255–270; `society.py` 166–185. When the arrangement keeps an agent from serving,
`withheld()` updates `s.work.withheld` and `withheld_at` during the decision phase. Neither reaches the behaviour
journal or any chronicle (the "decide" entry lists only acts put forward), yet the free rider's declared rule
(`withheld_lately`) reads `withheld_at`, and the paper's "Withheld" column is read from it. Because agents decide in
turn, a free rider later in `s.agents` sees a withholding made earlier in the same round (`withheld_lately` admits
`s.turn - withheld_at == 0`), so decisions are not all "from the state at the round's start" (`03-society.tex` 72) and
depend on the order of lending; and the free rider's response rests on a quantity that `04-circulation.tex` 47–49 says
is never used ("every quantity ... is read from the communities' chronicles").

### F11. Under provision with duty the free rider is compelled by its declared rule, not by withholding (weakness)

`agents.py` 256–259; `08-appendices.tex` 18. Under credit the free rider serves abroad after an actual withholding;
under provision with duty its rule also serves abroad whenever its community is in default, whether or not anything is
withheld from it. The duty case's headline ("provision with duty compelled the free rider", `06-cases.tex` 127) is then
partly assumed by the rule, and Proposition 4 (withholding binds only while the withheld needs) does not bear on it.
Either give the free rider the same trigger under every arrangement, or say that the duty case tests a free rider that
reads its default.

## 3. Behaviour That Goes Unrecorded, and Verification

### F12. Truncation of the behaviour journal is not detected (weakness)

`koinonia/behaviour.py` 80–89; `record.py` 229–234. `verify` recomputes the chain from the genesis, so any prefix holds
(checked: `verify(entries[:-7])` holds). archeion's check is given `head=kept[-1]["seal"]`, the file's own last seal, so
it cannot detect it either; neither `society.json` nor `summary.json` keeps the journal's head. `05-record.tex` 39 says
an entry "removed ... breaks every seal after it", which is false for the last entries. Keep the head and count in
`summary.json` (and the society) and verify against them. (Changed, reordered and interior removed entries are
detected; the journal's act seals equal the chronicles' seals, checked on the two-community case.)

### F13. A re-run under the same name appends to the earlier run's journal (weakness)

`run_case.py` 56 and 90–91; `behaviour.py` 39–46. `Society(name, STORE / name)` loads an existing `behaviour.jsonl` and
continues its chain, while `society.json` is overwritten; `--record` then copies the whole file. A second run under the
same name records two runs' behaviour with turns restarting at 1, and the chain still verifies. The current store holds
one run per folder, so the record is sound today; nothing prevents the error.

### F14. Changes to the clock and acts from the page recorded wrongly or not at all (weakness)

`serve.py` 76–81: the clock stopping itself (six quiet rounds, or a fault) is told only as an event, not in the journal,
though `05-record.tex` 13 promises "every change to the clock". `society.py` 125: `via` is "agent" only if the author
is already in `s.agents`; an agent lent from the page (`serve.py` `lend`) and a community founded from it
(`serve.py` `found`) are recorded with `via: "party"`, indistinguishable from the case script's own acts, whereas
`05-record.tex` Table 2 says whether an act was "taken by an agent or from the page". A round that raises part-way
(`society.py` 186–190) leaves acts journalled and admitted in memory that `society.json` never saves, so the journal
and the saved society disagree after a restart.

### F15. An agent whose mandate is revoked in one community keeps acting there (weakness)

`agents.py` 155–175, 248–276, 281–291. `wakes` stops an agent only when every mandate is revoked; `checker` and
`where_to_work` still include the revoked community. Constructed: after `loom/checker@polity` was revoked through the
polity's rules, the agent made three refused offers there in 40 rounds, each time losing its round rather than working
elsewhere; the notary also still counts that place as one it "could serve". `03-society.tex` 87–88: "the agent stops
acting there".

## 4. Logic That Affects the Numbers

### F16. Two clock threads after stop and start; a step during a running round (error)

`serve.py` 62–82 and 316–322. `stop` only sets `running = False`; `start` then sees `running` false and starts a new
thread while the old one is still sleeping, and the old one resumes because `running` is true again. Constructed with a
stand-in society (scratchpad `clock.py`): start at one round a second, stop and start within the second, and 3.5 s
later 8 rounds had been played by 2 threads. Likewise `step` right after `stop` runs `round()` concurrently with the
round the old thread is still playing. Two rounds at once increment the turn twice and let agents decide twice from one
state. Join the old thread, or keep a generation counter.

### F17. Agents decide outside the lock while the page's acts change the state (likely error)

`society.py` 166–185; `serve.py` 206–210. The comment says the states read during decisions are replaced "only by this
thread", but `person_act` submits acts and runs `bookkeeping` from a request thread, replacing `c.result`, extending
`c.record` and inserting into `s.work.services` while the clock thread's clerks iterate `s.work.services.items()`
(`circulation.py` 179) and other agents read the half-changed state. Scenario: a person accepts a delivery while a
round is deciding; `find_services` inserts a service; the clerk's iteration raises "dictionary changed size", and the
clock stops with that message, or agents act on a state that mixes two rounds.

### F18. Cross-site requests pass the local-address check (weakness, security)

`serve.py` 220–221, 232–239, 300–303. Changes are refused unless the peer is 127.0.0.1, but any page open in the
person's browser can send a simple POST (`Content-Type: text/plain`) to `http://127.0.0.1:9230/`, and `body()` parses
it as JSON whatever its type. Scenario: a visited page posts `{"action": "models", "on": true}` and then
`{"action": "start"}` to `/api/societies/case-two/clock`, and the agents spend up to the ledger's stop on the person's
key; or it takes acts as any person of a society. Require `Content-Type: application/json` and check `Origin`/`Host`.
No path writes the key to a file, log, page or the journal: `kept_key` is passed only to the provider, and refusal
messages do not quote it (checked in `science/models.py` 86–126).

### F19. The ledger can pass its stop (weakness)

`budget.py` 57–60, 75–84; `agents.py` 86. `serve.py` and `run_case.py --models` each keep their own `spent_usd` and
rewrite `koinonia-budget.json` whole, so running both loses one's spending and the stop can be passed. A call is priced
at the asked model even though the provider reports the model that answered (`usage["model"]`, with server-side
fallback enabled for Opus). `self.make(...)` is outside the `try`, so a provider that fails to construct leaves its
reservation held for good and no "ask" entry in the journal.

## 5. The Propositions

### F20. The definitions and proofs (remark)

- Propositions 2 and 3: the statements and proofs are correct as mathematics; the implementation breaks them (F1, F2).
- Definition (ii): applied at once, credit never creates mutual debts (a service adds (t, p) only when no (p, t)
  exists), so its set-off clause is idle under credit; it does work only after assignment (iii), a change of
  arrangement, or the clerks' lag. Say so, since Proposition 1's proof relies on set-off never applying.
- Proposition 1: correct under immediate entry of debts; see F9 for the implementation's two departures.
- Proposition 4: correct, and nearly a restatement of its premise; see F11 for its use.
- Proposition 5: the first statement holds; the second holds of the attestations but not of what they are read as
  (F3), and the window is W − 1 in the code (F4).

### F21. "Repaid" mixes repayment in kind with payment by assignment (remark)

`circulation.py` 129. `repaid` counts discharged service debts, including those paid by assigning a claim
(`deliver` with a claim's id as artefact). In the triangle under transferable credit it is 10, of which 5 accompany the
5 assignments. The column "Repaid" in `06-cases.tex` reads as repayment in kind.

### F22. Stale or redundant text (remark)

`circulation.py` 6–19 says four arrangements are declared (six are); `ENVOY_SYSTEM` (275–281) describes four to the
model while the options offer six; `recorded()` line 270's second disjunct is subsumed by the first; the clerk releases
earlier debts under gift too, which definition (i) does not state; `cases.py` 193 says batches are released "one every
five rounds" while `arrival` is 6 (the paper says six); `missions.Work.counts()` (200) counts as open only disputes
with status "open", so referred disputes are not counted.

## 6. Checked and Found Sound

The credit limit test (`may_serve`, b(t, p) < L); the condition for assignment (b(c, x) ≥ L − 1, y ∉ {x, c}); the
cycle finder (simple cycles of three or more, each unit once, deterministic); net positions under a fixed arrangement
in the triangle and the fourth case (no mismatch between debts and recorded services over 40–90 rounds under credit,
transferable credit and cleared credit); the journal's detection of changed, reordered and interior removed entries;
the equality of the journal's act seals with each chronicle's seals; the handling of the model key; the refusal of
changes from other addresses.
