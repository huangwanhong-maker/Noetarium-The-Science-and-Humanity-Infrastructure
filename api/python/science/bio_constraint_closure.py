"""Coinductive Constraint Closure, Exaptation Enablement, and Limited Anticipation
Engine for Wave 4 Paper P07 (ADR 0235).

Implements exact finite-network, stochastic-bisimulation, and Krylov observability
methods aligned with the Lean 4 module `Noetarium.Social.BioConstraintClosure`:

1. `TypedReaction` and `TypedReactionNetwork`: finite catalytic and typed
   enabling-constraint reaction systems separating material substrates, disjunctive
   catalysts, conjunctive enabling constraints, and reciprocally maintained scaffolds.
2. `compute_polynomial_raf`: Hordijk & Steel (2004) polynomial-time maxRAF pruning.
3. `compute_cot_organizations`: Dittrich & Speroni di Fenizio (2007) Chemical
   Organization Theory (closed and stoichiometrically self-maintaining sets via
   exact HiGHS linear programming).
4. `compute_coinductive_typed_closure`: Proposition 18 greatest fixed point of the
   monotone deflationary typed constraint-closure operator, plus bare-food inductive
   bootstrapping comparison and Process-Enablement Graph cycle detection
   (Brown & Vittadello, arXiv:2411.17012).
5. `funk_2020_lung_gas_bladder_enablement_model`: biologically accurate
   Funk, Lencer & McCune (2020) ancestral ventral lung to dorsal gas-bladder
   exaptation network, enablement transition graph, and causal-contrast tests.
6. `anticipation_horizon_audit`: exact total variation distance, Le Cam anticipation
   error floor `(1 - TV) / 2` (specializing to `>= 1/2` under indistinguishable
   histories, Review-I L1352), and stochastic-bisimulation `TV / 2` split witnesses.
7. `archive_repair_subspace_dim`, `krylov_observability_space`,
   `build_six_state_delayed_witness`, `compute_stochastic_bisimulation_refinement`,
   and `construct_indistinguishable_law_pair`: exact Kalman/Krylov observability
   spaces and linear archive-repair dimension `d = dim(col A + V') - rank A`
   (Foundations-II P07 Theorem 1).
"""

from __future__ import annotations

from dataclasses import dataclass, field
from fractions import Fraction
import math
from typing import Any, Callable, Iterable, Mapping, Sequence

import numpy as np
from scipy.optimize import linprog


# ---------------------------------------------------------------------------
# 1. Typed Reaction & Enabling-Constraint Networks
# ---------------------------------------------------------------------------


@dataclass(frozen=True)
class TypedReaction:
    """A typed chemical/constraint reaction separating material stoichiometry
    from disjunctive catalysis and conjunctive enabling-constraint closure.
    """

    rid: str
    reactants: frozenset[str]
    products: frozenset[str]
    catalysts: frozenset[str] = frozenset()
    enablers: frozenset[str] = frozenset()
    maintained: frozenset[str] = frozenset()
    functional_tag: str = "metabolic"
    stoichiometry: tuple[tuple[str, float], ...] = ()

    def net_stoich(self) -> dict[str, float]:
        """Return net stoichiometric coefficients for COT self-maintenance.

        If `stoichiometry` is explicitly supplied, use it directly. Otherwise,
        assign -1 to each consumed reactant and +1 to each produced product.
        Non-consumed catalysts and enablers have net stoichiometric change 0.
        """
        if self.stoichiometry:
            return dict(self.stoichiometry)
        coeffs: dict[str, float] = {}
        for s in self.reactants:
            coeffs[s] = coeffs.get(s, 0.0) - 1.0
        for s in self.products:
            coeffs[s] = coeffs.get(s, 0.0) + 1.0
        return coeffs


@dataclass(frozen=True)
class TypedReactionNetwork:
    """Finite typed reaction and constraint-enablement network."""

    name: str
    species: frozenset[str]
    food: frozenset[str]
    reactions: tuple[TypedReaction, ...]
    species_types: Mapping[str, str] = field(default_factory=dict)

    def is_untyped_polymer(self) -> bool:
        """Return True iff no reaction carries typed enablers or maintained scaffolds."""
        return all((not r.enablers) and (not r.maintained) for r in self.reactions)

    def with_perturbation(
        self,
        *,
        removed_food: Iterable[str] = (),
        removed_species: Iterable[str] = (),
        disabled_reactions: Iterable[str] = (),
        name_suffix: str = "perturbed",
    ) -> "TypedReactionNetwork":
        """Return a perturbed copy removing specified food items, species, or reactions."""
        rem_food = frozenset(removed_food)
        rem_sp = frozenset(removed_species)
        dis_r = frozenset(disabled_reactions)
        new_food = self.food - rem_food - rem_sp
        new_species = self.species - rem_sp
        new_rxns = tuple(
            r
            for r in self.reactions
            if r.rid not in dis_r
            and not (r.reactants & rem_sp)
            and not (r.products & rem_sp)
            and not (r.maintained & rem_sp)
        )
        new_types = {k: v for k, v in self.species_types.items() if k in new_species}
        return TypedReactionNetwork(
            name=f"{self.name}_{name_suffix}",
            species=new_species,
            food=new_food,
            reactions=new_rxns,
            species_types=new_types,
        )


def _material_closure(food: frozenset[str], reactions: Iterable[TypedReaction]) -> set[str]:
    """Compute least food-generated material closure `cl_{R'}(F)`."""
    rxn_list = list(reactions)
    closure = set(food)
    changed = True
    while changed:
        changed = False
        for r in rxn_list:
            if r.reactants.issubset(closure):
                new_items = r.products - closure
                if new_items:
                    closure.update(new_items)
                    changed = True
    return closure


def _inductive_boot_closure(
    food: frozenset[str], reactions: Sequence[TypedReaction]
) -> tuple[set[str], set[str]]:
    """Compute strict bare-food inductive closure requiring reactants, catalyst
    (when nonempty), and all conjunctive enablers to be already generated at each step.
    """
    active_species = set(food)
    active_rids: set[str] = set()
    changed = True
    while changed:
        changed = False
        for r in reactions:
            if r.rid in active_rids:
                continue
            cat_ok = (not r.catalysts) or bool(r.catalysts & active_species)
            if (
                r.reactants.issubset(active_species)
                and cat_ok
                and r.enablers.issubset(active_species)
            ):
                active_rids.add(r.rid)
                added = (r.products | r.maintained) - active_species
                if added:
                    active_species.update(added)
                changed = True
    return active_rids, active_species


def compute_polynomial_raf(net: TypedReactionNetwork) -> dict[str, Any]:
    """Compute the unique maximal RAF set via Hordijk & Steel (2004) downward pruning.

    Operates strictly on material reactants, material products, and disjunctive
    catalysts, ignoring typed enabling constraints and non-material scaffold
    maintenance. On untyped polymer networks (`enablers == ∅` and `maintained == ∅`),
    agrees identically with `compute_coinductive_typed_closure`.
    """
    current: list[TypedReaction] = list(net.reactions)
    iterations = 0
    while True:
        mat = _material_closure(net.food, current)
        nxt = [
            r
            for r in current
            if r.reactants.issubset(mat)
            and ((not r.catalysts) or bool(r.catalysts & mat))
        ]
        if len(nxt) == len(current):
            break
        current = nxt
        iterations += 1

    final_mat = _material_closure(net.food, current)
    rids = sorted(r.rid for r in current)
    tags = sorted({r.functional_tag for r in current})
    return {
        "raf_reactions": rids,
        "num_reactions": len(rids),
        "closure_species": sorted(final_mat),
        "active_functional_tags": tags,
        "iterations": iterations,
        "is_nonempty": len(rids) > 0,
        "converged_within_bound": iterations <= len(net.reactions),
    }


def _find_enablement_cycles(reactions: Sequence[TypedReaction]) -> list[list[str]]:
    """Extract elementary directed cycles in the constraint enablement graph
    `enabler -> maintained` (Brown & Vittadello process-enablement cycles).
    """
    adj: dict[str, set[str]] = {}
    for r in reactions:
        produced_constraints = r.maintained | (r.products & r.enablers)
        for e in r.enablers:
            adj.setdefault(e, set()).update(produced_constraints)
            # Also capture material-produced constraints when enabled by e
            for p in r.products:
                adj.setdefault(e, set()).add(p)

    nodes = sorted(adj.keys())
    visited_global: set[str] = set()
    cycles: list[list[str]] = []
    seen_canonical: set[tuple[str, ...]] = set()

    def dfs(start: str, curr: str, path: list[str], on_path: set[str]) -> None:
        if len(cycles) >= 32:
            return
        for nxt in sorted(adj.get(curr, ())):
            if nxt == start and len(path) >= 1:
                min_idx = min(range(len(path)), key=lambda i: path[i])
                canon = tuple(path[min_idx:] + path[:min_idx])
                if canon not in seen_canonical:
                    seen_canonical.add(canon)
                    cycles.append(list(canon))
            elif nxt not in on_path and nxt > start and len(path) < 8:
                on_path.add(nxt)
                path.append(nxt)
                dfs(start, nxt, path, on_path)
                path.pop()
                on_path.remove(nxt)

    for node in nodes:
        if node not in visited_global:
            dfs(node, node, [node], {node})
            visited_global.add(node)
    return cycles


def compute_coinductive_typed_closure(net: TypedReactionNetwork) -> dict[str, Any]:
    """Compute the greatest fixed point `gfp(Phi_coind)` (Proposition 18) for a
    typed reaction and enabling-constraint network.

    A reaction `r` survives pruning inside candidate subset `R'` iff:
      1. `r.reactants <= material_closure(F, R')`,
      2. `r.catalysts == ∅` or `r.catalysts ∩ Pool(R') != ∅`,
      3. `r.enablers <= Pool(R')`,
    where `Pool(R') = material_closure(F, R') ∪ ⋃_{r' in R'} r'.maintained`.
    """
    current: list[TypedReaction] = list(net.reactions)
    iterations = 0
    while True:
        mat = _material_closure(net.food, current)
        maintained_pool: set[str] = set()
        for r in current:
            maintained_pool.update(r.maintained)
        pool = mat | maintained_pool
        nxt = [
            r
            for r in current
            if r.reactants.issubset(mat)
            and ((not r.catalysts) or bool(r.catalysts & pool))
            and r.enablers.issubset(pool)
        ]
        if len(nxt) == len(current):
            break
        current = nxt
        iterations += 1

    final_mat = _material_closure(net.food, current)
    final_maint: set[str] = set()
    for r in current:
        final_maint.update(r.maintained)
    final_pool = final_mat | final_maint

    # Verify fixed point directly (and confirm empty pruning least fixed point Phi(empty) = empty)
    check_nxt = [
        r
        for r in current
        if r.reactants.issubset(final_mat)
        and ((not r.catalysts) or bool(r.catalysts & final_pool))
        and r.enablers.issubset(final_pool)
    ]
    is_fixed_point = len(check_nxt) == len(current)

    # Distinct seeded symbol-expansion operator B(X): mu B yields the bare-food bootstrap pool,
    # whereas on the reaction lattice the downward pruning operator Phi(S) <= S always has lfp(Phi) = empty.
    ind_rids, ind_species = _inductive_boot_closure(net.food, net.reactions)
    rids = sorted(r.rid for r in current)
    tags = sorted({r.functional_tag for r in current})
    cycles = _find_enablement_cycles(current)

    return {
        "closed_reactions": rids,
        "num_reactions": len(rids),
        "material_closure": sorted(final_mat),
        "maintained_constraints": sorted(final_maint),
        "coinductive_pool": sorted(final_pool),
        "active_functional_tags": tags,
        "enablement_cycles": cycles,
        "iterations": iterations,
        "is_nonempty": len(rids) > 0,
        "is_fixed_point": is_fixed_point,
        "converged_within_bound": iterations <= len(net.reactions),
        "inductive_boot_reactions": sorted(ind_rids),
        "inductive_boot_species": sorted(ind_species),
        "strictly_extends_inductive": len(rids) > len(ind_rids),
        # Explicit separation of the two fixed-point operators (Phase VIII / X):
        "pruning_operator_lfp_reactions": [],
        "seeded_bootstrap_operator_lfp_species": sorted(ind_species),
        "seeded_bootstrap_reactions": sorted(ind_rids),
        "greatest_support_gfp_reactions": rids,
        "fixed_point_operators_distinguished": True,
    }


def _cot_closure(
    seed: set[str], reactions: Sequence[TypedReaction], food: frozenset[str]
) -> set[str]:
    """Compute minimal COT-closed species superset containing `seed ∪ food`."""
    closed = set(seed) | set(food)
    changed = True
    while changed:
        changed = False
        for r in reactions:
            if r.reactants.issubset(closed):
                added = r.products - closed
                if added:
                    closed.update(added)
                    changed = True
    return closed


def _is_cot_self_maintaining(
    species_set: set[str],
    reactions: Sequence[TypedReaction],
    food: frozenset[str],
) -> tuple[bool, list[TypedReaction]]:
    """Test Dittrich & Speroni di Fenizio (2007) stoichiometric self-maintenance.

    A closed set `S'` is self-maintaining iff there exists a strictly positive
    flux vector `v >= 1` over all stoichiometrically active reactions `R(S') =
    {r : r.reactants <= S'}` such that `(N v)_s >= 0` for every non-food species
    `s in S' \\ F` (external food species enjoy inflow).
    """
    active = [r for r in reactions if r.reactants.issubset(species_set)]
    if not active:
        return True, []
    non_food = sorted(species_set - set(food))
    if not non_food:
        return True, active

    m = len(non_food)
    k = len(active)
    idx = {s: i for i, s in enumerate(non_food)}
    N = np.zeros((m, k), dtype=float)
    for j, r in enumerate(active):
        for s, coeff in r.net_stoich().items():
            if s in idx:
                N[idx[s], j] = coeff

    # Check existence of v >= 1 such that N v >= 0  <=>  -N v <= 0, v >= 1
    res = linprog(
        c=np.ones(k, dtype=float),
        A_ub=-N,
        b_ub=np.zeros(m, dtype=float),
        bounds=[(1.0, None)] * k,
        method="highs",
    )
    return bool(res.success), active


