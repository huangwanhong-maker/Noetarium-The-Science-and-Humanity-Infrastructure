# Profiles of Energy

Status: **draft**, proposed by [ADR 0223](../../../development/decisions/0223-energeia-the-energy-of-a-verified-result.md).

Each file (`noetarium.energy-profile/1`) holds one family's profiles: 135 in nineteen files, one for each family and one of digital baselines (`digital.json`). A profile declares the figures `computer::overheads` books a verified result from, in eleven stages: rates, efficiencies, temperatures, and energies per bit, sample or operation. Each figure is an interval with a grade (A measured, B derived or published, C declared) and a source. A stage with nothing declared is missing, never nought. The keys a profile may declare, with their units and admissible ranges, are the ledger's (`GET /api/keys` in the Emerging Computing Workbench).

A profile is read by `science.physical_computing.profiles()`. It translates into a system of devices whose account is its own ([`../systems/`](../systems/), ADR 0224).
