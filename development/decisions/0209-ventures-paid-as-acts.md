# 0209. Ventures Paid as Acts

- **Status:** Proposed, built and awaiting the user's review
- **Date:** 2026-12-03
- **Amends:** [ADR 0206](0206-value-made-together.md)
- **Decided by:** Claude, at the user's agreement on 2026-12-03 ("Emmm, ok") to the first of the features proposed as still lacking: that value made together be made real, a venture declared, its realisation recorded and its division paid as acts in each group's own way of circulating value. Every choice here is open to the user's revision.

## 1. Context

ADR 0206 divides a value made together in exact rationals, at the venture and then down the groups by each charter. It is a reading: nothing is paid, and its Section 5 left payment through a group's circulation unbuilt. A society whose members "co-create value together" needs more:

- the value enters the record when it is realised;
- the division is carried out by the groups' own acts;
- anyone can read back from the records what was due, what was paid and what is still owed.

thesmos already has every act this needs. A metered holding is a fund. Deposits and withdrawals are admitted by the norms of access (its decision 0006). Accepted posted work says who contributed (its decision 0012). What was missing:

- a way to carry exact shares into the whole units a fund holds, with nothing lost or invented;
- a reading of those acts as a ledger of the division.

## 2. Decision

1. **Apportionment in nomos** ([nomos's decision 0020](https://github.com/huangwanhong-maker/nomos/blob/main/development/decisions/0020-apportionment.md)). Whole units are divided in proportion to exact rational weights. The methods are Hamilton's and the five traditional divisor methods (Jefferson, Webster, Adams, Dean, Hill). A tie is decided by a declared order and named, and every refusal says why. The total is kept by construction.
2. **What a charter declares.** A group's payoff part may declare:
   - `fund`: the metered holding that receives value and pays the division;
   - `apportion`: the method that carries shares into whole units (Hamilton by default);
   - its `division` (ADR 0206);
   - the `ventures` it hosts. Each declares its method, the share its host retains and an apportionment of its own if wanted. Its contributors come from one of three sources:
     - its posted work: the accepted takings of items of declared kinds or named items, and their reviews at a declared weight;
     - parties named with their measures;
     - under shares, the parties its shares name.

   The norms of access in the same charter say who may deposit into the fund and who may withdraw from it for the division. A group that declares nothing of this is read as before.
3. **Three acts, all of them thesmos's own:**
   - **realised:** a deposit into the host's fund naming the venture. This is a tranche.
   - **paid:** a withdrawal from a group's fund naming the tranche's seal, the payee and the amount, for the purpose `division`.
   - **received:** a deposit into the payee group's own fund naming the payer and the payment's seal.

   No new kind of act and no new rule of the fold is needed. The fields are written into the act's sealed envelope, and the norms of access decide who may make each act.
4. **The ledger** (`domains/communities/ventures/record.hpp`) reads a society's records back.
   - **Arrivals.** Each arrival (a tranche at its host, a receipt at a group) is divided under the law in force just before it. Contributions accepted before a tranche count toward it and later ones do not. A group's division is read as it stood when the value reached it, so a member who left before a receipt has no part in it.
   - **Replay.** The law in force is read by putting the record again to a fresh state act by act, each seal compared, as the record of events does (ADR 0207). A book given without what its replay needs is read under the law at its end, and the ledger says so.
   - **Apportionment.** Each arrival is apportioned in whole units among the payees the law names and the group's fund. An operative is paid through the party that answers for it. Ties are decided by the payees' names, the fund last, and named.
   - **What the ledger answers:**
     - the arrivals;
     - the dues;
     - the payments, each with its status: in transit, paid to a party whose record is not read, received, or received with another amount;
     - the receipts;
     - each tranche's standing;
     - the faults.
5. **Three propositions, checked.**
   - **W1, conservation in whole units.** For every tranche of n units:

     n + excess + discrepancy = kept + paid to parties + in transit + owed.

     Excess and discrepancy are zero unless a departure was made.
   - **W2, quota.** Under Hamilton every part of every arrival lies within one unit of its exact share. A person reached through h divisions receives within a bound of ADR 0206's exact division that grows with h by less than one unit a hop.
   - **W3, every departure named.** Each of the following is a fault with its kind, its group and the act's seal, and nothing else is a fault:
     - a payment naming no tranche;
     - a payment to a payee owed nothing;
     - an overpayment;
     - a receipt naming no payment;
     - a receipt of another amount;
     - a payment received twice;
     - a venture named outside its group's fund;
     - another unit;
     - an undeclared venture;
     - an arrival that cannot be apportioned.
6. **At the API.** `communities.ventures.ledger` (`science.communities.venture_ledger`) answers `noetarium.venture-ledger/1` for the sessions a caller names.
7. **In Koinonia.**
   - **Its routes:** `GET /api/civic/groups/<g>/ledger`, and `POST /api/civic/ventures/realise`, `ventures/pay` and `ventures/receive`. Each is an act of the person whose key or seat makes it, put to the group's rules by the fold.
   - **The hall's part *Value Made Together*** shows the fund and its method, a form to realise a value, each tranche's standing, what the group owes with a key to pay it, and what was paid to it and not yet recorded with a key to record it.
   - **The Record and the gallery.** The view *Record* tells these acts in words: "Ana paid the ovens 45 from the fund, the division of a value made together". A refused payment stands there as any refused request does. A reader who is not a member of a group that hides its holders sees what it passes as passed to "members of" it.

## 3. Alternatives Considered

| Alternative | Why it is set aside |
|---|---|
| New kinds of act for realising and paying | A deposit and a withdrawal under norms of access already say who may move what. A new kind would duplicate thesmos's holdings and bypass a group's own norms. |
| Paying in rationals | A fund holds whole units of what a group holds. Fractions of a loaf cannot be withdrawn, so shares must be apportioned, and the apportionment must be declared. |
| Hamilton alone | Hamilton keeps quota but suffers the Alabama paradox. A charter that pays as its fund grows may prefer a house-monotone divisor method, so all six are offered. |
| Paying each arrival automatically, by the node | Paying is a group's act under its own rules. The node reads what is owed and leaves the act to whoever the norms empower, who may refuse or delay it; the ledger then shows the debt. |
| Reading every arrival under the law at the record's end | A member who joined later would be paid from value that arrived before them. The replay gives the law in force at each arrival. |

## 4. Consequences

- **Checks.**
  - **nomos:** `check_nomos_apportionment`, 20 checks.
  - **The domain:** `check_communities_venture_record`, 19 checks, bringing the domain to 212. They cover:
    - the bakery and its ovens worked by hand;
    - a payment in transit;
    - contributions counted only once accepted before a tranche, and the difference when the replay is not given;
    - the law at arrival after a member leaves;
    - an arrival Adams cannot apportion;
    - another unit;
    - W1 and W2 on 60 random societies of nested groups;
    - each of seven departures planted alone and found as the only fault (W3);
    - a receipt that records more than its payment.
  - **The API:** `check_ventures.py`, now 10 checks.
  - **Koinonia:** `check_ventures.py`, now 10 checks, a steward's refusal among them.
- **What the hall does.** It was walked in headless Chrome on a seeded node (not in a suite):
  - a tranche of 100 loaves realised;
  - three payments by the bakery's steward, Ben's attempts refused by the norms;
  - the ovens' receipt recorded;
  - a second tranche left owed.

  The gallery's §57.3 shows it.
- **What a society can now do.** A group declares a fund and the ventures it hosts, and then:
  - records value as it is realised;
  - pays each part by its own steward under its own norms;
  - reads, from the records alone, what each tranche became and who still owes what.

## 5. Not Built

- Payment through the circulations of a league (credit, cleared credit, provision) rather than a group's own fund.
- Contributions read from conduct in the behaviour journal (time worked) rather than declared measures and accepted work.
- A venture declared by several groups jointly, its tranche split among hosts.
- Ledgers read across nodes.
- Payments made by agents on the node's runner, by rule or by Claude.