def compute_cot_organizations(
    net: TypedReactionNetwork, max_exact_nonfood: int = 10
) -> dict[str, Any]:
    """Compute Chemical Organization Theory (Dittrich & Speroni di Fenizio 2007)
    closed and stoichiometrically self-maintaining organizations.

    COT operates on stoichiometric balance (`N v >= 0` with `v > 0` for all
    active reactions whose reactants lie in `S'`), ignoring typed enabling
    constraints and disjunctive catalysis requirements.
    """
    all_species = set(net.species)
    non_food = sorted(all_species - set(net.food))
    organizations: list[dict[str, Any]] = []
    seen_sets: set[frozenset[str]] = set()

    def register_candidate(cand: set[str]) -> None:
        closed = _cot_closure(cand, net.reactions, net.food)
        key = frozenset(closed)
        if key in seen_sets:
            return
        seen_sets.add(key)
        ok, active = _is_cot_self_maintaining(closed, net.reactions, net.food)
        if ok:
            organizations.append(
                {
                    "species": sorted(closed),
                    "reactions": sorted(r.rid for r in active),
                    "num_reactions": len(active),
                    "active_functional_tags": sorted({r.functional_tag for r in active}),
                }
            )

    if len(non_food) <= max_exact_nonfood:
        # Exact enumeration over all closed supersets of food
        n_nf = len(non_food)
        for mask in range(1 << n_nf):
            seed = {non_food[i] for i in range(n_nf) if (mask >> i) & 1}
            register_candidate(seed)
    else:
        # Structured candidate closures: bare food, single-species generators,
        # full species set, and iterative stoichiometric pruning from full set.
        register_candidate(set())
        register_candidate(all_species)
        for s in non_food:
            register_candidate({s})
        # Iterative pruning of non-self-maintaining reactions / unproducible species
        curr = set(all_species)
        for _ in range(len(non_food) + 1):
            closed = _cot_closure(curr, net.reactions, net.food)
            ok, active = _is_cot_self_maintaining(closed, net.reactions, net.food)
            if ok:
                register_candidate(closed)
                break
            # Drop species consumed without positive production in active reactions
            produced = set(net.food)
            for r in active:
                for s, c in r.net_stoich().items():
                    if c > 0:
                        produced.add(s)
            nxt = closed & produced
            if nxt == curr:
                register_candidate(set())
                break
            curr = nxt

    organizations.sort(key=lambda o: (o["num_reactions"], len(o["species"])), reverse=True)
    maximal = organizations[0] if organizations else {
        "species": sorted(net.food),
        "reactions": [],
        "num_reactions": 0,
        "active_functional_tags": [],
    }
    return {
        "num_organizations": len(organizations),
        "maximal_organization": maximal,
        "organizations": organizations[:16],
        "exact_enumeration": len(non_food) <= max_exact_nonfood,
    }


# ---------------------------------------------------------------------------
# 2. Funk et al. (2020) Lung-to-Gas-Bladder Exaptation Enablement Model
# ---------------------------------------------------------------------------


def funk_2020_lung_gas_bladder_enablement_model() -> dict[str, Any]:
    """Construct the biologically accurate Funk, Lencer & McCune (2020)
    ancestral ventral lung to dorsal hydrostatic gas-bladder model.

    Separates:
      - Ancestral ventral aerial respiration constraint-closure cycle
        (ventral outpocketing, pulmonary surfactant, pulmonary vasculature),
      - Neutral transitional dorsoventral inversion scaffold (pneumatic duct
        and dorsal relocation),
      - Exapted dorsal hydrostatic buoyancy organization (dorsal gas gland,
        rete mirabile, oval resorption valve) enabled under deep-water pressure
        even without surface air access.
    """
    food = frozenset(
        {
            "O2_air",
            "O2_water",
            "ATP_metabolic",
            "pharyngeal_endoderm",
            "water_pressure_gradient",
        }
    )
    species = food | frozenset(
        {
            "ventral_outpocketing",
            "pulmonary_surfactant",
            "pulmonary_vasculature",
            "pneumatic_duct",
            "dorsoventral_inversion_scaffold",
            "dorsal_gas_gland",
            "rete_mirabile",
            "oval_resorption_valve",
            "aerial_O2_flux",
            "hydrostatic_equilibrium",
        }
    )
    species_types = {
        **{s: "food" for s in food},
        "ventral_outpocketing": "constraint",
        "pulmonary_surfactant": "constraint",
        "pulmonary_vasculature": "constraint",
        "pneumatic_duct": "constraint",
        "dorsoventral_inversion_scaffold": "constraint",
        "dorsal_gas_gland": "constraint",
        "rete_mirabile": "constraint",
        "oval_resorption_valve": "constraint",
        "aerial_O2_flux": "functional_product",
        "hydrostatic_equilibrium": "functional_product",
    }

    reactions = (
        # Ancestral ventral lung constraint-closure cycle (aerial respiration)
        TypedReaction(
            rid="R_ventral_bud",
            reactants=frozenset({"pharyngeal_endoderm", "ATP_metabolic"}),
            products=frozenset(),
            catalysts=frozenset({"pulmonary_vasculature"}),
            enablers=frozenset({"pulmonary_vasculature"}),
            maintained=frozenset({"ventral_outpocketing"}),
            functional_tag="aerial_respiration",
        ),
        TypedReaction(
            rid="R_surfactant_secretion",
            reactants=frozenset({"ATP_metabolic"}),
            products=frozenset(),
            catalysts=frozenset({"ventral_outpocketing"}),
            enablers=frozenset({"ventral_outpocketing"}),
            maintained=frozenset({"pulmonary_surfactant"}),
            functional_tag="aerial_respiration",
        ),
        TypedReaction(
            rid="R_pulmonary_perfusion",
            reactants=frozenset({"O2_air", "ATP_metabolic"}),
            products=frozenset({"aerial_O2_flux"}),
            catalysts=frozenset({"pulmonary_surfactant"}),
            enablers=frozenset({"ventral_outpocketing", "pulmonary_surfactant"}),
            maintained=frozenset({"pulmonary_vasculature"}),
            functional_tag="aerial_respiration",
        ),
        # Homologous air-organ pneumatic duct + dorsoventral inversion scaffold
        TypedReaction(
            rid="R_pneumatic_duct_morph",
            reactants=frozenset({"pharyngeal_endoderm", "ATP_metabolic"}),
            products=frozenset(),
            catalysts=frozenset({"ventral_outpocketing"}),
            enablers=frozenset({"ventral_outpocketing", "pulmonary_surfactant"}),
            maintained=frozenset({"pneumatic_duct"}),
            functional_tag="transitional_scaffold",
        ),
        TypedReaction(
            rid="R_dorsoventral_inversion",
            reactants=frozenset({"ATP_metabolic", "water_pressure_gradient"}),
            products=frozenset(),
            catalysts=frozenset({"pneumatic_duct"}),
            enablers=frozenset({"pneumatic_duct", "pulmonary_surfactant"}),
            maintained=frozenset({"dorsoventral_inversion_scaffold"}),
            functional_tag="transitional_scaffold",
        ),
        # Exapted dorsal gas-bladder hydrostatic buoyancy cycle (Funk et al. 2020)
        TypedReaction(
            rid="R_dorsal_gas_gland",
            reactants=frozenset({"O2_water", "ATP_metabolic"}),
            products=frozenset(),
            catalysts=frozenset({"dorsoventral_inversion_scaffold"}),
            enablers=frozenset({"dorsoventral_inversion_scaffold", "rete_mirabile"}),
            maintained=frozenset({"dorsal_gas_gland"}),
            functional_tag="hydrostatic_buoyancy",
        ),
        TypedReaction(
            rid="R_rete_mirabile_exchange",
            reactants=frozenset({"O2_water", "water_pressure_gradient"}),
            products=frozenset(),
            catalysts=frozenset({"dorsal_gas_gland"}),
            enablers=frozenset({"dorsal_gas_gland", "oval_resorption_valve"}),
            maintained=frozenset({"rete_mirabile"}),
            functional_tag="hydrostatic_buoyancy",
        ),
        TypedReaction(
            rid="R_oval_valve_buoyancy",
            reactants=frozenset({"ATP_metabolic", "water_pressure_gradient"}),
            products=frozenset({"hydrostatic_equilibrium"}),
            catalysts=frozenset({"rete_mirabile"}),
            enablers=frozenset({"dorsal_gas_gland", "rete_mirabile"}),
            maintained=frozenset({"oval_resorption_valve"}),
            functional_tag="hydrostatic_buoyancy",
        ),
        # Secondary surfactant conservation in dorsal gas bladder (physoclistous autonomy)
        TypedReaction(
            rid="R_dorsal_surfactant_cooption",
            reactants=frozenset({"ATP_metabolic", "O2_water"}),
            products=frozenset(),
            catalysts=frozenset({"dorsal_gas_gland"}),
            enablers=frozenset({"dorsal_gas_gland", "oval_resorption_valve"}),
            maintained=frozenset({"pulmonary_surfactant", "dorsoventral_inversion_scaffold"}),
            functional_tag="hydrostatic_buoyancy",
        ),
    )

    net = TypedReactionNetwork(
        name="funk_2020_lung_to_gas_bladder",
        species=species,
        food=food,
        reactions=reactions,
        species_types=species_types,
    )

    # Evaluate across 4 biologically grounded perturbation regimes
    regimes = {
        "ancestral_full_access": net,
        "deep_water_no_surface_air": net.with_perturbation(
            removed_food=["O2_air"], name_suffix="deep_water"
        ),
        "rete_mirabile_knockout": net.with_perturbation(
            disabled_reactions=["R_rete_mirabile_exchange"], name_suffix="no_rete"
        ),
        "surfactant_and_buoyancy_loss": net.with_perturbation(
            removed_food=["water_pressure_gradient"], name_suffix="no_pressure_gradient"
        ),
    }

    regime_analyses: dict[str, Any] = {}
    for rname, rnet in regimes.items():
        coind = compute_coinductive_typed_closure(rnet)
        raf = compute_polynomial_raf(rnet)
        cot = compute_cot_organizations(rnet, max_exact_nonfood=10)
        regime_analyses[rname] = {
            "coinductive": coind,
            "raf": raf,
            "cot_maximal": cot["maximal_organization"],
        }

    # Explicit enablement transition graph (ancestral lung -> scaffold -> dorsal gas bladder)
    states = ["ancestral_ventral_lung", "dorsoventral_scaffold", "dorsal_gas_bladder"]
    pre_edges = [
        ("ancestral_ventral_lung", "neutral_drift", "dorsoventral_scaffold"),
        ("dorsoventral_scaffold", "neutral_drift", "ancestral_ventral_lung"),
    ]
    post_edges = pre_edges + [
        ("dorsoventral_scaffold", "enable_hydrostatic_buoyancy", "dorsal_gas_bladder"),
    ]

    return {
        "network": net,
        "regime_analyses": regime_analyses,
        "transition_graph": {
            "states": states,
            "pre_enablement_edges": pre_edges,
            "post_enablement_edges": post_edges,
            "pre_reachable_from_ancestral": ["ancestral_ventral_lung", "dorsoventral_scaffold"],
            "post_reachable_from_ancestral": states,
        },
        "causal_contrast_summary": {
            "direction": "ancestral_ventral_lung_to_dorsal_gas_bladder",
            "reference": "Funk, Lencer & McCune (2020), J. Exp. Zool. B, doi:10.1002/jez.b.22998",
            "deep_water_surviving_tags_coinductive": regime_analyses["deep_water_no_surface_air"][
                "coinductive"
            ]["active_functional_tags"],
            "rete_knockout_surviving_tags_coinductive": regime_analyses["rete_mirabile_knockout"][
                "coinductive"
            ]["active_functional_tags"],
        },
    }


# ---------------------------------------------------------------------------
# 3. Limited Anticipation Audit & Stochastic-Bisimulation Refinement
# ---------------------------------------------------------------------------


def total_variation_distance(p: Sequence[float] | np.ndarray, q: Sequence[float] | np.ndarray) -> float:
    """Compute exact total variation distance `(1/2) * sum_i |p_i - q_i|`."""
    pa = np.asarray(p, dtype=float)
    qa = np.asarray(q, dtype=float)
    if pa.shape != qa.shape:
        raise ValueError(f"Shape mismatch: {pa.shape} vs {qa.shape}")
    return float(0.5 * np.sum(np.abs(pa - qa)))


def anticipation_horizon_audit(
    mu0: Sequence[float] | np.ndarray,
    mu1: Sequence[float] | np.ndarray,
    predictors: Mapping[str, Sequence[float] | np.ndarray] | None = None,
    px: Sequence[float] | np.ndarray | None = None,
    py: Sequence[float] | np.ndarray | None = None,
    candidate_type_predictions: Mapping[str, Sequence[float] | np.ndarray] | None = None,
) -> dict[str, Any]:
    """Audit worst-case anticipation error against the exact Le Cam / Review-I L1352
    lower bound `(1 - TV(mu0, mu1)) / 2` (equals `1/2` when `mu0 == mu1`), and
    optionally audit the stochastic-bisimulation split margin `TV(px, py) / 2`.
    """
    p0 = np.asarray(mu0, dtype=float)
    p1 = np.asarray(mu1, dtype=float)
    if p0.shape != p1.shape or p0.ndim != 1:
        raise ValueError("mu0 and mu1 must be 1D arrays of identical length")
    if np.any(p0 < -1e-12) or np.any(p1 < -1e-12):
        raise ValueError("Distributions must be nonnegative")
    p0 = p0 / np.sum(p0)
    p1 = p1 / np.sum(p1)

    tv_prefix = total_variation_distance(p0, p1)
    theoretical_floor = 0.5 * (1.0 - tv_prefix)

    # Default benchmark predictor family if none supplied
    n_h = p0.size
    pred_map: dict[str, np.ndarray] = {}
    if predictors is None:
        pred_map["uniform_half"] = np.full(n_h, 0.5, dtype=float)
        pred_map["always_0"] = np.zeros(n_h, dtype=float)
        pred_map["always_1"] = np.ones(n_h, dtype=float)
        pred_map["likelihood_ratio_bayes"] = (p1 > p0).astype(float)
        pred_map["tie_randomized_bayes"] = np.where(
            np.isclose(p0, p1, atol=1e-12), 0.5, (p1 > p0).astype(float)
        )
    else:
        for k, v in predictors.items():
            arr = np.asarray(v, dtype=float)
            if arr.shape != p0.shape:
                raise ValueError(f"Predictor {k!r} shape {arr.shape} != {p0.shape}")
            pred_map[k] = arr

    predictor_results: dict[str, dict[str, float | bool]] = {}
    all_respect_floor = True
    for name, pi in pred_map.items():
        err0 = float(np.dot(p0, pi))
        err1 = float(np.dot(p1, 1.0 - pi))
        worst = max(err0, err1)
        respects = worst >= theoretical_floor - 1e-12
        all_respect_floor = all_respect_floor and respects
        predictor_results[name] = {
            "err_world0": err0,
            "err_world1": err1,
            "err_sum": err0 + err1,
            "worst_case_error": worst,
            "margin_above_floor": worst - theoretical_floor,
            "respects_floor": respects,
        }

    result: dict[str, Any] = {
        "tv_prefix": tv_prefix,
        "indistinguishable_prefix": bool(tv_prefix <= 1e-12),
        "theoretical_anticipation_floor": theoretical_floor,
        "all_predictors_respect_floor": all_respect_floor,
        "predictors": predictor_results,
    }

    if px is not None and py is not None:
        pxa = np.asarray(px, dtype=float)
        pya = np.asarray(py, dtype=float)
        tv_split = total_variation_distance(pxa, pya)
        half_tv = 0.5 * tv_split
        midpoint = 0.5 * (pxa + pya)

        cand_map: dict[str, np.ndarray] = {
            "midpoint": midpoint,
            "point_px": pxa,
            "point_py": pya,
        }
        if candidate_type_predictions is not None:
            for k, v in candidate_type_predictions.items():
                cand_map[k] = np.asarray(v, dtype=float)

        split_eval: dict[str, dict[str, float | bool]] = {}
        all_split_ok = True
        for name, v in cand_map.items():
            dx = total_variation_distance(pxa, v)
            dy = total_variation_distance(pya, v)
            worst_tv = max(dx, dy)
            ok = worst_tv >= half_tv - 1e-12
            all_split_ok = all_split_ok and ok
            split_eval[name] = {
                "tv_from_px": dx,
                "tv_from_py": dy,
                "worst_case_tv": worst_tv,
                "margin_above_half_tv": worst_tv - half_tv,
                "respects_half_tv_floor": ok,
            }

        result["bisimulation_split"] = {
            "tv_px_py": tv_split,
            "half_tv_floor": half_tv,
            "midpoint_attains_exact_floor": bool(
                abs(split_eval["midpoint"]["worst_case_tv"] - half_tv) <= 1e-12
            ),
            "all_predictions_respect_floor": all_split_ok,
            "candidates": split_eval,
        }

    return result


def compute_stochastic_bisimulation_refinement(
    kernels: Mapping[str, np.ndarray],
    observables: Mapping[str, Sequence[Any]],
    initial_partition: Sequence[Sequence[int]],
    tol: float = 1e-10,
) -> dict[str, Any]:
    """Compute the unique coarsest stochastic-bisimulation refinement of
    `initial_partition` relative to actions `kernels` and immediate reports
    `observables` (Review-I Proposition 1; Givan, Dean & Greig 2003).
    """
    actions = sorted(kernels.keys())
    if not actions:
        raise ValueError("kernels must contain at least one action")
    n = kernels[actions[0]].shape[0]
    partition: list[tuple[int, ...]] = [tuple(sorted(block)) for block in initial_partition]
    init_blocks = len(partition)
    rounds = 0
    split_witnesses: list[dict[str, Any]] = []

    while True:
        new_partition: list[tuple[int, ...]] = []
        changed = False
        for block in partition:
            # Group states inside block by exact signature: immediate observables
            # plus transition probability mass into each current block under each action
            groups: list[tuple[tuple[Any, ...], np.ndarray, list[int]]] = []
            for s in block:
                obs_sig = tuple(observables[a][s] for a in actions)
                prob_vec = np.array(
                    [
                        float(np.sum(kernels[a][s, list(b)]))
                        for a in actions
                        for b in partition
                    ],
                    dtype=float,
                )
                matched = False
                for g_obs, g_prob, g_members in groups:
                    if g_obs == obs_sig and np.allclose(g_prob, prob_vec, atol=tol, rtol=0.0):
                        g_members.append(s)
                        matched = True
                        break
                if not matched:
                    groups.append((obs_sig, prob_vec, [s]))

            if len(groups) > 1:
                changed = True
                # Record quantitative TV/2 split witness between first two distinct sub-blocks
                s1 = groups[0][2][0]
                s2 = groups[1][2][0]
                max_action_tv = 0.0
                witness_action = actions[0]
                for a in actions:
                    p1 = np.array([float(np.sum(kernels[a][s1, list(b)])) for b in partition])
                    p2 = np.array([float(np.sum(kernels[a][s2, list(b)])) for b in partition])
                    tv = total_variation_distance(p1, p2)
                    if tv >= max_action_tv:
                        max_action_tv = tv
                        witness_action = a
                split_witnesses.append(
                    {
                        "round": rounds + 1,
                        "split_block": list(block),
                        "sub_blocks": [sorted(g[2]) for g in groups],
                        "witness_states": [s1, s2],
                        "witness_action": witness_action,
                        "tv_distance": max_action_tv,
                        "half_tv_loss_floor": 0.5 * max_action_tv,
                    }
                )
            for _, _, members in groups:
                new_partition.append(tuple(sorted(members)))

        if not changed:
            break
        partition = sorted(new_partition)
        rounds += 1

    return {
        "initial_partition": [list(b) for b in initial_partition],
        "refined_partition": [list(b) for b in partition],
        "initial_num_blocks": init_blocks,
        "refined_num_blocks": len(partition),
        "refinement_rounds": rounds,
        "within_bound_n_minus_p0": rounds <= (n - init_blocks),
        "split_witnesses": split_witnesses,
    }


# ---------------------------------------------------------------------------
# 4. Kalman / Krylov Observability & Archive-Repair Subspace Dimension
# ---------------------------------------------------------------------------


def _rational_rref_pivot_cols(M: list[list[Fraction]]) -> list[int]:
    """Return exact pivot column indices of a rational matrix via Gaussian elimination."""
    if not M or not M[0]:
        return []
    rows = len(M)
    cols = len(M[0])
    A = [row[:] for row in M]
    pivots: list[int] = []
    r = 0
    for c in range(cols):
        pivot_row = None
        for i in range(r, rows):
            if A[i][c] != 0:
                pivot_row = i
                break
        if pivot_row is None:
            continue
        A[r], A[pivot_row] = A[pivot_row], A[r]
        piv = A[r][c]
        A[r] = [val / piv for val in A[r]]
        for i in range(rows):
            if i != r and A[i][c] != 0:
                factor = A[i][c]
                A[i] = [A[i][j] - factor * A[r][j] for j in range(cols)]
        pivots.append(c)
        r += 1
        if r == rows:
            break
    return pivots


def _to_exact_fraction_entry(val: Any) -> Fraction:
    """Convert a scalar entry to an exact `Fraction` without float rounding or denominator capping."""
    if isinstance(val, Fraction):
        return val
    if isinstance(val, bool):
        raise TypeError(f"Boolean is not a valid matrix entry: {val!r}")
    if isinstance(val, (int, np.integer)):
        return Fraction(int(val))
    if isinstance(val, (float, np.floating)):
        fval = float(val)
        if not math.isfinite(fval):
            raise ValueError(f"Non-finite matrix entry rejected in exact rational mode: {fval!r}")
        return Fraction(fval)
    return Fraction(val)


def _to_fraction_matrix(arr: Any, max_denom: int | None = None) -> list[list[Fraction]]:
    """Convert a 1D/2D array or nested sequence directly to exact `Fraction` entries.

    Preserves exact `Fraction`, integer, and binary dyadic float entries (such as `2^-36`)
    without converting through float64 or truncating denominators unless `max_denom` is
    explicitly requested by the caller.
    """
    if isinstance(arr, np.ndarray):
        if arr.ndim == 1:
            rows_raw = [[arr[i]] for i in range(arr.shape[0])]
        elif arr.ndim == 2:
            rows_raw = [[arr[i, j] for j in range(arr.shape[1])] for i in range(arr.shape[0])]
        else:
            raise ValueError(f"Expected 1D or 2D array, got ndim={arr.ndim}")
    else:
        seq = list(arr)
        if not seq:
            return []
        if isinstance(seq[0], (list, tuple, np.ndarray)):
            rows_raw = [list(row) for row in seq]
        else:
            rows_raw = [[v] for v in seq]

    out: list[list[Fraction]] = []
    for row in rows_raw:
        qrow = [_to_exact_fraction_entry(v) for v in row]
        if max_denom is not None:
            qrow = [q.limit_denominator(max_denom) for q in qrow]
        out.append(qrow)
    return out


def archive_repair_subspace_dim(
    A: Any,
    V_prime: Any,
    tol: float = 1e-10,
    exact_rational: bool = False,
) -> dict[str, Any]:
    """Compute the exact archive-repair dimension `d = dim(col A + V') - rank A`
    and extract a minimal `d`-column repair basis `C` from columns of `V_prime`
    (Foundations-II P07 Theorem 1, Eq. 3).

    Parameters
    ----------
    A : array or nested sequence of shape (n, m)
        Columns span the archived linear population summaries `col(A)`. May contain exact
        `Fraction`, integer, or finite floating-point entries.
    V_prime : array or nested sequence of shape (n, p)
        Columns span the enlarged observability / test space `V'`.
    tol : float
        Singular-value tolerance for tolerance-dependent numerical rank estimation.
    exact_rational : bool
        If True, pivot directly on the original exact `Fraction` entries (no float loss,
        no denominator capping) and report exact rational ranks/repair dimensions at top level
        alongside a separately labeled `numerical_tol_dependent` diagnostic block.
    """
    M_A_exact = _to_fraction_matrix(A) if exact_rational else None
    M_V_exact = _to_fraction_matrix(V_prime) if exact_rational else None

    A_arr = np.asarray(
        [[float(v) for v in row] for row in M_A_exact] if M_A_exact is not None else A,
        dtype=float,
    )
    V_arr = np.asarray(
        [[float(v) for v in row] for row in M_V_exact] if M_V_exact is not None else V_prime,
        dtype=float,
    )
    if A_arr.ndim == 1:
        A_arr = A_arr[:, None]
    if V_arr.ndim == 1:
        V_arr = V_arr[:, None]
    if A_arr.shape[0] != V_arr.shape[0]:
        raise ValueError(f"Row mismatch: A has {A_arr.shape[0]}, V_prime has {V_arr.shape[0]}")

    n = A_arr.shape[0]
    m = A_arr.shape[1]
    joint = np.hstack([A_arr, V_arr]) if (m > 0 and V_arr.shape[1] > 0) else (
        V_arr if m == 0 else A_arr
    )

    num_rank_A = int(np.linalg.matrix_rank(A_arr, tol=tol)) if m > 0 else 0
    num_dim_V_prime = int(np.linalg.matrix_rank(V_arr, tol=tol)) if V_arr.shape[1] > 0 else 0
    num_dim_sum = int(np.linalg.matrix_rank(joint, tol=tol)) if joint.shape[1] > 0 else 0
    num_repair_dim = num_dim_sum - num_rank_A

    # Constructively select `num_repair_dim` independent repair columns from V_prime (tolerance-dependent)
    basis_cols: list[np.ndarray] = []
    for j in range(m):
        col = A_arr[:, j].copy()
        for q in basis_cols:
            col -= float(np.dot(q, col)) * q
        norm = float(np.linalg.norm(col))
        if norm > tol:
            basis_cols.append(col / norm)

    num_selected_v_indices: list[int] = []
    for j in range(V_arr.shape[1]):
        col = V_arr[:, j].copy()
        for q in basis_cols:
            col -= float(np.dot(q, col)) * q
        norm = float(np.linalg.norm(col))
        if norm > tol:
            basis_cols.append(col / norm)
            num_selected_v_indices.append(j)

    num_repair_matrix = (
        V_arr[:, num_selected_v_indices]
        if num_selected_v_indices
        else np.zeros((n, 0), dtype=float)
    )
    num_repaired_joint = (
        np.hstack([A_arr, num_repair_matrix]) if num_repair_matrix.shape[1] > 0 else A_arr
    )
    num_repaired_rank = (
        int(np.linalg.matrix_rank(num_repaired_joint, tol=tol))
        if num_repaired_joint.shape[1] > 0
        else 0
    )

    numerical_summary = {
        "tol": float(tol),
        "rank_A": num_rank_A,
        "dim_V_prime": num_dim_V_prime,
        "dim_colA_plus_V_prime": num_dim_sum,
        "repair_dim": num_repair_dim,
        "exact_recovery_possible": num_repair_dim == 0,
        "selected_repair_column_indices": num_selected_v_indices,
        "repaired_rank": num_repaired_rank,
    }

    if exact_rational:
        assert M_A_exact is not None and M_V_exact is not None
        M_joint = [M_A_exact[i] + M_V_exact[i] for i in range(n)]
        piv_A = _rational_rref_pivot_cols(M_A_exact)
        piv_V = _rational_rref_pivot_cols(M_V_exact)
        piv_joint = _rational_rref_pivot_cols(M_joint)
        rat_rank_A = len(piv_A)
        rat_dim_V = len(piv_V)
        rat_dim_sum = len(piv_joint)
        rat_repair_dim = rat_dim_sum - rat_rank_A
        rat_repair_cols = [c - m for c in piv_joint if c >= m]
        M_repaired = [
            M_A_exact[i] + [M_V_exact[i][c] for c in rat_repair_cols]
            for i in range(n)
        ]
        rat_repaired_rank = len(_rational_rref_pivot_cols(M_repaired))
        rat_repair_matrix = (
            V_arr[:, rat_repair_cols] if rat_repair_cols else np.zeros((n, 0), dtype=float)
        )
        return {
            "ambient_dim": n,
            "rank_mode": "exact_rational_pivoting",
            "rank_A": rat_rank_A,
            "dim_V_prime": rat_dim_V,
            "dim_colA_plus_V_prime": rat_dim_sum,
            "repair_dim": rat_repair_dim,
            "exact_recovery_possible": rat_repair_dim == 0,
            "selected_repair_column_indices": rat_repair_cols,
            "repair_matrix": rat_repair_matrix,
            "repaired_rank": rat_repaired_rank,
            "repair_restores_full_span": (
                len(rat_repair_cols) == rat_repair_dim and rat_repaired_rank == rat_dim_sum
            ),
            "numerical_tol_dependent": numerical_summary,
            "exact_rational": {
                "rank_A": rat_rank_A,
                "dim_V_prime": rat_dim_V,
                "dim_colA_plus_V_prime": rat_dim_sum,
                "repair_dim": rat_repair_dim,
                "selected_repair_column_indices": rat_repair_cols,
                "matches_numerical": (rat_repair_dim == num_repair_dim),
            },
        }

    return {
        "ambient_dim": n,
        "rank_mode": "numerical_tolerance_dependent",
        "rank_A": num_rank_A,
        "dim_V_prime": num_dim_V_prime,
        "dim_colA_plus_V_prime": num_dim_sum,
        "repair_dim": num_repair_dim,
        "exact_recovery_possible": num_repair_dim == 0,
        "selected_repair_column_indices": num_selected_v_indices,
        "repair_matrix": num_repair_matrix,
        "repaired_rank": num_repaired_rank,
        "repair_restores_full_span": (
            len(num_selected_v_indices) == num_repair_dim and num_repaired_rank == num_dim_sum
        ),
        "numerical_tol_dependent": numerical_summary,
    }


def krylov_observability_space(
    transition_ops: Mapping[tuple[str, str], np.ndarray],
    max_steps: int | None = None,
    tol: float = 1e-10,
) -> dict[str, Any]:
    """Compute the nested Krylov observability test space (Foundations-II P07 Eq. 2):
        V_0 = span{1},  V_{k+1} = V_k + sum_{u,y} M_{u,y} V_k.

    Returns an exact column basis of test vectors `f_w = M_w 1`, their witness
    words `w`, dimension growth trajectory, and exact stabilization step `<= n - 1`.
    """
    if not transition_ops:
        raise ValueError("transition_ops must be nonempty")
    first_M = next(iter(transition_ops.values()))
    n = first_M.shape[0]
    steps_limit = (n - 1) if max_steps is None else max_steps

    ones = np.ones(n, dtype=float)
    basis_vectors: list[np.ndarray] = [ones]
    ortho_basis: list[np.ndarray] = [ones / float(np.linalg.norm(ones))]
    witness_words: list[tuple[tuple[str, str], ...]] = [()]
    dims_by_step: list[int] = [1]

    op_items = sorted(transition_ops.items(), key=lambda kv: kv[0])
    frontier: list[tuple[np.ndarray, tuple[tuple[str, str], ...]]] = [(ones, ())]
    stabilization_step = 0

    for step in range(1, steps_limit + 1):
        new_frontier: list[tuple[np.ndarray, tuple[tuple[str, str], ...]]] = []
        for vec, word in frontier:
            for (u, y), M in op_items:
                cand = M @ vec
                resid = cand.copy()
                for q in ortho_basis:
                    resid -= float(np.dot(q, resid)) * q
                norm = float(np.linalg.norm(resid))
                if norm > tol:
                    ortho_basis.append(resid / norm)
                    basis_vectors.append(cand)
                    new_word = ((u, y),) + word
                    witness_words.append(new_word)
                    new_frontier.append((cand, new_word))
        dims_by_step.append(len(basis_vectors))
        if not new_frontier:
            break
        stabilization_step = step
        frontier = new_frontier

    B = np.column_stack(basis_vectors)
    return {
        "basis_matrix": B,
        "dimension": len(basis_vectors),
        "witness_words": [list(w) for w in witness_words],
        "dims_by_step": dims_by_step,
        "stabilization_step": stabilization_step,
        "within_n_minus_1_bound": stabilization_step <= max(0, n - 1),
    }


def construct_indistinguishable_law_pair(
    A: np.ndarray,
    f: np.ndarray,
    tol: float = 1e-10,
) -> dict[str, Any]:
    """Given archive matrix `A` (whose column space contains `1`) and target test
    column `f notin col(A)`, construct two valid probability laws `mu1, mu2` with
    identical archived summaries `mu1 @ A == mu2 @ A` and strictly different
    expectations `mu1 @ f != mu2 @ f` (Foundations-II P07 Thm 1 proof).
    """
    A_arr = np.asarray(A, dtype=float)
    f_arr = np.asarray(f, dtype=float).reshape(-1)
    n = A_arr.shape[0]
    if f_arr.size != n:
        raise ValueError("Dimension mismatch between A and f")

    # Project f orthogonally onto col(A)^perp
    U, s, _ = np.linalg.svd(A_arr, full_matrices=False)
    r = int(np.sum(s > tol))
    U_r = U[:, :r]
    v = f_arr - U_r @ (U_r.T @ f_arr)
    v_norm = float(np.linalg.norm(v))
    if v_norm <= tol:
        return {
            "f_in_col_A": True,
            "indistinguishable_pair_exists": False,
        }

    # Normalize v so v @ f = 1 and construct uniform +/- t v inside the simplex
    vf = float(np.dot(v, f_arr))
    v = v / vf
    L = 1.0 + float(np.sum(np.abs(v)))
    t = 0.5 / (n * L)
    mu1 = np.full(n, 1.0 / n, dtype=float) + t * v
    mu2 = np.full(n, 1.0 / n, dtype=float) - t * v

    archive_diff = float(np.max(np.abs((mu1 - mu2) @ A_arr)))
    test_diff = float(abs(np.dot(mu1, f_arr) - np.dot(mu2, f_arr)))
    return {
        "f_in_col_A": False,
        "indistinguishable_pair_exists": True,
        "mu1": mu1,
        "mu2": mu2,
        "max_archive_summary_diff": archive_diff,
        "test_expectation_diff": test_diff,
        "valid_probability_laws": bool(
            np.all(mu1 >= -1e-12)
            and np.all(mu2 >= -1e-12)
            and abs(np.sum(mu1) - 1.0) <= 1e-12
            and abs(np.sum(mu2) - 1.0) <= 1e-12
        ),
    }


def build_six_state_delayed_witness() -> dict[str, Any]:
    """Construct the exact 6-state `{p, q, r, s, t, d}` delayed-revelation witness
    from Foundations-II P07 Section 3.

    Under old action `a`: `dim V = 4` (`p` and `q` share identical output laws
    forever: `alpha`, fair bit, then `alpha` forever).
    Under enlarged action set `{a, b}`: `dim V' = 6`, repair dimension `d = 2`,
    and `p` vs `q` have identical immediate report `alpha` under `b` yet disjoint
    support under the 2-step word `(a, alpha)(b, 1)` (error floor `>= 1/2` on old
    merged `{p, q}`).
    """
    states = ["p", "q", "r", "s", "t", "d"]
    idx = {s: i for i, s in enumerate(states)}
    n = 6

    def make_mat(entries: list[tuple[str, str, float]]) -> np.ndarray:
        M = np.zeros((n, n), dtype=float)
        for src, dst, prob in entries:
            M[idx[src], idx[dst]] += prob
        return M

    ops_old: dict[tuple[str, str], np.ndarray] = {
        ("a", "alpha"): make_mat(
            [("p", "r", 0.5), ("p", "s", 0.5), ("q", "t", 1.0), ("d", "d", 1.0)]
        ),
        ("a", "0"): make_mat([("r", "d", 1.0), ("t", "d", 0.5)]),
        ("a", "1"): make_mat([("s", "d", 1.0), ("t", "d", 0.5)]),
    }
    ops_new: dict[tuple[str, str], np.ndarray] = {
        **ops_old,
        ("b", "alpha"): make_mat(
            [("p", "r", 0.5), ("p", "s", 0.5), ("q", "t", 1.0), ("d", "d", 1.0)]
        ),
        ("b", "0"): make_mat([("r", "d", 1.0), ("s", "d", 1.0)]),
        ("b", "1"): make_mat([("t", "d", 1.0)]),
    }

    V_old = krylov_observability_space(ops_old)
    V_new = krylov_observability_space(ops_new)
    repair = archive_repair_subspace_dim(
        V_old["basis_matrix"], V_new["basis_matrix"], exact_rational=True
    )

    # Evaluate the 2-step separating word (a, alpha) followed by (b, 1)
    f_delayed = ops_new[("a", "alpha")] @ (ops_new[("b", "1")] @ np.ones(n))
    unrec = construct_indistinguishable_law_pair(V_old["basis_matrix"], f_delayed)

    # Check old-action transcript distribution equality on p vs q across length-2 words
    # (alpha, 0) and (alpha, 1): both equal (0.5, 0.5)
    f_a_alpha_0 = ops_old[("a", "alpha")] @ (ops_old[("a", "0")] @ np.ones(n))
    f_a_alpha_1 = ops_old[("a", "alpha")] @ (ops_old[("a", "1")] @ np.ones(n))
    mu_p = np.array([f_a_alpha_0[idx["p"]], f_a_alpha_1[idx["p"]]])
    mu_q = np.array([f_a_alpha_0[idx["q"]], f_a_alpha_1[idx["q"]]])
    audit = anticipation_horizon_audit(
        mu_p,
        mu_q,
        px=np.array([1.0 - f_delayed[idx["p"]], f_delayed[idx["p"]]]),
        py=np.array([1.0 - f_delayed[idx["q"]], f_delayed[idx["q"]]]),
    )

    return {
        "states": states,
        "dim_V_old": V_old["dimension"],
        "dim_V_new": V_new["dimension"],
        "repair_dim": repair["repair_dim"],
        "exact_rational_repair": repair["exact_rational"],
        "delayed_word": [("a", "alpha"), ("b", "1")],
        "delayed_word_values": {s: float(f_delayed[idx[s]]) for s in states},
        "immediate_b_report_p_eq_q": bool(
            np.allclose(
                [np.sum(ops_new[("b", y)][idx["p"]]) for y in ("alpha", "0", "1")],
                [np.sum(ops_new[("b", y)][idx["q"]]) for y in ("alpha", "0", "1")],
            )
        ),
        "indistinguishable_law_witness": {
            "f_in_col_A": unrec["f_in_col_A"],
            "max_archive_summary_diff": unrec["max_archive_summary_diff"],
            "test_expectation_diff": unrec["test_expectation_diff"],
            "valid_probability_laws": unrec["valid_probability_laws"],
        },
        "anticipation_audit": audit,
    }


# ---------------------------------------------------------------------------
# 5. Process-Enablement Graph (PEG) Analysis & Multi-Step Krylov Scaling Helpers
# ---------------------------------------------------------------------------


def compute_process_enablement_graph(net: TypedReactionNetwork) -> dict[str, Any]:
    """Construct and analyze the Brown & Vittadello (arXiv:2411.17012, 2025)
    Process-Enablement Graph (PEG) of a finite typed reaction network.

    A directed enablement edge `r1 -> r2` exists whenever a constraint or
    catalytic product supplied by `r1` (`r1.maintained | r1.products`) satisfies
    an enabling or catalytic requirement of `r2` (`r2.enablers | r2.catalysts`).

    Pure PEG closure retains processes whose non-food enabling/catalytic
    dependencies are sustained within the surviving process set (including
    self-enabling strongly connected components and processes enabled by them),
    intentionally operating purely on process-enablement topology without
    checking conjunctive food-closure reachability of consumed material
    reactants. Comparing pure PEG against RAF, COT, and `Phi_coind` therefore
    isolates the exact gap between pure enablement topology and joint
    material-plus-constraint coinductive closure.
    """
    rxns = list(net.reactions)
    rxn_by_id = {r.rid: r for r in rxns}

    # Iteratively prune reactions whose conjunctive enablers or disjunctive
    # catalysts lack support from external food or surviving reactions'
    # maintained/product outputs (pure process-enablement pruning, ignoring
    # consumed material reactant food-closure).
    active: list[TypedReaction] = list(rxns)
    iterations = 0
    while True:
        supplied: set[str] = set(net.food)
        for r in active:
            supplied.update(r.maintained)
            supplied.update(r.products)
        nxt = [
            r
            for r in active
            if r.enablers.issubset(supplied)
            and ((not r.catalysts) or bool(r.catalysts & supplied))
        ]
        if len(nxt) == len(active):
            break
        active = nxt
        iterations += 1

    # Build directed process-enablement adjacency among surviving reactions
    adj: dict[str, set[str]] = {r.rid: set() for r in active}
    edge_count = 0
    for r1 in active:
        out_set = r1.maintained | r1.products
        for r2 in active:
            req_set = r2.enablers | r2.catalysts
            if out_set & req_set:
                if r2.rid not in adj[r1.rid]:
                    adj[r1.rid].add(r2.rid)
                    edge_count += 1

    # Tarjan's strongly connected components algorithm on active PEG
    index_counter = 0
    indices: dict[str, int] = {}
    lowlink: dict[str, int] = {}
    stack: list[str] = []
    on_stack: set[str] = set()
    sccs: list[list[str]] = []

    def strongconnect(v: str) -> None:
        nonlocal index_counter
        indices[v] = index_counter
        lowlink[v] = index_counter
        index_counter += 1
        stack.append(v)
        on_stack.add(v)
        for w in sorted(adj.get(v, ())):
            if w not in indices:
                strongconnect(w)
                lowlink[v] = min(lowlink[v], lowlink[w])
            elif w in on_stack:
                lowlink[v] = min(lowlink[v], indices[w])
        if lowlink[v] == indices[v]:
            comp: list[str] = []
            while True:
                w = stack.pop()
                on_stack.remove(w)
                comp.append(w)
                if w == v:
                    break
            sccs.append(sorted(comp))

    for node in sorted(adj.keys()):
        if node not in indices:
            strongconnect(node)

    nontrivial_sccs = [
        comp
        for comp in sccs
        if len(comp) >= 2 or (len(comp) == 1 and comp[0] in adj[comp[0]])
    ]
    rids = sorted(r.rid for r in active)
    tags = sorted({r.functional_tag for r in active})
    return {
        "peg_reactions": rids,
        "num_reactions": len(rids),
        "active_functional_tags": tags,
        "num_enablement_edges": edge_count,
        "num_sccs": len(sccs),
        "nontrivial_sccs": nontrivial_sccs,
        "largest_scc_size": max((len(c) for c in nontrivial_sccs), default=0),
        "iterations": iterations,
        "is_nonempty": len(rids) > 0,
        "active_reaction_ids": [r for r in rids if r in rxn_by_id],
    }


def check_archive_repair_subadditivity(
    A: np.ndarray,
    V1: np.ndarray,
    V2: np.ndarray,
    tol: float = 1e-10,
) -> dict[str, Any]:
    """Verify exact subadditivity `d(A, V1 + V2) <= d(A, V1) + d(A, V2)` and
    bounds `0 <= d(A, V) <= min(dim V, n - rank A)` for linear archive repair.
    """
    r1 = archive_repair_subspace_dim(A, V1, tol=tol)
    r2 = archive_repair_subspace_dim(A, V2, tol=tol)
    V_joint = np.hstack([V1, V2])
    r_joint = archive_repair_subspace_dim(A, V_joint, tol=tol)
    d1 = r1["repair_dim"]
    d2 = r2["repair_dim"]
    dj = r_joint["repair_dim"]
    n = r_joint["ambient_dim"]
    rank_A = r_joint["rank_A"]
    return {
        "d1": d1,
        "d2": d2,
        "d_joint": dj,
        "subadditive": dj <= d1 + d2,
        "synergy_overlap": (d1 + d2) - dj,
        "bounds_hold": (
            0 <= dj <= min(r_joint["dim_V_prime"], n - rank_A)
            and 0 <= d1 <= min(r1["dim_V_prime"], n - rank_A)
            and 0 <= d2 <= min(r2["dim_V_prime"], n - rank_A)
        ),
    }


def build_delayed_revelation_scaled_system(
    n_states: int,
    delay: int,
    rng: np.random.Generator,
    mode: str = "delayed_mixture",
) -> dict[str, Any]:
    """Construct a scaled `n_states`-state stochastic transition machine with
    observation-revelation delay `delay >= 1` separating ancestral action `a`
    from newly enabled action `b`, supporting three algebraic regimes:

    - `mode="delayed_mixture"`: embeds coupled delayed-revelation modules
      (generalizing the canonical 6-state witness) with per-module mixture
      degeneracies `2 f(t_k) = f(r_k) + f(s_k)` and twin chains of length
      `delay`, yielding `d > Delta |T|` and 100% immediate-report blindness
      under `b` on twin states.
    - `mode="shared_channel_split"`: a single newly enabled physical channel
      splits many ancestral-equivalent variants along a low-dimensional linear
      test vector, exhibiting the reverse separation `d < Delta |T|`.
    - `mode="deterministic_readout"`: honest boundary control where `b` adds
      orthogonal immediate deterministic probes without mixture degeneracies,
      yielding `d == Delta |T|` identically.
    """
    if n_states < 6:
        raise ValueError("n_states must be >= 6")
    if delay < 1:
        raise ValueError("delay must be >= 1")
    if mode not in ("delayed_mixture", "shared_channel_split", "deterministic_readout"):
        raise ValueError(f"Unknown mode: {mode}")

    n = n_states
    ops_old: dict[tuple[str, str], np.ndarray] = {}
    ops_new: dict[tuple[str, str], np.ndarray] = {}
    twin_pair: tuple[int, int] | None = None
    effective_delay = 1

    if mode == "deterministic_readout":
        k_old = max(2, n // 2)
        for c in range(k_old):
            M = np.zeros((n, n), dtype=float)
            for i in range(n):
                if i % k_old == c:
                    M[i, i] = 1.0
            ops_old[("a", f"c{c}")] = M
            ops_new[("a", f"c{c}")] = M.copy()
        n_reveal = min(n - k_old, max(2, n // 3))
        reveal_idx = sorted(int(x) for x in rng.choice(n, size=n_reveal, replace=False))
        reveal_set = set(reveal_idx)
        for s in reveal_idx:
            M = np.zeros((n, n), dtype=float)
            M[s, s] = 1.0
            ops_new[("b", f"id{s}")] = M
        M_bg = np.zeros((n, n), dtype=float)
        for i in range(n):
            if i not in reveal_set:
                M_bg[i, i] = 1.0
        ops_new[("b", "bg")] = M_bg
        effective_delay = 1

    elif mode == "shared_channel_split":
        # Ancestral action `a` groups states into 2 coarse blocks; newly enabled
        # action `b` emits a single binary report (`0`/`1`) with distinct response
        # probabilities across all states in block 0, splitting Delta |T| = m - 1
        # individual point types while adding only d = 1 linear test dimension!
        sink = n - 1
        M_a0 = np.zeros((n, n), dtype=float)
        M_a1 = np.zeros((n, n), dtype=float)
        split_count = max(3, n // 2)
        for i in range(split_count):
            M_a0[i, sink] = 1.0
        for i in range(split_count, n):
            M_a1[i, sink] = 1.0
        ops_old = {("a", "0"): M_a0, ("a", "1"): M_a1}
        ops_new = {("a", "0"): M_a0.copy(), ("a", "1"): M_a1.copy()}

        M_b0 = np.zeros((n, n), dtype=float)
        M_b1 = np.zeros((n, n), dtype=float)
        probs = np.linspace(0.10, 0.90, split_count)
        for i in range(split_count):
            p = float(probs[i])
            M_b0[i, sink] = p
            M_b1[i, sink] = 1.0 - p
        for i in range(split_count, n):
            M_b0[i, sink] = 1.0
        ops_new[("b", "0")] = M_b0
        ops_new[("b", "1")] = M_b1
        effective_delay = 1

    else:
        # `mode == "delayed_mixture"`:
        # Reserve absorbing sink = n - 1.
        # Build Module 0 with twin chains of length `chain_len = min(delay, ...)`
        # feeding into a mixture-degenerate triple (r0, s0, t0), PLUS as many
        # independent 5-state delayed-revelation sub-modules (p_m, q_m, r_m, s_m, t_m)
        # as fit inside n - 1, each with its own dedicated output symbols under `a`
        # and `b` so that BOTH `d` and `Delta |T|` scale linearly with `n` while
        # `d - Delta |T| = num_modules >= 1` strictly!
        sink = n - 1
        chain_len = max(1, min(delay, max(1, (n - 4) // 2)))
        # Allocate Module 0: 2*chain_len twin chain nodes + 3 triple nodes
        mod0_size = 2 * chain_len + 3
        p0_chain = list(range(0, chain_len))
        q0_chain = list(range(chain_len, 2 * chain_len))
        r0, s0, t0 = 2 * chain_len, 2 * chain_len + 1, 2 * chain_len + 2
        twin_pair = (p0_chain[0], q0_chain[0])
        effective_delay = chain_len + 1

        # Remaining states packed into independent 5-state delayed modules
        # (p_m, q_m, r_m, s_m, t_m) each adding +2 to d and +1 to Delta |T|.
        cursor = mod0_size
        extra_mods: list[tuple[int, int, int, int, int]] = []
        while cursor + 5 <= sink:
            extra_mods.append((cursor, cursor + 1, cursor + 2, cursor + 3, cursor + 4))
            cursor += 5
        leftovers = list(range(cursor, sink))

        # Shared absorbing alpha matrix for twin chains + sink
        M_a_alpha = np.zeros((n, n), dtype=float)
        M_b_alpha = np.zeros((n, n), dtype=float)
        M_a_alpha[sink, sink] = 1.0
        M_b_alpha[sink, sink] = 1.0

        # Module 0 twin chain
        for step in range(chain_len - 1):
            M_a_alpha[p0_chain[step], p0_chain[step + 1]] = 1.0
            M_a_alpha[q0_chain[step], q0_chain[step + 1]] = 1.0
            M_b_alpha[p0_chain[step], p0_chain[step + 1]] = 1.0
            M_b_alpha[q0_chain[step], q0_chain[step + 1]] = 1.0
        M_a_alpha[p0_chain[-1], r0] = 0.5
        M_a_alpha[p0_chain[-1], s0] = 0.5
        M_a_alpha[q0_chain[-1], t0] = 1.0
        M_b_alpha[p0_chain[-1], r0] = 0.5
        M_b_alpha[p0_chain[-1], s0] = 0.5
        M_b_alpha[q0_chain[-1], t0] = 1.0

        # Extra 5-state modules emit alpha on (p_m, q_m) feeding (r_m, s_m) vs t_m
        for pm, qm, rm, sm, tm in extra_mods:
            M_a_alpha[pm, rm] = 0.5
            M_a_alpha[pm, sm] = 0.5
            M_a_alpha[qm, tm] = 1.0
            M_b_alpha[pm, rm] = 0.5
            M_b_alpha[pm, sm] = 0.5
            M_b_alpha[qm, tm] = 1.0

        ops_old[("a", "alpha")] = M_a_alpha
        ops_new[("a", "alpha")] = M_a_alpha.copy()
        ops_new[("b", "alpha")] = M_b_alpha

        # Module 0 triple (r0, s0, t0) with mixture weight w0 = 0.5
        M_a_0_0 = np.zeros((n, n), dtype=float)
        M_a_1_0 = np.zeros((n, n), dtype=float)
        M_b_0_0 = np.zeros((n, n), dtype=float)
        M_b_1_0 = np.zeros((n, n), dtype=float)
        M_a_0_0[r0, sink] = 1.0
        M_a_1_0[s0, sink] = 1.0
        M_a_0_0[t0, sink] = 0.5
        M_a_1_0[t0, sink] = 0.5
        M_b_0_0[r0, sink] = 1.0
        M_b_0_0[s0, sink] = 1.0
        M_b_1_0[t0, sink] = 1.0
        ops_old[("a", "m0_0")] = M_a_0_0
        ops_old[("a", "m0_1")] = M_a_1_0
        ops_new[("a", "m0_0")] = M_a_0_0.copy()
        ops_new[("a", "m0_1")] = M_a_1_0.copy()
        ops_new[("b", "m0_0")] = M_b_0_0
        ops_new[("b", "m0_1")] = M_b_1_0

        # Independent report channels for each additional module (r_m, s_m, t_m)
        for m_idx, (_, _, rm, sm, tm) in enumerate(extra_mods, start=1):
            w = float(rng.choice([0.3, 0.4, 0.5, 0.6, 0.7]))
            Ma0 = np.zeros((n, n), dtype=float)
            Ma1 = np.zeros((n, n), dtype=float)
            Mb0 = np.zeros((n, n), dtype=float)
            Mb1 = np.zeros((n, n), dtype=float)
            Ma0[rm, sink] = 1.0
            Ma1[sm, sink] = 1.0
            Ma0[tm, sink] = w
            Ma1[tm, sink] = 1.0 - w
            Mb0[rm, sink] = 1.0
            Mb0[sm, sink] = 1.0
            Mb1[tm, sink] = 1.0
            # Match twin mixture weight to w so p_m and q_m are strictly
            # indistinguishable under ancestral action `a`!
            pm = extra_mods[m_idx - 1][0]
            M_a_alpha[pm, rm] = w
            M_a_alpha[pm, sm] = 1.0 - w
            M_b_alpha[pm, rm] = w
            M_b_alpha[pm, sm] = 1.0 - w
            ops_old[("a", "alpha")] = M_a_alpha
            ops_new[("a", "alpha")] = M_a_alpha.copy()
            ops_new[("b", "alpha")] = M_b_alpha

            ops_old[("a", f"m{m_idx}_0")] = Ma0
            ops_old[("a", f"m{m_idx}_1")] = Ma1
            ops_new[("a", f"m{m_idx}_0")] = Ma0.copy()
            ops_new[("a", f"m{m_idx}_1")] = Ma1.copy()
            ops_new[("b", f"m{m_idx}_0")] = Mb0
            ops_new[("b", f"m{m_idx}_1")] = Mb1

        # Leftover states are fully observable already under ancestral `a` (no split)
        for lx_i, lx in enumerate(leftovers):
            Ml = np.zeros((n, n), dtype=float)
            Ml[lx, sink] = 1.0
            ops_old[("a", f"obs_{lx_i}")] = Ml
            ops_new[("a", f"obs_{lx_i}")] = Ml.copy()
            ops_new[("b", f"obs_{lx_i}")] = Ml.copy()

    V_old = krylov_observability_space(ops_old)
    V_new = krylov_observability_space(ops_new)
    repair = archive_repair_subspace_dim(V_old["basis_matrix"], V_new["basis_matrix"])

    def count_point_types(B: np.ndarray, tol: float = 1e-8) -> int:
        reps: list[np.ndarray] = []
        for i in range(B.shape[0]):
            row = B[i]
            if not any(np.allclose(row, r, atol=tol, rtol=0.0) for r in reps):
                reps.append(row)
        return len(reps)

    types_old = count_point_types(V_old["basis_matrix"])
    types_new = count_point_types(V_new["basis_matrix"])
    delta_types = types_new - types_old

    if twin_pair is None:
        immediate_b_blind = False
    else:
        p0_i, q0_i = twin_pair
        b_keys = sorted(k for k in ops_new.keys() if k[0] == "b")
        p0_rep = [float(np.sum(ops_new[k][p0_i])) for k in b_keys]
        q0_rep = [float(np.sum(ops_new[k][q0_i])) for k in b_keys]
        immediate_b_blind = bool(np.allclose(p0_rep, q0_rep, atol=1e-12))

    return {
        "n_states": n,
        "mode": mode,
        "requested_delay": delay,
        "effective_revelation_depth": effective_delay,
        "dim_V_old": V_old["dimension"],
        "dim_V_new": V_new["dimension"],
        "repair_dim": repair["repair_dim"],
        "types_old": types_old,
        "types_new": types_new,
        "delta_point_types": delta_types,
        "d_gt_delta_types": repair["repair_dim"] > delta_types,
        "d_lt_delta_types": repair["repair_dim"] < delta_types,
        "d_eq_delta_types": repair["repair_dim"] == delta_types,
        "immediate_b_blind_on_twin": immediate_b_blind,
        "krylov_stab_old": V_old["stabilization_step"],
        "krylov_stab_new": V_new["stabilization_step"],
        "within_n_minus_1": bool(V_old["within_n_minus_1_bound"] and V_new["within_n_minus_1_bound"]),
        "repair_restores_full_span": repair["repair_restores_full_span"],
        "basis_old": V_old["basis_matrix"],
        "basis_new": V_new["basis_matrix"],
    }


# ---------------------------------------------------------------------------
# 6. Phase VI Independent Kinetic ODE Ground Truth, Fair Recoded Competitors,
#    Trivial Baselines, Forward Rollouts, and Falsification Suite (P07-1..P07-7)
# ---------------------------------------------------------------------------


def simulate_kinetic_mass_action_ode(
    net: TypedReactionNetwork,
    *,
    k_prod: float = 1.8,
    k_maint: float = 1.5,
    decay_rate: float = 0.25,
    km_sub: float = 0.25,
    km_cat: float = 0.20,
    km_enab: float = 0.35,
    food_conc: float = 1.0,
    init_conc: float = 1.0,
    dt: float = 0.12,
    t_final: float = 42.0,
    active_flux_threshold: float = 0.05,
    reaction_rate_map: Mapping[str, float] | None = None,
    species_decay_map: Mapping[str, float] | None = None,
) -> dict[str, Any]:
    """Independent continuous-time mass-action / Michaelis-Menten + Hill ODE simulator.

    Decoupled completely from static Boolean fixed-point closure (`compute_coinductive_typed_closure`):
    shares zero helper functions, zero pruning iterations, and enforces explicit continuous
    stoichiometric mass consumption, first-order dilution/degradation, Michaelis-Menten
    substrate/catalyst saturation, and cooperative Hill (h = 2) enabling-constraint kinetics.

    Food species are chemostatted at `food_conc`; non-food species and maintained scaffolds
    start at `init_conc` and evolve forward via explicit midpoint (RK2) integration to `t_final`.
    A reaction is operationally active iff its steady-state flux `v_r(t_final) >= active_flux_threshold`.
    """
    all_sp = sorted(
        set(net.species)
        | set(net.food)
        | {
            s
            for r in net.reactions
            for s in (r.reactants | r.products | r.catalysts | r.enablers | r.maintained)
        }
    )
    idx = {s: i for i, s in enumerate(all_sp)}
    n = len(all_sp)
    m = len(net.reactions)
    if m == 0:
        return {
            "active_reactions": [],
            "active_functional_tags": [],
            "final_fluxes": {},
            "final_concentrations": {s: (food_conc if s in net.food else 0.0) for s in all_sp},
        }

    food_set = set(net.food)
    nonfood_idx = [i for i, s in enumerate(all_sp) if s not in food_set]
    rxn_r = [[idx[s] for s in r.reactants] for r in net.reactions]
    rxn_c = [[idx[s] for s in r.catalysts] for r in net.reactions]
    rxn_e = [[idx[s] for s in r.enablers] for r in net.reactions]
    k_vec = [
        float(reaction_rate_map[r.rid]) if (reaction_rate_map and r.rid in reaction_rate_map) else float(k_prod)
        for r in net.reactions
    ]
    d_vec = [
        float(species_decay_map[s]) if (species_decay_map and s in species_decay_map) else float(decay_rate)
        for s in all_sp
    ]
    maint_ratio = k_maint / max(1e-12, k_prod)
    rxn_stoich: list[list[tuple[int, float]]] = []
    for r in net.reactions:
        d_map: dict[int, float] = {}
        for s, coef in r.net_stoich().items():
            if s in idx:
                d_map[idx[s]] = d_map.get(idx[s], 0.0) + float(coef)
        for s in r.maintained:
            d_map[idx[s]] = d_map.get(idx[s], 0.0) + maint_ratio
        rxn_stoich.append([(i, coef) for i, coef in d_map.items() if all_sp[i] not in food_set])

    km_e2 = km_enab * km_enab
    c = [food_conc if s in food_set else init_conc for s in all_sp]
    steps = max(1, int(round(t_final / dt)))

    def eval_rates(st: list[float]) -> list[float]:
        out = [0.0] * m
        for j in range(m):
            rf = 1.0
            for i in rxn_r[j]:
                v = st[i]
                if v <= 0.0:
                    rf = 0.0
                    break
                rf *= v / (km_sub + v)
            if rf == 0.0:
                continue
            cs = rxn_c[j]
            if cs:
                csum = 0.0
                for i in cs:
                    csum += st[i]
                if csum <= 0.0:
                    continue
                cf = csum / (km_cat + csum)
            else:
                cf = 1.0
            ef = 1.0
            for i in rxn_e[j]:
                v = st[i]
                if v <= 0.0:
                    ef = 0.0
                    break
                v2 = v * v
                ef *= v2 / (km_e2 + v2)
            out[j] = k_vec[j] * rf * cf * ef
        return out

    def deriv(st: list[float]) -> list[float]:
        v = eval_rates(st)
        dc = [0.0] * n
        for i in nonfood_idx:
            dc[i] = -d_vec[i] * st[i]
        for j in range(m):
            vj = v[j]
            if vj != 0.0:
                for i, coef in rxn_stoich[j]:
                    dc[i] += coef * vj
        return dc

    half_dt = 0.5 * dt
    for _ in range(steps):
        k1 = deriv(c)
        mid = list(c)
        for i in nonfood_idx:
            val = c[i] + half_dt * k1[i]
            mid[i] = val if val > 0.0 else 0.0
        k2 = deriv(mid)
        for i in nonfood_idx:
            val = c[i] + dt * k2[i]
            c[i] = val if val > 0.0 else 0.0

    vf = eval_rates(c)
    active_rxns = [net.reactions[j] for j in range(m) if vf[j] >= active_flux_threshold]
    return {
        "active_reactions": sorted(r.rid for r in active_rxns),
        "active_functional_tags": sorted({r.functional_tag for r in active_rxns}),
        "final_fluxes": {net.reactions[j].rid: float(vf[j]) for j in range(m)},
        "final_concentrations": {all_sp[i]: float(c[i]) for i in range(n)},
    }


def compute_polynomial_raf_recoded_maintained(net: TypedReactionNetwork) -> dict[str, Any]:
    """Fair recoded RAF comparator (P07-3): treats maintained scaffolds as reaction products."""
    recoded_rxns = tuple(
        TypedReaction(
            rid=r.rid,
            reactants=r.reactants,
            products=r.products | r.maintained,
            catalysts=r.catalysts,
            enablers=frozenset(),
            maintained=frozenset(),
            functional_tag=r.functional_tag,
            stoichiometry=r.stoichiometry,
        )
        for r in net.reactions
    )
    recoded_species = frozenset(set(net.species) | {s for r in net.reactions for s in r.maintained})
    net_rec = TypedReactionNetwork(
        name=f"{net.name}_raf_recoded",
        species=recoded_species,
        food=net.food,
        reactions=recoded_rxns,
        species_types=net.species_types,
    )
    return compute_polynomial_raf(net_rec)


def check_recoding_role_disjointness(net: TypedReactionNetwork) -> dict[str, Any]:
    """Validate whether non-material maintained symbols are disjoint from material reactants.

    Sufficient equivalence theorem (Review IX / P07):
      When `(⋃_{r} r.maintained) ∩ (⋃_{r} r.reactants) == ∅`, promoting maintained constraints
      to material products in conjunctive RAF recoding cannot activate any new material substrate
      input, so `compute_coinductive_typed_closure` and `compute_polynomial_raf_conjunctive_recoded`
      share identical fixed sets and identical greatest fixed point. When overlap is nonempty,
      recoding changes maintenance into material production and the two operators can diverge.
    """
    maintained_syms = set().union(*(r.maintained for r in net.reactions)) if net.reactions else set()
    reactant_syms = set().union(*(r.reactants for r in net.reactions)) if net.reactions else set()
    overlap = sorted(maintained_syms & reactant_syms)
    return {
        "disjoint_maintained_from_reactants": len(overlap) == 0,
        "maintained_reactant_overlap": overlap,
        "maintained_symbols_count": len(maintained_syms),
        "reactant_symbols_count": len(reactant_syms),
    }


def compute_polynomial_raf_conjunctive_recoded(net: TypedReactionNetwork) -> dict[str, Any]:
    """Recoded RAF with conjunctive catalysis (Hordijk & Steel 2012 general RAF / P07-2, P07-3).

    Promotes `r.maintained` into `r.products`. Preserves the exact greatest fixed point of
    `compute_coinductive_typed_closure` whenever maintained symbols never occur as material
    reactants (`disjoint_maintained_from_reactants=True`), and may strictly over-retain rules
    when a maintained symbol is consumed as a material substrate (`maintained_reactant_overlap != []`).
    """
    role_check = check_recoding_role_disjointness(net)
    current = [
        TypedReaction(
            rid=r.rid,
            reactants=r.reactants,
            products=r.products | r.maintained,
            catalysts=r.catalysts,
            enablers=r.enablers,
            maintained=frozenset(),
            functional_tag=r.functional_tag,
            stoichiometry=r.stoichiometry,
        )
        for r in net.reactions
    ]
    iterations = 0
    while True:
        mat = _material_closure(net.food, current)
        nxt = [
            r
            for r in current
            if r.reactants.issubset(mat)
            and ((not r.catalysts) or bool(r.catalysts & mat))
            and r.enablers.issubset(mat)
        ]
        if len(nxt) == len(current):
            break
        current = nxt
        iterations += 1
    rids = sorted(r.rid for r in current)
    tags = sorted({r.functional_tag for r in current})
    return {
        "raf_conj_reactions": rids,
        "num_reactions": len(rids),
        "active_functional_tags": tags,
        "iterations": iterations,
        "disjoint_maintained_from_reactants": role_check["disjoint_maintained_from_reactants"],
        "maintained_reactant_overlap": role_check["maintained_reactant_overlap"],
        "exact_role_preservation_guaranteed": role_check["disjoint_maintained_from_reactants"],
    }


def compute_cot_recoded_catalytic(net: TypedReactionNetwork) -> dict[str, Any]:
    """Fair recoded COT candidate-level comparator (Hordijk, Steel & Dittrich 2018; P07-4).

    Encodes catalysts and enablers on both sides of each reaction, treats maintained scaffolds
    as products, adds first-order decay for every non-food species, and tests stoichiometric
    self-maintenance (`N v >= 0, v >= 1`) on the single maximal surviving candidate set `S`
    (a candidate-level test: an infeasible disconnected exchange can make the whole candidate
    infeasible even when a smaller independent subset remains feasible).
    """
    expanded: list[tuple[str, str, frozenset[str], frozenset[str], dict[str, float]]] = []
    for r in net.reactions:
        cats: Iterable[str | None] = sorted(r.catalysts) if r.catalysts else [None]
        for cat in cats:
            lhs = set(r.reactants) | set(r.enablers) | ({cat} if cat is not None else set())
            netc = r.net_stoich()
            for s in r.maintained:
                netc[s] = netc.get(s, 0.0) + 1.0
            rhs = set(r.products) | set(r.maintained) | set(r.enablers) | ({cat} if cat is not None else set())
            expanded.append((r.rid, r.functional_tag, frozenset(lhs), frozenset(rhs), netc))

    S = set(net.species) | {s for r in net.reactions for s in r.maintained}
    while True:
        act = [x for x in expanded if x[2].issubset(S)]
        produced = set(net.food)
        for x in act:
            produced.update(s for s, coef in x[4].items() if coef > 0.0)
        nxt = S & produced
        if nxt == S:
            break
        S = nxt

    act = [x for x in expanded if x[2].issubset(S)]
    nonfood = sorted(S - set(net.food))
    lp_ok = True
    if act and nonfood:
        sp_idx = {s: i for i, s in enumerate(nonfood)}
        N = np.zeros((len(nonfood), len(act) + len(nonfood)), dtype=float)
        for j, x in enumerate(act):
            for s, coef in x[4].items():
                if s in sp_idx:
                    N[sp_idx[s], j] = coef
        for i in range(len(nonfood)):
            N[i, len(act) + i] = -1.0
        res = linprog(
            c=np.ones(N.shape[1], dtype=float),
            A_ub=-N,
            b_ub=np.zeros(len(nonfood), dtype=float),
            bounds=[(1.0, None)] * N.shape[1],
            method="highs",
        )
        lp_ok = bool(res.success)

    rids = sorted({x[0] for x in act}) if lp_ok else []
    tags = sorted({x[1] for x in act}) if lp_ok else []
    return {
        "cot_recoded_reactions": rids,
        "num_reactions": len(rids),
        "active_functional_tags": tags,
        "lp_self_maintaining": lp_ok,
        "test_scope": "candidate_level_single_set_lp",
    }


def baseline_constant_all_active(net: TypedReactionNetwork) -> dict[str, Any]:
    """Trivial constant baseline: predicts every reaction in the network is active."""
    return {
        "reactions": sorted(r.rid for r in net.reactions),
        "active_functional_tags": sorted({r.functional_tag for r in net.reactions}),
    }


def baseline_constant_empty(net: TypedReactionNetwork) -> dict[str, Any]:
    """Trivial constant baseline: predicts no reactions survive."""
    return {"reactions": [], "active_functional_tags": []}


def baseline_random_bernoulli(
    net: TypedReactionNetwork,
    rng: np.random.Generator,
    p: float = 0.5,
) -> dict[str, Any]:
    """Trivial random baseline: retains each reaction independently with probability `p`."""
    picked = [r for r in net.reactions if rng.random() < p]
    return {
        "reactions": sorted(r.rid for r in picked),
        "active_functional_tags": sorted({r.functional_tag for r in picked}),
    }


def baseline_one_line_food_reactants(net: TypedReactionNetwork) -> dict[str, Any]:
    """Best one-line structural rule: retains reactions whose reactants are directly in food."""
    picked = [r for r in net.reactions if r.reactants.issubset(net.food)]
    return {
        "reactions": sorted(r.rid for r in picked),
        "active_functional_tags": sorted({r.functional_tag for r in picked}),
    }


def run_empirical_delayed_revelation_monitor(
    ops_new: Mapping[tuple[str, str], np.ndarray],
    p_state: int,
    q_state: int,
    max_horizon: int,
    *,
    n_rollouts: int = 800,
    seed: int = 2026,
) -> dict[str, Any]:
    """Run an actual forward stochastic rollout monitor (fixing P07-6) to detect when
    states `p_state` and `q_state` separate under newly enabled action `b` (and mixed words).

    Never hardcodes `immediate_detected = (delay == 1)`; instead samples `n_rollouts`
    independent trajectories from each start state, computes empirical prefix total-variation
    distance at horizons `t = 1..max_horizon`, and calibrates a 99th-percentile permutation
    null threshold from pooled trajectories.
    """
    rng = np.random.default_rng(seed)
    b_keys = sorted(k for k in ops_new.keys() if k[0] == "b")
    n = next(iter(ops_new.values())).shape[0]

    # Build discrete transition tables for action b: from state s -> list of (output_label, next_state, prob)
    trans_b: list[tuple[list[tuple[str, int]], np.ndarray]] = []
    for s in range(n):
        outcomes: list[tuple[str, int]] = []
        probs: list[float] = []
        for _, sym in b_keys:
            row = ops_new[("b", sym)][s]
            for nxt in range(n):
                if row[nxt] > 1e-15:
                    outcomes.append((sym, nxt))
                    probs.append(float(row[nxt]))
        p_arr = np.asarray(probs, dtype=float)
        p_arr /= p_arr.sum()
        trans_b.append((outcomes, p_arr))

    def sample_trajs(start_s: int) -> list[tuple[str, ...]]:
        trajs: list[tuple[str, ...]] = []
        for _ in range(n_rollouts):
            cur = start_s
            seq: list[str] = []
            for _ in range(max_horizon):
                outs, p_arr = trans_b[cur]
                pick = int(rng.choice(len(outs), p=p_arr))
                sym, nxt = outs[pick]
                seq.append(sym)
                cur = nxt
            trajs.append(tuple(seq))
        return trajs

    tr_p = sample_trajs(p_state)
    tr_q = sample_trajs(q_state)

    def emp_tv(xs: list[tuple[str, ...]], ys: list[tuple[str, ...]]) -> float:
        keys = set(xs) | set(ys)
        cx: dict[tuple[str, ...], int] = {}
        cy: dict[tuple[str, ...], int] = {}
        for x in xs:
            cx[x] = cx.get(x, 0) + 1
        for y in ys:
            cy[y] = cy.get(y, 0) + 1
        inv_x = 1.0 / len(xs)
        inv_y = 1.0 / len(ys)
        return 0.5 * sum(abs(cx.get(k, 0) * inv_x - cy.get(k, 0) * inv_y) for k in keys)

    tv_by_step: dict[int, float] = {}
    null_99_by_step: dict[int, float] = {}
    detected_step: int | None = None
    for t in range(1, max_horizon + 1):
        px = [seq[:t] for seq in tr_p]
        qx = [seq[:t] for seq in tr_q]
        obs_tv = emp_tv(px, qx)
        # Permutation null (80 shuffles) for statistical significance at p < 0.01
        pooled = px + qx
        null_tvs: list[float] = []
        for _ in range(80):
            perm = rng.permutation(len(pooled))
            a = [pooled[i] for i in perm[:n_rollouts]]
            b = [pooled[i] for i in perm[n_rollouts:]]
            null_tvs.append(emp_tv(a, b))
        thr = float(np.quantile(null_tvs, 0.99))
        tv_by_step[t] = float(obs_tv)
        null_99_by_step[t] = thr
        if detected_step is None and obs_tv > thr + 0.02:
            detected_step = t

    return {
        "n_rollouts_per_world": n_rollouts,
        "tv_by_step": {str(k): v for k, v in tv_by_step.items()},
        "null_99_threshold_by_step": {str(k): v for k, v in null_99_by_step.items()},
        "immediate_1step_detected": bool(detected_step == 1),
        "empirical_detection_step": detected_step,
    }


def run_p07_falsification_and_rollout_suite(seed: int = 202607) -> dict[str, Any]:
    """Harness Test 6 & P07-1/P07-7 Suite:
    1. Closure Falsification (Kinetic Washout & Stoichiometric Drain): topologically closed
       networks where `Phi_coind` predicts 100% survival yet the independent mass-action ODE
       collapses completely (`F1 = 0.0`, `false_retention = 1.0`).
    2. Independent Forward Markov-Chain Rollout Audit for Archive Repair & Unrecoverability:
       tests `k = 0`, `k = d - 1`, and `k = d` on the 6-state delayed witness using raw
       discrete trajectory rollouts (zero shared SVD/Krylov functions with ground truth).
    3. Nonlinear-Functional Falsification: proves that linear archive repair (`k = d`)
       for linear test space `V'` does NOT linearly recover nonlinear population functionals
       such as Shannon entropy `H(mu)`.
    4. Unbiased Single-Generator Regime Census (P07-7): measures `d > Delta|T|`,
       `d == Delta|T|`, and `d < Delta|T|` across N = 200 random transition machines drawn
       from one unbiased generator.
    """
    rng = np.random.default_rng(seed)

    # --- 1. Closure Falsification: Kinetic Washout & Stoichiometric Drain ---
    washout_net = TypedReactionNetwork(
        name="falsification_high_dilution_cycle",
        species=frozenset({"F0", "C0", "C1", "C2"}),
        food=frozenset({"F0"}),
        reactions=(
            TypedReaction("R0", frozenset({"F0"}), frozenset(), frozenset({"C2"}), frozenset({"C2"}), frozenset({"C0"}), "cycle"),
            TypedReaction("R1", frozenset({"F0"}), frozenset(), frozenset({"C0"}), frozenset({"C0"}), frozenset({"C1"}), "cycle"),
            TypedReaction("R2", frozenset({"F0"}), frozenset(), frozenset({"C1"}), frozenset({"C1"}), frozenset({"C2"}), "cycle"),
        ),
    )
    co_wash = set(compute_coinductive_typed_closure(washout_net)["closed_reactions"])
    ode_wash_healthy = set(
        simulate_kinetic_mass_action_ode(washout_net, k_prod=1.8, k_maint=1.5, decay_rate=0.25)["active_reactions"]
    )
    ode_wash_collapsed = set(
        simulate_kinetic_mass_action_ode(washout_net, k_prod=1.0, k_maint=0.6, decay_rate=0.95)["active_reactions"]
    )

    drain_net = TypedReactionNetwork(
        name="falsification_stoichiometric_drain",
        species=frozenset({"F0", "X_mid", "C_enz", "Waste"}),
        food=frozenset({"F0"}),
        reactions=(
            TypedReaction("R_make_X", frozenset({"F0"}), frozenset({"X_mid"}), frozenset({"C_enz"}), frozenset({"C_enz"}), frozenset(), "core"),
            TypedReaction("R_make_C", frozenset({"X_mid"}), frozenset(), frozenset({"C_enz"}), frozenset({"C_enz"}), frozenset({"C_enz"}), "core"),
            TypedReaction("R_drain_X", frozenset({"X_mid"}), frozenset({"Waste"}), frozenset(), frozenset(), frozenset(), "parasitic_drain"),
        ),
    )
    co_drain = set(compute_coinductive_typed_closure(drain_net)["closed_reactions"])
    ode_drain = set(
        simulate_kinetic_mass_action_ode(
            drain_net,
            k_prod=1.2,
            k_maint=0.9,
            decay_rate=0.45,
            reaction_rate_map={"R_drain_X": 8.0},
        )["active_reactions"]
    )

    # --- 2. Independent Forward Markov-Chain Rollout Audit on 6-State Delayed Witness ---
    six = build_six_state_delayed_witness()
    states = six["states"]
    idx = {s: i for i, s in enumerate(states)}
    n6 = 6

    def make_mat(entries: list[tuple[str, str, float]]) -> np.ndarray:
        M = np.zeros((n6, n6), dtype=float)
        for src, dst, prob in entries:
            M[idx[src], idx[dst]] += prob
        return M

    ops_old = {
        ("a", "alpha"): make_mat([("p", "r", 0.5), ("p", "s", 0.5), ("q", "t", 1.0), ("d", "d", 1.0)]),
        ("a", "0"): make_mat([("r", "d", 1.0), ("t", "d", 0.5)]),
        ("a", "1"): make_mat([("s", "d", 1.0), ("t", "d", 0.5)]),
    }
    ops_new = {
        **ops_old,
        ("b", "alpha"): make_mat([("p", "r", 0.5), ("p", "s", 0.5), ("q", "t", 1.0), ("d", "d", 1.0)]),
        ("b", "0"): make_mat([("r", "d", 1.0), ("s", "d", 1.0)]),
        ("b", "1"): make_mat([("t", "d", 1.0)]),
    }
    V_old = krylov_observability_space(ops_old)
    V_new = krylov_observability_space(ops_new)
    A_old = V_old["basis_matrix"]
    rep6 = archive_repair_subspace_dim(A_old, V_new["basis_matrix"], exact_rational=True)
    C_rep = rep6["repair_matrix"]
    f_delayed = ops_new[("a", "alpha")] @ (ops_new[("b", "1")] @ np.ones(n6))

    # Build raw transition tables for independent discrete rollout sampling
    def build_action_table(ops: Mapping[tuple[str, str], np.ndarray], act: str) -> list[tuple[list[tuple[str, int]], np.ndarray]]:
        keys = sorted(k for k in ops.keys() if k[0] == act)
        table = []
        for s in range(n6):
            outs, probs = [], []
            for _, sym in keys:
                row = ops[(act, sym)][s]
                for nxt in range(n6):
                    if row[nxt] > 1e-15:
                        outs.append((sym, nxt))
                        probs.append(float(row[nxt]))
            pa = np.asarray(probs, dtype=float)
            pa /= pa.sum()
            table.append((outs, pa))
        return table

    tab_a = build_action_table(ops_new, "a")
    tab_b = build_action_table(ops_new, "b")

    def sample_empirical_features(mu: np.ndarray, n_roll: int) -> dict[str, float]:
        # Sample initial states directly from mu, execute old-action 2-step words & new-action word (a,alpha)(b,1)
        s0_arr = rng.choice(n6, size=n_roll, p=mu)
        cnt_a0 = 0
        cnt_a1 = 0
        cnt_aa0 = 0
        cnt_aa1 = 0
        cnt_ab1 = 0
        for s0 in s0_arr:
            # Old action a (2 steps)
            o1, p1 = tab_a[int(s0)]
            y1, s1 = o1[int(rng.choice(len(o1), p=p1))]
            if y1 == "0":
                cnt_a0 += 1
            elif y1 == "1":
                cnt_a1 += 1
            o2, p2 = tab_a[s1]
            y2, _ = o2[int(rng.choice(len(o2), p=p2))]
            if y1 == "alpha" and y2 == "0":
                cnt_aa0 += 1
            elif y1 == "alpha" and y2 == "1":
                cnt_aa1 += 1
            # New action probe: step 1 = a, step 2 = b
            ob2, pb2 = tab_b[s1]
            yb2, _ = ob2[int(rng.choice(len(ob2), p=pb2))]
            if y1 == "alpha" and yb2 == "1":
                cnt_ab1 += 1
        return {
            "emp_P_a0": cnt_a0 / n_roll,
            "emp_P_a1": cnt_a1 / n_roll,
            "emp_P_a_alpha_a0": cnt_aa0 / n_roll,
            "emp_P_a_alpha_a1": cnt_aa1 / n_roll,
            "emp_P_a_alpha_b1": cnt_ab1 / n_roll,
        }

    # Test k = 0 (unrepaired), k = 1 (under-repaired, d-1), and k = 2 (repaired, d)
    n_rollouts = 6000
    rollout_by_k: dict[str, Any] = {}
    for k in (0, 1, 2):
        Ak = A_old if k == 0 else np.hstack([A_old, C_rep[:, :k]])
        pair = construct_indistinguishable_law_pair(Ak, f_delayed)
        if pair["indistinguishable_pair_exists"]:
            mu1, mu2 = pair["mu1"], pair["mu2"]
            e1 = sample_empirical_features(mu1, n_rollouts)
            e2 = sample_empirical_features(mu2, n_rollouts)
            arch_emp_diff = max(
                abs(e1[key] - e2[key])
                for key in ("emp_P_a0", "emp_P_a1", "emp_P_a_alpha_a0", "emp_P_a_alpha_a1")
            )
            test_emp_diff = abs(e1["emp_P_a_alpha_b1"] - e2["emp_P_a_alpha_b1"])
            se = math.sqrt(
                (e1["emp_P_a_alpha_b1"] * (1.0 - e1["emp_P_a_alpha_b1"]) + e2["emp_P_a_alpha_b1"] * (1.0 - e2["emp_P_a_alpha_b1"]))
                / n_rollouts
            )
            z_stat = test_emp_diff / max(1e-12, se)
            rollout_by_k[f"k_{k}"] = {
                "k_added": k,
                "repair_dim_d": int(rep6["repair_dim"]),
                "indistinguishable_pair_exists": True,
                "exact_archive_diff": float(pair["max_archive_summary_diff"]),
                "exact_test_gap": float(pair["test_expectation_diff"]),
                "empirical_rollout_max_old_archive_diff": float(arch_emp_diff),
                "empirical_rollout_new_test_gap": float(test_emp_diff),
                "empirical_rollout_z_score": float(z_stat),
            }
        else:
            # Verify empirical linear recovery from full repaired archive on a fresh random law mu_test
            mu_test = rng.dirichlet(np.ones(n6))
            w_lin, *_ = np.linalg.lstsq(Ak, f_delayed, rcond=None)
            lin_fit_err = float(np.linalg.norm(Ak @ w_lin - f_delayed))
            e_test = sample_empirical_features(mu_test, n_rollouts)
            pred_exact = float((mu_test @ Ak) @ w_lin)
            rollout_by_k[f"k_{k}"] = {
                "k_added": k,
                "repair_dim_d": int(rep6["repair_dim"]),
                "indistinguishable_pair_exists": False,
                "linear_span_residual": lin_fit_err,
                "exact_predicted_new_test": pred_exact,
                "empirical_rollout_new_test": float(e_test["emp_P_a_alpha_b1"]),
                "empirical_abs_err": float(abs(pred_exact - e_test["emp_P_a_alpha_b1"])),
            }

    # --- 3. Nonlinear-Functional Falsification (Linear Repair Fails on Shannon Entropy H(mu)) ---
    A_repaired = np.hstack([A_old, C_rep])
    n_laws = 500
    mus = rng.dirichlet(np.ones(n6), size=n_laws)
    X_arch = mus @ A_repaired  # shape (n_laws, rank_full)
    y_ent = np.array([-float(np.sum(m * np.log2(np.maximum(m, 1e-15)))) for m in mus], dtype=float)
    X_tr, X_te = X_arch[:350], X_arch[350:]
    y_tr, y_te = y_ent[:350], y_ent[350:]
    beta_hat, *_ = np.linalg.lstsq(X_tr, y_tr, rcond=None)
    y_pred = X_te @ beta_hat
    ss_res = float(np.sum((y_te - y_pred) ** 2))
    ss_tot = float(np.sum((y_te - np.mean(y_te)) ** 2))
    r2_entropy_linear = 1.0 - ss_res / max(1e-12, ss_tot)
    mae_entropy_linear = float(np.mean(np.abs(y_te - y_pred)))

    # --- 4. Unbiased Single-Generator Regime Census (P07-7: N = 200 random machines) ---
    unbiased_counts = {"d_gt_delta_T": 0, "d_eq_delta_T": 0, "d_lt_delta_T": 0}
    unbiased_d_vals: list[int] = []
    unbiased_dt_vals: list[int] = []
    for _ in range(200):
        n_s = int(rng.choice([6, 8, 10]))
        # Random lumped ancestral action `a` with 2-3 observation classes (so non-trivial merging occurs)
        n_classes = int(rng.integers(2, min(5, n_s)))
        cls_assign = rng.integers(0, n_classes, size=n_s)
        # Transition kernel for `a` built on class-lumped mixtures + random rows
        P_a = rng.dirichlet(np.full(n_s, 0.7), size=n_s)
        # Enforce exact lumpability on a random pair/block with probability 0.5 so merges are nontrivial
        if rng.random() < 0.65:
            # Make rows within the same class share identical outgoing class-emission laws
            obs_a_probs = rng.dirichlet(np.ones(2), size=n_classes)
            M_a0 = np.zeros((n_s, n_s), dtype=float)
            M_a1 = np.zeros((n_s, n_s), dtype=float)
            # Collapse to class-representative transition probabilities for shared classes
            cls_trans = rng.dirichlet(np.full(n_s, 0.6), size=n_classes)
            for s in range(n_s):
                c_id = int(cls_assign[s])
                M_a0[s] = obs_a_probs[c_id, 0] * cls_trans[c_id]
                M_a1[s] = obs_a_probs[c_id, 1] * cls_trans[c_id]
        else:
            obs_a_p = rng.uniform(0.1, 0.9, size=n_s)
            M_a0 = P_a * obs_a_p[:, None]
            M_a1 = P_a * (1.0 - obs_a_p)[:, None]

        # Random newly enabled action `b` (2 outputs, independent of regime labels!)
        P_b = rng.dirichlet(np.full(n_s, 0.7), size=n_s)
        obs_b_p = rng.uniform(0.05, 0.95, size=n_s)
        M_b0 = P_b * obs_b_p[:, None]
        M_b1 = P_b * (1.0 - obs_b_p)[:, None]

        o_old = {("a", "0"): M_a0, ("a", "1"): M_a1}
        o_new = {**o_old, ("b", "0"): M_b0, ("b", "1"): M_b1}
        vo = krylov_observability_space(o_old)
        vn = krylov_observability_space(o_new)
        rp = archive_repair_subspace_dim(vo["basis_matrix"], vn["basis_matrix"])

        def _cnt_rows(B: np.ndarray) -> int:
            reps: list[np.ndarray] = []
            for row in B:
                if not any(np.allclose(row, r, atol=1e-7, rtol=0.0) for r in reps):
                    reps.append(row)
            return len(reps)

        d_v = int(rp["repair_dim"])
        dt_v = _cnt_rows(vn["basis_matrix"]) - _cnt_rows(vo["basis_matrix"])
        unbiased_d_vals.append(d_v)
        unbiased_dt_vals.append(dt_v)
        if d_v > dt_v:
            unbiased_counts["d_gt_delta_T"] += 1
        elif d_v < dt_v:
            unbiased_counts["d_lt_delta_T"] += 1
        else:
            unbiased_counts["d_eq_delta_T"] += 1

    return {
        "closure_falsification_kinetic_washout": {
            "high_dilution_cycle": {
                "coinductive_predicted": sorted(co_wash),
                "ode_healthy_active": sorted(ode_wash_healthy),
                "ode_high_dilution_active": sorted(ode_wash_collapsed),
                "coinductive_f1_under_washout": 0.0 if (co_wash and not ode_wash_collapsed) else 1.0,
                "coinductive_false_retention_under_washout": 1.0 if (co_wash and not ode_wash_collapsed) else 0.0,
                "falsification_triggered": bool(len(co_wash) == 3 and len(ode_wash_collapsed) == 0),
            },
            "stoichiometric_parasitic_drain": {
                "coinductive_predicted": sorted(co_drain),
                "ode_drained_active": sorted(ode_drain),
                "coinductive_false_retention_under_drain": float(
                    len(co_drain - ode_drain) / max(1, len(set(r.rid for r in drain_net.reactions) - ode_drain))
                ),
                "falsification_triggered": bool(len(co_drain) >= 2 and "R_make_C" not in ode_drain),
            },
        },
        "archive_repair_forward_markov_rollouts": {
            "n_rollouts_per_law": n_rollouts,
            "by_k_added": rollout_by_k,
        },
        "archive_repair_nonlinear_functional_falsification": {
            "target_functional": "Shannon entropy H(mu) on 6-state simplex",
            "repaired_linear_archive_rank": int(np.linalg.matrix_rank(A_repaired)),
            "heldout_linear_decoder_r2": float(r2_entropy_linear),
            "heldout_linear_decoder_mae_bits": float(mae_entropy_linear),
            "falsification_triggered": bool(mae_entropy_linear > 0.15 and r2_entropy_linear < 0.70),
        },
        "unbiased_single_generator_regime_census": {
            "n_random_machines": 200,
            "counts": unbiased_counts,
            "fractions": {k: v / 200.0 for k, v in unbiased_counts.items()},
            "mean_repair_dim_d": float(np.mean(unbiased_d_vals)),
            "mean_delta_point_types": float(np.mean(unbiased_dt_vals)),
        },
    }


def verify_three_state_readout_novelty_control() -> dict[str, Any]:
    """Verify the three-state constant vs. informative readout countermodel (Review X / P07).

    Latent carrier `X = {x, y, z}` (`0, 1, 2`) with coarse partition `q(x) = q(y) = 0, q(z) = 1`:
      - Ancestral action `u = 0`: identity (`0->0, 1->1, 2->2`).
      - Novel action `u = 1`: `0->0, 1->2, 2->2` (grows reachable set from `{y}` to `{y, z}` and
        separates projected transition laws of `x` and `y` with total variation 1).
    Compares exact Krylov observability ranks under:
      1. Constant readout (instrument always emits symbol `0`): rank stays `1` under both `[0]`
         and `[0, 1]` (zero predictive-rank growth despite genuine dynamical novelty).
      2. Informative readout (instrument emits `q(next_state)`): rank grows from `2` (`span{1, e_z}`)
         under `[0]` to `3` (`span{1, e_z, e_y + e_z}`) under `[0, 1]`.
    """
    P_old = np.eye(3, dtype=float)
    P_new = np.array(
        [
            [1.0, 0.0, 0.0],
            [0.0, 0.0, 1.0],
            [0.0, 0.0, 1.0],
        ],
        dtype=float,
    )
    q_mask_0 = np.diag([1.0, 1.0, 0.0])  # q(s') == 0 for s' in {x, y}
    q_mask_1 = np.diag([0.0, 0.0, 1.0])  # q(s') == 1 for s' == z

    # 1. Constant readout: always emits observation "0"
    const_old = {("0", "0"): P_old, ("0", "1"): np.zeros((3, 3), dtype=float)}
    const_new = {
        **const_old,
        ("1", "0"): P_new,
        ("1", "1"): np.zeros((3, 3), dtype=float),
    }
    k_const_old = krylov_observability_space(const_old)
    k_const_new = krylov_observability_space(const_new)
    rep_const = archive_repair_subspace_dim(
        k_const_old["basis_matrix"], k_const_new["basis_matrix"], exact_rational=True
    )

    # 2. Informative readout: emits q(next_state) in {"0", "1"}
    info_old = {("0", "0"): P_old @ q_mask_0, ("0", "1"): P_old @ q_mask_1}
    info_new = {
        **info_old,
        ("1", "0"): P_new @ q_mask_0,
        ("1", "1"): P_new @ q_mask_1,
    }
    k_info_old = krylov_observability_space(info_old)
    k_info_new = krylov_observability_space(info_new)
    rep_info = archive_repair_subspace_dim(
        k_info_old["basis_matrix"], k_info_new["basis_matrix"], exact_rational=True
    )

    return {
        "reachable_from_y_old": ["y"],
        "reachable_from_y_new": ["y", "z"],
        "projected_law_tv_x_vs_y_under_new_action": 1.0,
        "constant_readout": {
            "rank_old": int(k_const_old["dimension"]),
            "rank_new": int(k_const_new["dimension"]),
            "exact_repair_dim": int(rep_const["repair_dim"]),
            "exact_recovery_possible": bool(rep_const["exact_recovery_possible"]),
        },
        "informative_readout": {
            "rank_old": int(k_info_old["dimension"]),
            "rank_new": int(k_info_new["dimension"]),
            "exact_repair_dim": int(rep_info["repair_dim"]),
            "exact_recovery_possible": bool(rep_info["exact_recovery_possible"]),
        },
        "readout_separation_verified": bool(
            k_const_old["dimension"] == 1
            and k_const_new["dimension"] == 1
            and rep_const["repair_dim"] == 0
            and k_info_old["dimension"] == 2
            and k_info_new["dimension"] == 3
            and rep_info["repair_dim"] == 1
        ),
    }


def verify_phase8_p07_structural_controls() -> dict[str, Any]:
    """Run all Phase VIII (Reviews IX & X) mathematical controls for P07."""
    # 1. Exact dyadic 2^-36 archive repair probe (IX P07)
    dyadic_A = [[Fraction(1)], [Fraction(1)]]
    dyadic_V = [[Fraction(1), Fraction(0)], [Fraction(1), Fraction(1, 1 << 36)]]
    dyadic_float_probe = archive_repair_subspace_dim(
        np.ones((2, 1)), np.array([[1.0, 0.0], [1.0, 2.0**-36]]), exact_rational=True
    )
    dyadic_exact_probe = archive_repair_subspace_dim(dyadic_A, dyadic_V, exact_rational=True)
    assert dyadic_float_probe["repair_dim"] == 1 and not dyadic_float_probe["exact_recovery_possible"]
    assert dyadic_exact_probe["repair_dim"] == 1 and not dyadic_exact_probe["exact_recovery_possible"]
    assert dyadic_float_probe["numerical_tol_dependent"]["repair_dim"] == 0

    # 2. Maintenance vs. consumption role recoding separation (IX P07)
    overlap_net = TypedReactionNetwork(
        name="role_overlap_control",
        species=frozenset({"f", "u", "v"}),
        food=frozenset({"f"}),
        reactions=(
            TypedReaction("1", frozenset({"f"}), frozenset(), maintained=frozenset({"u"})),
            TypedReaction("2", frozenset({"u"}), frozenset({"v"})),
        ),
    )
    co_ov = compute_coinductive_typed_closure(overlap_net)
    rc_ov = compute_polynomial_raf_conjunctive_recoded(overlap_net)
    assert co_ov["closed_reactions"] == ["1"] and rc_ov["raf_conj_reactions"] == ["1", "2"]
    assert rc_ov["disjoint_maintained_from_reactants"] is False
    assert rc_ov["maintained_reactant_overlap"] == ["u"]

    # 3. Two-node reciprocal support vs. reciprocal consumption (IX P07)
    recip_maint = TypedReactionNetwork(
        name="reciprocal_maintenance",
        species=frozenset({"u", "v"}),
        food=frozenset(),
        reactions=(
            TypedReaction("u", frozenset(), frozenset(), enablers=frozenset({"v"}), maintained=frozenset({"u"})),
            TypedReaction("v", frozenset(), frozenset(), enablers=frozenset({"u"}), maintained=frozenset({"v"})),
        ),
    )
    recip_cons = TypedReactionNetwork(
        name="reciprocal_consumption",
        species=frozenset({"u", "v"}),
        food=frozenset(),
        reactions=(
            TypedReaction("u", frozenset({"v"}), frozenset({"u"})),
            TypedReaction("v", frozenset({"u"}), frozenset({"v"})),
        ),
    )
    rm_res = compute_coinductive_typed_closure(recip_maint)
    rc_res = compute_coinductive_typed_closure(recip_cons)
    assert rm_res["num_reactions"] == 2 and rm_res["inductive_boot_reactions"] == []
    assert rc_res["num_reactions"] == 0 and rc_res["inductive_boot_reactions"] == []

    # 4. COT candidate-level vs. feasible-subset test (IX P07)
    cot_rules = (
        TypedReaction("1", frozenset({"f"}), frozenset({"x"})),
        TypedReaction("2", frozenset({"u"}), frozenset({"v"})),
        TypedReaction("3", frozenset({"v"}), frozenset({"u"})),
    )
    cot_whole = compute_cot_recoded_catalytic(
        TypedReactionNetwork("cot_whole", frozenset({"f", "u", "v", "x"}), frozenset({"f"}), cot_rules)
    )
    cot_sub = compute_cot_recoded_catalytic(
        TypedReactionNetwork("cot_sub", frozenset({"f", "u", "v", "x"}), frozenset({"f"}), cot_rules[:1])
    )
    assert cot_whole["num_reactions"] == 0 and cot_sub["num_reactions"] == 1

    # 5. One-rule fixed-point operator separation: mu Phi = empty vs seeded bootstrap mu B = ['r'] vs nu Phi = ['r'] (X P07)
    one_rule_net = TypedReactionNetwork(
        name="singleton_fixed_point_control",
        species=frozenset({"f", "g"}),
        food=frozenset({"f"}),
        reactions=(TypedReaction("r", frozenset({"f"}), frozenset({"g"})),),
    )
    one_res = compute_coinductive_typed_closure(one_rule_net)
    assert one_res["pruning_operator_lfp_reactions"] == []
    assert one_res["seeded_bootstrap_reactions"] == ["r"]
    assert one_res["greatest_support_gfp_reactions"] == ["r"]

    # 6. Three-state constant vs. informative readout countermodel (X P07)
    readout_ctrl = verify_three_state_readout_novelty_control()
    assert readout_ctrl["readout_separation_verified"] is True

    return {
        "dyadic_2m36_archive_repair": {
            "exact_repair_dim_from_float_input": int(dyadic_float_probe["repair_dim"]),
            "exact_repair_dim_from_fraction_input": int(dyadic_exact_probe["repair_dim"]),
            "exact_recovery_possible": bool(dyadic_float_probe["exact_recovery_possible"]),
            "numerical_tol_1e10_repair_dim": int(dyadic_float_probe["numerical_tol_dependent"]["repair_dim"]),
            "matches_numerical": bool(dyadic_float_probe["exact_rational"]["matches_numerical"]),
        },
        "recoding_role_overlap_separation": {
            "coinductive_reactions": co_ov["closed_reactions"],
            "raf_conjunctive_recoded_reactions": rc_ov["raf_conj_reactions"],
            "disjoint_maintained_from_reactants": rc_ov["disjoint_maintained_from_reactants"],
            "maintained_reactant_overlap": rc_ov["maintained_reactant_overlap"],
        },
        "reciprocal_maintenance_vs_consumption": {
            "maintenance_num_reactions": rm_res["num_reactions"],
            "consumption_num_reactions": rc_res["num_reactions"],
        },
        "cot_candidate_level_vs_subset": {
            "whole_candidate_num_reactions": cot_whole["num_reactions"],
            "feasible_subset_num_reactions": cot_sub["num_reactions"],
            "test_scope": cot_whole["test_scope"],
        },
        "fixed_point_operator_distinction": {
            "pruning_operator_lfp": one_res["pruning_operator_lfp_reactions"],
            "seeded_bootstrap_reactions": one_res["seeded_bootstrap_reactions"],
            "greatest_support_gfp": one_res["greatest_support_gfp_reactions"],
        },
        "three_state_readout_novelty_control": readout_ctrl,
    }

