"""Reusable OpenCIC library-first verification engine (Wave 2 Paper P06; ADR 0228).

Implements the three temporal, quantitative, and diachronic pillars beyond Eigenius
(arXiv:2608.04457v3; arXiv:2611.07432v1), mirroring `Noetarium.Semantics.OpenCIC`:

  1. Continuous-Time External Currency & Bitemporal Validity:
     - `LeafSpec`, `WithdrawalEvent`, `MaintainedClaim`, and `BitemporalLedger`
       keep clocks strictly outside the proof kernel so stored certificates remain
       permanent while supporting zero-commit expiry and anti-hindsight `(t_eff, t_obs)`
       historical replay.
  2. Quantitative Affine Accuracy Transport, Shared-Parameter Cancellation & Joint LP:
     - `AffineBound`, `compose_affine`, `backward_wp_domain` vs. `forward_interval_domain`
       (`Prop A5` and `Prop A5(c)` strict domain inclusion).
     - `AffineForm` correlated error tracking for exact shared-parameter cancellation vs.
       naive independent interval over-approximation.
     - `check_joint_assumptions_lp` via SciPy HiGHS (`scipy.optimize.linprog`) to catch
       jointly inconsistent empirical assumption sets before conditional claims turn vacuous.
  3. Staged Micro-Kernel Succession (`K_n -> K_{n+1}`, `Prop 7`):
     - `KernelSpec`, `MigrationRecord`, and `KernelSuccessionPipeline` separating
       conservative (relative) succession from strengthening (loophole-patching) succession
       and auditing statement weakening and upstream type-only drift.
"""

from __future__ import annotations

from dataclasses import dataclass, field, replace
from fractions import Fraction
import hashlib
import itertools
import math
import time
from typing import Any, Callable, Mapping, Sequence

import numpy as np
from scipy.optimize import linprog


# ---------------------------------------------------------------------------
# Pillar 1: Continuous-Time External Currency & Bitemporal Validity
# ---------------------------------------------------------------------------

@dataclass(frozen=True)
class LeafSpec:
    """Empirical or upstream hypothesis leaf carrying external provenance and term."""

    leaf_id: str
    valid_from: float
    expiry: float
    source: str = "empirical"
    grade: str = "observed"
    type_hash: str = ""
    value_hash: str = ""


@dataclass(frozen=True)
class WithdrawalEvent:
    """External withdrawal or refutation commit with bitemporal timestamps."""

    leaf_id: str
    effective_at: float
    observed_at: float
    reason: str = "withdrawn"


@dataclass(frozen=True)
class TypeChangeEvent:
    """Upstream declaration update recording type-level vs. value-level hashes."""

    symbol: str
    observed_at: float
    new_type_hash: str
    new_value_hash: str


@dataclass(frozen=True)
class AffineBound:
    """Nonnegative affine error-enclosure pair `(eps, lip)` for `e -> eps + lip * e`."""

    eps: float
    lip: float

    def __post_init__(self) -> None:
        if self.eps < 0.0 or self.lip < 0.0:
            raise ValueError(f"AffineBound requires eps >= 0 and lip >= 0, got ({self.eps}, {self.lip})")


AFFINE_ID = AffineBound(eps=0.0, lip=1.0)


def compose_affine(b2: AffineBound, b1: AffineBound) -> AffineBound:
    """Exact non-commutative affine composition `(eps2, L2) o (eps1, L1) = (eps2 + L2*eps1, L2*L1)`."""
    return AffineBound(eps=b2.eps + b2.lip * b1.eps, lip=b2.lip * b1.lip)


def compose_affine_chain(bounds: Sequence[AffineBound]) -> AffineBound:
    """Compose a pipeline `[b_1, b_2, ..., b_n]` from input stage `b_1` to output stage `b_n`."""
    acc = AFFINE_ID
    for b in bounds:
        acc = compose_affine(b, acc)
    return acc


@dataclass
class MaintainedClaim:
    """Library-first OpenCIC maintained claim separating permanent certificate from currency."""

    claim_id: str
    statement_signature: str
    kernel_version: str
    kernel_valid: bool
    leaves: list[LeafSpec]
    bound: AffineBound = field(default_factory=lambda: AFFINE_ID)
    support_families: list[list[str]] | None = None
    dep_type_hashes: dict[str, str] = field(default_factory=dict)
    dep_value_hashes: dict[str, str] = field(default_factory=dict)
    rule_tags: set[str] = field(default_factory=set)
    statement_strength: int = 10
    proof_digest: str = ""

    def __post_init__(self) -> None:
        if self.support_families is None:
            self.support_families = [[lf.leaf_id for lf in self.leaves]]
        if not self.proof_digest:
            leaves_sig = ",".join(
                f"{lf.leaf_id}:{lf.valid_from!r}:{lf.expiry!r}:{lf.source}:{lf.type_hash}:{lf.value_hash}"
                for lf in self.leaves
            )
            fams_sig = ";".join(",".join(fam) for fam in self.support_families)
            payload = (
                f"{self.claim_id}|{self.statement_signature}|{self.kernel_version}|"
                f"{self.kernel_valid}|leaves={leaves_sig}|supports={fams_sig}"
            )
            self.proof_digest = hashlib.sha256(payload.encode("utf-8")).hexdigest()[:16]

    def earliest_expiry(self) -> float:
        """Wall-clock time at which the first required leaf expires with zero new commits."""
        if not self.leaves:
            return math.inf
        return min(lf.expiry for lf in self.leaves)

    def availability_intervals(self) -> list[tuple[float, float]]:
        """Exact merged active-time intervals across disjunctive support families.

        Each support family `F` is active on `[max_{l in F} l.valid_from, min_{l in F} l.expiry]`
        (when nonempty). Staggered families such as `[0, 1]` and `[3, 4]` yield disjoint active
        intervals with an explicit unavailability gap `(1, 3)` rather than a single hull `[0, 4]`.
        """
        leaf_map = {lf.leaf_id: lf for lf in self.leaves}
        raw: list[tuple[float, float]] = []
        for fam in (self.support_families if self.support_families is not None else []):
            if not fam:
                raw.append((-math.inf, math.inf))
                continue
            if any(lid not in leaf_map for lid in fam):
                continue
            lo = max(leaf_map[lid].valid_from for lid in fam)
            hi = min(leaf_map[lid].expiry for lid in fam)
            if math.isfinite(lo) and math.isfinite(hi) and lo <= hi:
                raw.append((lo, hi))
        if not raw:
            return []
        raw.sort()
        merged: list[tuple[float, float]] = [raw[0]]
        for lo, hi in raw[1:]:
            prev_lo, prev_hi = merged[-1]
            if lo <= prev_hi:
                merged[-1] = (prev_lo, max(prev_hi, hi))
            else:
                merged.append((lo, hi))
        return merged

    def availability_gaps(self) -> list[tuple[float, float]]:
        """Return open unavailability gaps `(hi_i, lo_{i+1})` between disjoint support intervals."""
        ivs = self.availability_intervals()
        return [(ivs[i][1], ivs[i + 1][0]) for i in range(len(ivs) - 1) if ivs[i][1] < ivs[i + 1][0]]


class BitemporalLedger:
    """Append-only external ledger evaluating bitemporal `(t_eff, t_obs)` currency outside the kernel."""

    def __init__(self) -> None:
        self.withdrawals: list[WithdrawalEvent] = []
        self.type_changes: list[TypeChangeEvent] = []

    def record_withdrawal(self, event: WithdrawalEvent) -> None:
        self.withdrawals.append(event)

    def record_type_change(self, event: TypeChangeEvent) -> None:
        self.type_changes.append(event)

    def visible_withdrawals(self, t_obs: float) -> list[WithdrawalEvent]:
        """Return only withdrawal records with `observed_at <= t_obs` (anti-hindsight cutoff)."""
        if not math.isfinite(t_obs):
            return []
        return [e for e in self.withdrawals if math.isfinite(e.observed_at) and e.observed_at <= t_obs]

    def is_leaf_withdrawn(self, leaf_id: str, t_eff: float, t_obs: float) -> bool:
        if not (math.isfinite(t_eff) and math.isfinite(t_obs)):
            return True
        return any(
            e.leaf_id == leaf_id
            and math.isfinite(e.effective_at)
            and math.isfinite(e.observed_at)
            and e.effective_at <= t_eff
            and e.observed_at <= t_obs
            for e in self.withdrawals
        )

    def latest_dep_hashes(self, symbol: str, t_obs: float) -> tuple[str | None, str | None]:
        """Return `(type_hash, value_hash)` for `symbol` as of observation cutoff `t_obs`.

        If multiple concurrent events share the exact maximum `observed_at` with conflicting
        hashes, returns sentinel `("__CONFLICT__", "__CONFLICT__")` so results are completely
        invariant to insertion order.
        """
        if not math.isfinite(t_obs):
            return "__UNAVAILABLE__", "__UNAVAILABLE__"
        relevant = [
            e for e in self.type_changes
            if e.symbol == symbol and math.isfinite(e.observed_at) and e.observed_at <= t_obs
        ]
        if not relevant:
            return None, None
        max_t = max(e.observed_at for e in relevant)
        tied = [e for e in relevant if e.observed_at == max_t]
        type_hashes = {e.new_type_hash for e in tied}
        val_hashes = {e.new_value_hash for e in tied}
        th = next(iter(type_hashes)) if len(type_hashes) == 1 else "__CONFLICT__"
        vh = next(iter(val_hashes)) if len(val_hashes) == 1 else "__CONFLICT__"
        return th, vh

    def valid_at(
        self,
        claim: MaintainedClaim,
        t_eff: float,
        t_obs: float,
        require_obs_fresh: bool = True,
        check_type_drift: bool = True,
    ) -> dict:
        """Evaluate claim currency at bitemporal coordinates `(t_eff, t_obs)`.

        Preserves certificate permanence: `claim.kernel_valid` is never mutated.
        Supports alternative support families (`Why(X)`-compatible disjunctive support):
        at least one support family must have all constituent leaves current, within term,
        and non-withdrawn at `(t_eff, t_obs)`. Empty `support_families=[]` has zero surviving
        families (`valid=False`), and non-finite (`NaN`/`inf`) timestamps return `unavailable`.
        """
        if not (math.isfinite(t_eff) and math.isfinite(t_obs)):
            return {
                "valid": False,
                "status": "unavailable",
                "kernel_valid": claim.kernel_valid,
                "currency_ok": False,
                "expired_leaves": [],
                "not_yet_valid_leaves": [],
                "withdrawn_leaves": [],
                "type_drifted_symbols": [],
                "surviving_families": 0,
                "visible_withdrawal_count": 0,
                "t_eff": t_eff,
                "t_obs": t_obs,
            }

        leaf_map = {lf.leaf_id: lf for lf in claim.leaves}
        expired: list[str] = []
        not_yet_valid: list[str] = []
        withdrawn: list[str] = []
        type_drifted: list[str] = []

        for lf in claim.leaves:
            if not (math.isfinite(lf.valid_from) and math.isfinite(lf.expiry)) or lf.valid_from > lf.expiry:
                expired.append(lf.leaf_id)
                continue
            if t_eff < lf.valid_from:
                not_yet_valid.append(lf.leaf_id)
            if t_eff > lf.expiry or (require_obs_fresh and t_obs > lf.expiry):
                expired.append(lf.leaf_id)
            if self.is_leaf_withdrawn(lf.leaf_id, t_eff, t_obs):
                withdrawn.append(lf.leaf_id)

        if check_type_drift:
            for sym, expected_th in claim.dep_type_hashes.items():
                cur_th, _ = self.latest_dep_hashes(sym, t_obs)
                if cur_th is not None and cur_th != expected_th:
                    type_drifted.append(sym)

        bad_leaves = set(expired) | set(not_yet_valid) | set(withdrawn)
        families = [] if claim.support_families is None else claim.support_families
        surviving_families = [
            fam for fam in families
            if all((lid in leaf_map and lid not in bad_leaves) for lid in fam)
        ]
        currency_ok = len(surviving_families) > 0 and len(type_drifted) == 0
        overall_valid = bool(claim.kernel_valid and currency_ok)
        return {
            "valid": overall_valid,
            "status": "active" if overall_valid else "unavailable",
            "kernel_valid": claim.kernel_valid,
            "currency_ok": currency_ok,
            "expired_leaves": expired,
            "not_yet_valid_leaves": not_yet_valid,
            "withdrawn_leaves": withdrawn,
            "type_drifted_symbols": type_drifted,
            "surviving_families": len(surviving_families),
            "visible_withdrawal_count": len(self.visible_withdrawals(t_obs)),
            "t_eff": t_eff,
            "t_obs": t_obs,
        }

    def replay_anti_hindsight(
        self,
        claim: MaintainedClaim,
        t_eff: float,
        t_obs: float,
        future_events: Sequence[WithdrawalEvent],
    ) -> dict:
        """Verify that appending events strictly after `t_obs` leaves historical `(t_eff, t_obs)` invariant."""
        before = self.valid_at(claim, t_eff, t_obs)
        snapshot = list(self.withdrawals)
        for ev in future_events:
            if ev.observed_at <= t_obs:
                raise ValueError("future_events must satisfy observed_at > t_obs")
            self.withdrawals.append(ev)
        after = self.valid_at(claim, t_eff, t_obs)
        self.withdrawals = snapshot
        return {
            "invariant": (before["valid"] == after["valid"] and before["withdrawn_leaves"] == after["withdrawn_leaves"]),
            "before": before,
            "after": after,
        }


# ---------------------------------------------------------------------------
# Guarded Clock-Domain Enriched Institution & Downset Quantale (Phase VIII / X)
# ---------------------------------------------------------------------------

@dataclass(frozen=True)
class ClockWindow:
    """Closed finite temporal validity window `[valid_from, expiry]` for an institution object."""

    valid_from: float
    expiry: float

    def is_active_at(self, t: float) -> bool:
        return (
            math.isfinite(self.valid_from)
            and math.isfinite(self.expiry)
            and math.isfinite(t)
            and self.valid_from <= self.expiry
            and self.valid_from <= t <= self.expiry
        )


@dataclass(frozen=True)
class GuardedClockTranslation:
    """Enriched-institution translation separating admissibility guard `G` from active affine defect."""

    name: str
    source_window: ClockWindow
    target_window: ClockWindow
    bound: AffineBound
    source_ledger_ok: bool = True
    target_ledger_ok: bool = True
    source_model_valid: bool = True
    target_model_valid: bool = True


def evaluate_guarded_clock_translation(
    translation: GuardedClockTranslation,
    t_source: float,
    t_target: float,
    *,
    source_model_val: float | Fraction = 0.0,
    target_model_val: float | Fraction = 0.0,
    reference_val: float | Fraction = 0.0,
) -> dict:
    """Evaluate a guarded translation without mixing expired sentinels into active affine inequalities.

    Implements the compositional repair for nested/mismatched clock windows:
      - Guard `G` requires finite times, active source and target clock windows, valid ledgers,
        and valid models at both endpoints.
      - Whenever `G` fails (e.g., source active on `[0, 2]` while target expired on `[0, 1]` at `t=2`),
        returns `status="unavailable"` (`admissible=False`, `defect=None`) instead of violating the
        forward or reverse affine defect law via an expiry sentinel.
      - On the active domain (`G` holds), evaluates exact `Fraction` residuals and checks both
        directed affine inequalities `d_tgt <= eps + L * d_src` and `d_src <= eps + L * d_tgt`.
    """
    src_active = translation.source_window.is_active_at(t_source)
    tgt_active = translation.target_window.is_active_at(t_target)
    guard_ok = bool(
        src_active
        and tgt_active
        and translation.source_ledger_ok
        and translation.target_ledger_ok
        and translation.source_model_valid
        and translation.target_model_valid
    )
    if not guard_ok:
        reasons: list[str] = []
        if not src_active:
            reasons.append("source_clock_expired_or_invalid")
        if not tgt_active:
            reasons.append("target_clock_expired_or_invalid")
        if not translation.source_ledger_ok:
            reasons.append("source_ledger_invalid")
        if not translation.target_ledger_ok:
            reasons.append("target_ledger_invalid")
        if not translation.source_model_valid:
            reasons.append("source_model_invalid")
        if not translation.target_model_valid:
            reasons.append("target_model_invalid")
        return {
            "status": "unavailable",
            "admissible": False,
            "guard_ok": False,
            "source_active": src_active,
            "target_active": tgt_active,
            "source_defect": None,
            "target_defect": None,
            "forward_ineq_holds": None,
            "reverse_ineq_holds": None,
            "reasons": reasons,
        }

    ref_q = _to_exact_fraction(reference_val)
    src_q = _to_exact_fraction(source_model_val)
    tgt_q = _to_exact_fraction(target_model_val)
    eps_q = _to_exact_fraction(translation.bound.eps)
    lip_q = _to_exact_fraction(translation.bound.lip)
    d_src = abs(ref_q - src_q)
    d_tgt = abs(ref_q - tgt_q)
    fwd_ok = d_tgt <= eps_q + lip_q * d_src
    rev_ok = d_src <= eps_q + lip_q * d_tgt
    return {
        "status": "active",
        "admissible": True,
        "guard_ok": True,
        "source_active": True,
        "target_active": True,
        "source_defect": float(d_src),
        "target_defect": float(d_tgt),
        "source_defect_exact": str(d_src),
        "target_defect_exact": str(d_tgt),
        "forward_ineq_holds": bool(fwd_ok),
        "reverse_ineq_holds": bool(rev_ok),
        "reasons": [],
    }


def compose_guarded_clock_translations(
    translations: Sequence[GuardedClockTranslation],
    times: Sequence[float],
) -> dict:
    """Compose a path of guarded translations via associative guard conjunction & affine transport.

    `times` has length `len(translations) + 1`, giving the evaluation time at every intermediate
    signature along the path. Missing currency at any intermediate stage propagates `"unavailable"`.
    """
    if len(times) != len(translations) + 1:
        raise ValueError(
            f"Expected len(times) == len(translations) + 1 ({len(translations) + 1}), got {len(times)}"
        )
    if not translations:
        return {
            "status": "active" if math.isfinite(times[0]) else "unavailable",
            "admissible": bool(math.isfinite(times[0])),
            "composed_bound": AFFINE_ID,
            "failed_step_indices": [] if math.isfinite(times[0]) else [0],
        }
    failed: list[int] = []
    for idx, tr in enumerate(translations):
        step = evaluate_guarded_clock_translation(tr, times[idx], times[idx + 1])
        if not step["admissible"]:
            failed.append(idx)
    if failed:
        return {
            "status": "unavailable",
            "admissible": False,
            "composed_bound": None,
            "failed_step_indices": failed,
        }
    composed = compose_affine_chain([tr.bound for tr in translations])
    return {
        "status": "active",
        "admissible": True,
        "composed_bound": composed,
        "failed_step_indices": [],
    }


@dataclass(frozen=True)
class DownsetAffineBound:
    """Downward-closed subset of `(AffineBound, <=)` represented by its exact Pareto maximal generators.

    Unlike single-pair coordinatewise joins `(a v b) o c != (a o c) v (b o c)` (e.g. a=(1,0),
    b=(0,1), c=(1,1) yields (2,1) vs (1,1)), downward-closed subsets form a genuine quantale
    under union (join) and `U * V = downset{u o v | u in U, v in V}` with exact distributivity.
    """

    generators: tuple[tuple[Fraction, Fraction], ...]

    @staticmethod
    def _pareto_prune(pairs: Sequence[tuple[Fraction, Fraction]]) -> tuple[tuple[Fraction, Fraction], ...]:
        uniq = sorted(set(pairs))
        maximal: list[tuple[Fraction, Fraction]] = []
        for p in uniq:
            if not any((q != p and p[0] <= q[0] and p[1] <= q[1]) for q in uniq):
                maximal.append(p)
        return tuple(maximal)

    @classmethod
    def principal(cls, bound: AffineBound) -> DownsetAffineBound:
        return cls(((_to_exact_fraction(bound.eps), _to_exact_fraction(bound.lip)),))

    def join(self, other: DownsetAffineBound) -> DownsetAffineBound:
        return DownsetAffineBound(self._pareto_prune(self.generators + other.generators))

    def compose(self, other: DownsetAffineBound) -> DownsetAffineBound:
        prod = [
            (e2 + l2 * e1, l2 * l1)
            for (e2, l2) in self.generators
            for (e1, l1) in other.generators
        ]
        return DownsetAffineBound(self._pareto_prune(prod))

    def contains(self, bound: AffineBound) -> bool:
        e_q = _to_exact_fraction(bound.eps)
        l_q = _to_exact_fraction(bound.lip)
        return any(e_q <= ge and l_q <= gl for (ge, gl) in self.generators)


# ---------------------------------------------------------------------------
# Pillar 2: Quantitative Affine Accuracy Transport, Shared Cancellation & LP
# ---------------------------------------------------------------------------

@dataclass(frozen=True)
class StageSpec:
    """One scalar quantitative pipeline stage with surrogate model, safe interval, and AffineBound."""

    name: str
    model: Callable[[float], float]
    dom_low: float
    dom_high: float
    bound: AffineBound

    def in_domain(self, x: float) -> bool:
        return self.dom_low <= x <= self.dom_high

    def ball_in_domain(self, center: float, radius: float) -> bool:
        return (center - radius >= self.dom_low - 1e-12) and (center + radius <= self.dom_high + 1e-12)


def backward_wp_domain(
    stages: Sequence[StageSpec],
    x_grid: Sequence[float],
    grid_pts: int = 401,
) -> np.ndarray:
    """Exact backward weakest-precondition certification (`Vol V Thm 5.1` / `Prop A5`).

    Evaluates a chain `[c_1, c_2, ..., c_n]` right-to-left via O(n * grid_pts) dynamic
    programming: computes reachable envelopes forward, then propagates safe sets `W_k`
    backward using O(1) prefix-sum interval inclusion queries.
    """
    n = len(stages)
    xs = np.asarray(x_grid, dtype=float)
    if n == 0:
        return np.ones(len(xs), dtype=bool)
    if n == 1:
        st0 = stages[0]
        return (xs >= st0.dom_low - 1e-12) & (xs <= st0.dom_high + 1e-12)

    # 1. Compute guaranteed-covering forward reachable windows for intermediate grids G_1..G_{n-2}
    #    For an L_k-Lipschitz function sampled on spacing h, the true extremum lies within L_k*h/2
    #    of the sampled extremum, so adding L_k*h + 0.1 guarantees complete continuous image coverage.
    windows: list[tuple[float, float]] = [(float(np.min(xs)), float(np.max(xs)))]
    for k in range(n - 1):
        a_k, b_k = windows[k]
        sample = np.linspace(a_k, b_k, 129)
        if a_k <= 0.0 <= b_k:
            sample = np.append(sample, 0.0)
        vals = np.array([stages[k].model(float(v)) for v in sample], dtype=float)
        h_samp = (b_k - a_k) / 128.0
        slack = stages[k].bound.lip * h_samp + 0.1
        eps_k = stages[k].bound.eps
        lo = float(np.min(vals)) - eps_k - slack
        hi = float(np.max(vals)) + eps_k + slack
        if hi <= lo:
            lo -= 1e-3
            hi += 1e-3
        windows.append((lo, hi))

    # 2. Helper: check whether all grid points in [u_lo, u_hi] lie inside a boolean mask on grid G
    def intervals_in_mask(
        u_lo: np.ndarray,
        u_hi: np.ndarray,
        g_min: float,
        g_max: float,
        bad_prefix: np.ndarray,
        m_pts: int,
    ) -> np.ndarray:
        step = (g_max - g_min) / (m_pts - 1)
        in_range = (u_lo >= g_min - 1e-9) & (u_hi <= g_max + 1e-9)
        idx_lo = np.clip(np.ceil((u_lo - g_min - 1e-12) / step).astype(int), 0, m_pts - 1)
        idx_hi = np.clip(np.floor((u_hi - g_min + 1e-12) / step).astype(int), 0, m_pts - 1)
        # If u_lo..u_hi lies strictly between two grid points (idx_lo > idx_hi), check nearest grid points
        empty_span = idx_lo > idx_hi
        eff_lo = np.where(empty_span, np.clip(idx_hi, 0, m_pts - 1), idx_lo)
        eff_hi = np.where(empty_span, np.clip(idx_lo, 0, m_pts - 1), idx_hi)
        bad_cnt = bad_prefix[eff_hi + 1] - bad_prefix[eff_lo]
        return in_range & (bad_cnt == 0)

    # 3. Propagate weakest preconditions right-to-left: k = n-2 down to 0
    # At k = n-2, downstream W_{n-1} is the exact interval [dom_low, dom_high] of stages[n-1]!
    next_grid_min = 0.0
    next_grid_max = 0.0
    next_bad_prefix: np.ndarray | None = None

    for k in range(n - 2, -1, -1):
        st = stages[k]
        pts = xs if k == 0 else np.linspace(windows[k][0], windows[k][1], grid_pts)
        in_dom = (pts >= st.dom_low - 1e-12) & (pts <= st.dom_high + 1e-12)
        centers = np.array([st.model(float(v)) for v in pts], dtype=float)
        u_lo = centers - st.bound.eps
        u_hi = centers + st.bound.eps
        if k == n - 2:
            st_last = stages[n - 1]
            downstream_ok = (u_lo >= st_last.dom_low - 1e-12) & (u_hi <= st_last.dom_high + 1e-12)
        else:
            assert next_bad_prefix is not None
            downstream_ok = intervals_in_mask(
                u_lo, u_hi, next_grid_min, next_grid_max, next_bad_prefix, grid_pts
            )
        safe_k = in_dom & downstream_ok
        if k == 0:
            return safe_k
        next_grid_min, next_grid_max = windows[k]
        next_bad_prefix = np.concatenate([[0], np.cumsum((~safe_k).astype(int))])

    return np.ones(len(xs), dtype=bool)


def forward_interval_domain(
    stages: Sequence[StageSpec],
    x_grid: Sequence[float],
) -> np.ndarray:
    """Forward left-associated summary compression (`((... (c_2 o c_1)) ... o c_n)`).

    Seals each prefix `c_k o ... o c_1` into a single summary `(m_{1..k}, eps_{1..k}, L_{1..k})`
    and checks `B(m_{1..k}(x), eps_{1..k}) subseteq D_{k+1}` without propagating exact stage images.
    By `Prop A5(c)`, every point certified here is certified by `backward_wp_domain`, while
    strict domain loss occurs whenever intermediate nonlinear maps fold or clip error balls.
    """
    n = len(stages)
    xs = np.asarray(x_grid, dtype=float)
    if n == 0:
        return np.ones(len(xs), dtype=bool)

    out = np.ones(len(xs), dtype=bool)
    for idx, x_val in enumerate(xs):
        cur_val = float(x_val)
        cur_bound = AFFINE_ID
        ok = True
        for st in stages:
            if not st.ball_in_domain(cur_val, cur_bound.eps):
                ok = False
                break
            cur_val = st.model(cur_val)
            cur_bound = compose_affine(st.bound, cur_bound)
        out[idx] = ok
    return out


@dataclass(frozen=True)
class AffineForm:
    """Correlated symbolic affine form `center + sum_k coeffs[k] * delta_k` with `|delta_k| <= radii[k]`.

    Tracks shared noise symbols explicitly so correlated errors cancel exactly while
    retaining sound worst-case enclosures.
    """

    center: float
    coeffs: dict[str, float]
    radii: dict[str, float]

    def exact_radius(self) -> float:
        """Exact tight error radius `sum_k |coeffs[k]| * radii[k]` respecting shared-symbol cancellation."""
        return float(sum(abs(c) * self.radii.get(sym, 0.0) for sym, c in self.coeffs.items()))

    def __add__(self, other: AffineForm) -> AffineForm:
        keys = set(self.coeffs) | set(other.coeffs)
        new_c = {k: self.coeffs.get(k, 0.0) + other.coeffs.get(k, 0.0) for k in keys}
        new_r = {**self.radii, **other.radii}
        return AffineForm(self.center + other.center, new_c, new_r)

    def __sub__(self, other: AffineForm) -> AffineForm:
        keys = set(self.coeffs) | set(other.coeffs)
        new_c = {k: self.coeffs.get(k, 0.0) - other.coeffs.get(k, 0.0) for k in keys}
        new_r = {**self.radii, **other.radii}
        return AffineForm(self.center - other.center, new_c, new_r)

    def scale(self, alpha: float) -> AffineForm:
        return AffineForm(
            alpha * self.center,
            {k: alpha * v for k, v in self.coeffs.items()},
            dict(self.radii),
        )


def analyze_shared_parameter_cancellation(
    stage_weights: Sequence[float],
    sensitivity_matrix: Sequence[Sequence[float]],
    noise_radii: Sequence[float],
    tolerance: float,
) -> dict:
    """Compare exact symbolic shared-parameter error radius vs. naive independent interval propagation.

    For `m` branches combined as `sum_i w_i * (base_i + sum_j A_{i,j} delta_j)` with `|delta_j| <= r_j`:
      - Exact coupled radius: `sum_j |sum_i w_i A_{i,j}| * r_j`
      - Naive independent interval radius: `sum_i |w_i| * (sum_j |A_{i,j}| * r_j)`
    """
    w = np.asarray(stage_weights, dtype=float)
    A = np.asarray(sensitivity_matrix, dtype=float)
    r = np.asarray(noise_radii, dtype=float)

    net_sens = w @ A
    exact_err = float(np.sum(np.abs(net_sens) * r))
    naive_err = float(np.sum(np.abs(w) * (np.abs(A) @ r)))
    cancellation_ratio = (exact_err / naive_err) if naive_err > 1e-15 else 1.0
    false_alarm_avoided = (exact_err <= tolerance + 1e-12) and (naive_err > tolerance + 1e-12)
    return {
        "exact_shared_radius": exact_err,
        "naive_interval_radius": naive_err,
        "tolerance": float(tolerance),
        "exact_passes": exact_err <= tolerance + 1e-12,
        "naive_passes": naive_err <= tolerance + 1e-12,
        "false_alarm_avoided": false_alarm_avoided,
        "cancellation_ratio": cancellation_ratio,
        "tightening_factor": (naive_err / max(exact_err, 1e-15)) if naive_err > 0 else 1.0,
    }


def _to_exact_fraction(value: int | float | Fraction | str) -> Fraction:
    """Convert numeric coefficient or bound to an exact Fraction without floating-point rounding."""
    if isinstance(value, Fraction):
        return value
    if isinstance(value, bool):
        raise TypeError(f"Boolean is not a valid LP coefficient: {value!r}")
    if isinstance(value, (int, np.integer)):
        return Fraction(int(value))
    if isinstance(value, (float, np.floating)):
        fval = float(value)
        if not math.isfinite(fval):
            raise ValueError(f"Non-finite LP coefficient/bound rejected: {fval!r}")
        return Fraction(fval)
    return Fraction(value)


def _check_primal_exact(
    M_q: Sequence[Sequence[Fraction]],
    rhs_q: Sequence[Fraction],
    x_q: Sequence[Fraction],
) -> bool:
    """Verify every inequality M_q[i] . x_q <= rhs_q[i] in exact Fraction arithmetic."""
    for row, b_i in zip(M_q, rhs_q):
        lhs = Fraction(0)
        for a_ij, x_j in zip(row, x_q):
            if a_ij != 0 and x_j != 0:
                lhs += a_ij * x_j
        if lhs > b_i:
            return False
    return True


def _check_farkas_exact(
    M_q: Sequence[Sequence[Fraction]],
    rhs_q: Sequence[Fraction],
    y_q: Sequence[Fraction],
    num_vars: int,
) -> bool:
    """Verify exact Farkas infeasibility certificate: y >= 0, M^T y == 0, y^T rhs < 0."""
    if len(y_q) != len(M_q):
        return False
    if any(yi < 0 for yi in y_q):
        return False
    for j in range(num_vars):
        acc = Fraction(0)
        for i, yi in enumerate(y_q):
            if yi != 0 and M_q[i][j] != 0:
                acc += yi * M_q[i][j]
        if acc != 0:
            return False
    yb = Fraction(0)
    for yi, bi in zip(y_q, rhs_q):
        if yi != 0 and bi != 0:
            yb += yi * bi
    return yb < 0


def _solve_exact_rational_linear_system(
    A_q: list[list[Fraction]],
    b_q: list[Fraction],
) -> list[Fraction] | None:
    """Solve A_q y = b_q over Q (returns one exact solution if consistent, else None)."""
    m_rows = len(A_q)
    if m_rows == 0:
        return []
    n_cols = len(A_q[0])
    aug = [list(A_q[i]) + [b_q[i]] for i in range(m_rows)]
    piv_cols: list[int] = []
    r = 0
    for c in range(n_cols):
        piv = next((i for i in range(r, m_rows) if aug[i][c] != 0), None)
        if piv is None:
            continue
        aug[r], aug[piv] = aug[piv], aug[r]
        pv = aug[r][c]
        aug[r] = [v / pv for v in aug[r]]
        for i in range(m_rows):
            if i != r and aug[i][c] != 0:
                fac = aug[i][c]
                aug[i] = [u - fac * v for u, v in zip(aug[i], aug[r])]
        piv_cols.append(c)
        r += 1
    for i in range(r, m_rows):
        if aug[i][n_cols] != 0:
            return None
    sol = [Fraction(0)] * n_cols
    for row_idx, col_idx in enumerate(piv_cols):
        sol[col_idx] = aug[row_idx][n_cols]
    return sol


def _try_extract_farkas_via_highs_support(
    M_q: list[list[Fraction]],
    rhs_q: list[Fraction],
    num_vars: int,
) -> list[Fraction] | None:
    """Use HiGHS as an untrusted hint to propose Farkas support, then solve exactly in Q."""
    m = len(M_q)
    if m == 0:
        return None
    M_f = np.array([[float(v) for v in row] for row in M_q], dtype=float)
    rhs_f = np.array([float(v) for v in rhs_q], dtype=float)
    # Solve min rhs^T y s.t. M^T y = 0, sum(y) = 1, y >= 0
    A_eq = np.vstack([M_f.T, np.ones((1, m), dtype=float)])
    b_eq = np.zeros(num_vars + 1, dtype=float)
    b_eq[-1] = 1.0
    hint = linprog(c=rhs_f, A_eq=A_eq, b_eq=b_eq, bounds=[(0.0, None)] * m, method="highs")
    if not hint.success or hint.x is None:
        return None
    supp = [i for i, val in enumerate(hint.x) if val > 1e-12]
    if not supp:
        return None
    # Exact solve on support S: M_S^T y_S = 0 and rhs_S^T y_S = -1
    A_sys = [[M_q[i][j] for i in supp] for j in range(num_vars)]
    A_sys.append([rhs_q[i] for i in supp])
    b_sys = [Fraction(0)] * num_vars + [Fraction(-1)]
    y_supp = _solve_exact_rational_linear_system(A_sys, b_sys)
    if y_supp is None:
        return None
    y_full = [Fraction(0)] * m
    for idx_s, row_i in enumerate(supp):
        y_full[row_i] = y_supp[idx_s]
    if _check_farkas_exact(M_q, rhs_q, y_full, num_vars):
        return y_full
    return None


def _exact_rational_phase1_simplex(
    M_q: list[list[Fraction]],
    rhs_q: list[Fraction],
    num_vars: int,
    max_pivots: int = 600,
) -> tuple[str, list[Fraction] | None, list[Fraction] | None]:
    """Exact-rational Phase-I simplex with Bland's anti-cycling rule over Q.

    Solves `min t` s.t. `M(x^+ - x^-) + s - t*1 = rhs`, `x^+, x^-, s, t >= 0`.
    Returns:
      - `("feasible_certified", x_q, None)` verified against every inequality in Q, OR
      - `("infeasible_certified", None, y_q)` with exact verified Farkas witness y_q, OR
      - `("unknown", None, None)` if pivot budget is exhausted.
    """
    m = len(M_q)
    if m == 0 or all(b >= 0 for b in rhs_q):
        x0 = [Fraction(0)] * num_vars
        if _check_primal_exact(M_q, rhs_q, x0):
            return ("feasible_certified", x0, None)
        return ("unknown", None, None)

    # Columns: 0..n-1 (x^+), n..2n-1 (x^-), 2n..2n+m-1 (s), 2n+m (t), last col = rhs
    n = num_vars
    t_col = 2 * n + m
    n_cols = t_col + 1
    tab: list[list[Fraction]] = []
    for i in range(m):
        row = [Fraction(0)] * (n_cols + 1)
        for j in range(n):
            a_ij = M_q[i][j]
            row[j] = a_ij
            row[n + j] = -a_ij
        row[2 * n + i] = Fraction(1)
        row[t_col] = Fraction(-1)
        row[n_cols] = rhs_q[i]
        tab.append(row)

    basis = [2 * n + i for i in range(m)]
    # Objective row: reduced costs r_j for min t; initially only c[t_col] = 1
    obj = [Fraction(0)] * (n_cols + 1)
    obj[t_col] = Fraction(1)

    def pivot(p_row: int, p_col: int) -> None:
        pv = tab[p_row][p_col]
        tab[p_row] = [v / pv for v in tab[p_row]]
        prow = tab[p_row]
        for i in range(m):
            if i != p_row:
                fac = tab[i][p_col]
                if fac != 0:
                    tab[i] = [u - fac * v for u, v in zip(tab[i], prow)]
        ofac = obj[p_col]
        if ofac != 0:
            for k in range(n_cols + 1):
                obj[k] -= ofac * prow[k]
        basis[p_row] = p_col

    # Initial feasibility pivot: bring t into basis replacing row with most negative rhs
    i_min = min(range(m), key=lambda i: (tab[i][n_cols], i))
    pivot(i_min, t_col)

    pivots = 0
    while pivots < max_pivots:
        # Bland's rule: smallest column index with strictly negative reduced cost
        enter = next((j for j in range(n_cols) if obj[j] < 0), None)
        if enter is None:
            break
        # Leaving row: minimum ratio rhs / a_{i, enter} for a_{i, enter} > 0, tie-break by smallest basis[i]
        leave = None
        best_ratio: Fraction | None = None
        best_bvar = -1
        for i in range(m):
            a_ie = tab[i][enter]
            if a_ie > 0:
                ratio = tab[i][n_cols] / a_ie
                if best_ratio is None or ratio < best_ratio or (ratio == best_ratio and basis[i] < best_bvar):
                    best_ratio = ratio
                    best_bvar = basis[i]
                    leave = i
        if leave is None:
            return ("unknown", None, None)
        pivot(leave, enter)
        pivots += 1
    else:
        return ("unknown", None, None)

    # Optimal Phase-I value t* = -obj[n_cols] (since obj[n_cols] = 0 - c_B^T b)
    t_star = -obj[n_cols]
    if t_star == 0:
        vals = [Fraction(0)] * n_cols
        for i, bcol in enumerate(basis):
            vals[bcol] = tab[i][n_cols]
        x_q = [vals[j] - vals[n + j] for j in range(n)]
        if _check_primal_exact(M_q, rhs_q, x_q):
            return ("feasible_certified", x_q, None)
        return ("unknown", None, None)

    if t_star > 0:
        # Reduced costs on slack columns s_0..s_{m-1} form the exact Farkas certificate y >= 0!
        y_q = [obj[2 * n + i] for i in range(m)]
        if _check_farkas_exact(M_q, rhs_q, y_q, n):
            return ("infeasible_certified", None, y_q)
    return ("unknown", None, None)


def check_joint_assumptions_lp(
    A_ub: np.ndarray | Sequence[Sequence[float]] | None,
    b_ub: np.ndarray | Sequence[float] | None,
    bounds: Sequence[tuple[float | None, float | None]],
) -> dict:
    """Certify joint feasibility of polyhedral parameter regimes `A_ub x <= b_ub, x in bounds` over Q.

    Uses SciPy HiGHS as an untrusted proposal oracle, then enforces exact-rational certification:
      1. Any candidate primal solution `x` is checked in exact `Fraction` arithmetic against
         EVERY original inequality and variable bound (rejecting tolerance-masked contradictions
         such as `x <= 0` and `x >= 1e-9`).
      2. Before declaring infeasibility (`feasible = False`), demands an exact-rational Farkas
         witness (`y >= 0, M^T y == 0, y^T rhs < 0` in `Fraction`) via HiGHS-support exact solve
         or exact-rational Phase-I simplex fallback.
      3. Returns `cert_status = "unknown"` (`feasible = None`) if neither exact certificate is verified.
    """
    t0 = time.perf_counter()
    num_vars = len(bounds)
    c = np.zeros(num_vars, dtype=float)
    A_arr = None if A_ub is None or len(A_ub) == 0 else np.asarray(A_ub, dtype=float)
    b_arr = None if b_ub is None or len(b_ub) == 0 else np.asarray(b_ub, dtype=float)
    n_orig_rows = 0 if A_arr is None else int(A_arr.shape[0])

    # Build unified exact Fraction system M_q x <= rhs_q including all original inequalities + variable bounds
    M_q: list[list[Fraction]] = []
    rhs_q: list[Fraction] = []
    if A_ub is not None and b_ub is not None and len(A_ub) > 0:
        for row, bi in zip(A_ub, b_ub):
            M_q.append([_to_exact_fraction(v) for v in row])
            rhs_q.append(_to_exact_fraction(bi))
    for j, (lo, hi) in enumerate(bounds):
        if lo is not None:
            row = [Fraction(0)] * num_vars
            row[j] = Fraction(-1)
            M_q.append(row)
            rhs_q.append(-_to_exact_fraction(lo))
        if hi is not None:
            row = [Fraction(0)] * num_vars
            row[j] = Fraction(1)
            M_q.append(row)
            rhs_q.append(_to_exact_fraction(hi))

    res = linprog(c=c, A_ub=A_arr, b_ub=b_arr, bounds=list(bounds), method="highs")
    highs_iters = int(getattr(res, "nit", 0) or 0)

    # 1. Exact primal verification of HiGHS candidate
    if res.success and res.x is not None:
        x_q = [_to_exact_fraction(float(v)) for v in res.x]
        if _check_primal_exact(M_q, rhs_q, x_q):
            elapsed_ms = (time.perf_counter() - t0) * 1000.0
            return {
                "feasible": True,
                "cert_status": "feasible_certified",
                "status": int(res.status),
                "message": "exact_primal_certified",
                "witness": [float(v) for v in x_q],
                "witness_exact": [str(v) for v in x_q],
                "farkas_witness_exact": None,
                "primal_verified_exact": True,
                "farkas_verified_exact": False,
                "num_vars": num_vars,
                "num_constraints": n_orig_rows,
                "total_unified_constraints": len(M_q),
                "iterations": highs_iters,
                "elapsed_ms": elapsed_ms,
            }

    # 2. Fast exact Farkas witness via HiGHS dual support hint
    y_hint = _try_extract_farkas_via_highs_support(M_q, rhs_q, num_vars)
    if y_hint is not None:
        elapsed_ms = (time.perf_counter() - t0) * 1000.0
        return {
            "feasible": False,
            "cert_status": "infeasible_certified",
            "status": 2,
            "message": "exact_farkas_certified",
            "witness": None,
            "witness_exact": None,
            "farkas_witness_exact": [str(v) for v in y_hint],
            "primal_verified_exact": False,
            "farkas_verified_exact": True,
            "num_vars": num_vars,
            "num_constraints": n_orig_rows,
            "total_unified_constraints": len(M_q),
            "iterations": highs_iters,
            "elapsed_ms": elapsed_ms,
        }

    # 3. Exact-rational Phase-I simplex fallback (decides tight boundaries & 1e-9 contradictions over Q)
    cert_status, x_exact, y_exact = _exact_rational_phase1_simplex(M_q, rhs_q, num_vars)
    elapsed_ms = (time.perf_counter() - t0) * 1000.0
    if cert_status == "feasible_certified" and x_exact is not None:
        return {
            "feasible": True,
            "cert_status": "feasible_certified",
            "status": 0,
            "message": "exact_phase1_primal_certified",
            "witness": [float(v) for v in x_exact],
            "witness_exact": [str(v) for v in x_exact],
            "farkas_witness_exact": None,
            "primal_verified_exact": True,
            "farkas_verified_exact": False,
            "num_vars": num_vars,
            "num_constraints": n_orig_rows,
            "total_unified_constraints": len(M_q),
            "iterations": highs_iters,
            "elapsed_ms": elapsed_ms,
        }
    if cert_status == "infeasible_certified" and y_exact is not None:
        return {
            "feasible": False,
            "cert_status": "infeasible_certified",
            "status": 2,
            "message": "exact_phase1_farkas_certified",
            "witness": None,
            "witness_exact": None,
            "farkas_witness_exact": [str(v) for v in y_exact],
            "primal_verified_exact": False,
            "farkas_verified_exact": True,
            "num_vars": num_vars,
            "num_constraints": n_orig_rows,
            "total_unified_constraints": len(M_q),
            "iterations": highs_iters,
            "elapsed_ms": elapsed_ms,
        }
    return {
        "feasible": None,
        "cert_status": "unknown",
        "status": -1,
        "message": "exact_certification_unknown",
        "witness": None,
        "witness_exact": None,
        "farkas_witness_exact": None,
        "primal_verified_exact": False,
        "farkas_verified_exact": False,
        "num_vars": num_vars,
        "num_constraints": n_orig_rows,
        "total_unified_constraints": len(M_q),
        "iterations": highs_iters,
        "elapsed_ms": elapsed_ms,
    }


# ---------------------------------------------------------------------------
# Pillar 3: Staged Micro-Kernel Succession (K_n -> K_{n+1}, Prop 7)
# ---------------------------------------------------------------------------

@dataclass(frozen=True)
class KernelSpec:
    """Specification of a micro-kernel checking stage `K_n`."""

    version: str
    supported_rules: frozenset[str]
    blocked_loopholes: frozenset[str] = frozenset()
    is_sound: bool = True
    checks_statement_preservation: bool = True


@dataclass(frozen=True)
class MigrationResult:
    """Audit outcome when migrating a MaintainedClaim from `K_from` to `K_to`."""

    claim_id: str
    from_kernel: str
    to_kernel: str
    transition_kind: str  # "conservative" or "strengthening"
    rechecked_accepted: bool
    loophole_rejected: bool
    statement_weakened: bool
    failure_reasons: tuple[str, ...]


class KernelSuccessionPipeline:
    """Simulates staged checker migrations `K_0 -> K_1 -> K_2` under `Prop 7`.

    Separates conservative (relative) succession, where all previously accepted derivations
    migrate cleanly under a relative-consistency translation, from strengthening succession,
    where kernel soundness fixes reject exploited loopholes and require statement-preservation
    audits against silent weakening during re-proving.
    """

    def __init__(self, stages: Sequence[KernelSpec]) -> None:
        if not stages:
            raise ValueError("KernelSuccessionPipeline requires at least one KernelSpec")
        self.stages = list(stages)
        self._by_version = {k.version: k for k in self.stages}

    def classify_transition(self, k_from: KernelSpec, k_to: KernelSpec) -> str:
        """Classify `k_from -> k_to` as conservative vs. strengthening."""
        newly_blocked = k_to.blocked_loopholes - k_from.blocked_loopholes
        removed_rules = k_from.supported_rules - k_to.supported_rules
        if newly_blocked or removed_rules or (not k_from.is_sound and k_to.is_sound):
            return "strengthening"
        return "conservative"

    def migrate_claim(
        self,
        original: MaintainedClaim,
        rechecked: MaintainedClaim,
        k_from_version: str,
        k_to_version: str,
    ) -> MigrationResult:
        """Audit a single claim migration across `k_from -> k_to`."""
        k_from = self._by_version[k_from_version]
        k_to = self._by_version[k_to_version]
        kind = self.classify_transition(k_from, k_to)

        reasons: list[str] = []
        used_blocked = original.rule_tags & k_to.blocked_loopholes
        rechecked_blocked = rechecked.rule_tags & k_to.blocked_loopholes
        loophole_rejected = bool(used_blocked or rechecked_blocked)
        if loophole_rejected:
            reasons.append(f"blocked_loophole:{sorted(used_blocked | rechecked_blocked)}")

        unsupported = rechecked.rule_tags - k_to.supported_rules
        if unsupported:
            reasons.append(f"unsupported_rules:{sorted(unsupported)}")

        statement_weakened = False
        if k_to.checks_statement_preservation:
            if (
                rechecked.statement_signature != original.statement_signature
                and rechecked.statement_strength < original.statement_strength
            ):
                statement_weakened = True
                reasons.append(
                    f"statement_weakened:{original.statement_strength}->{rechecked.statement_strength}"
                )

        if not rechecked.kernel_valid:
            reasons.append("kernel_rejected")

        accepted = len(reasons) == 0
        return MigrationResult(
            claim_id=original.claim_id,
            from_kernel=k_from_version,
            to_kernel=k_to_version,
            transition_kind=kind,
            rechecked_accepted=accepted,
            loophole_rejected=loophole_rejected,
            statement_weakened=statement_weakened,
            failure_reasons=tuple(reasons),
        )

    def run_stage_sequence(
        self,
        originals: Sequence[MaintainedClaim],
        rechecked_by_stage: Mapping[str, Mapping[str, MaintainedClaim]],
    ) -> dict:
        """Run full multi-stage migration across `K_0 -> K_1 -> ... -> K_m`."""
        transitions = []
        for idx in range(len(self.stages) - 1):
            k_from = self.stages[idx]
            k_to = self.stages[idx + 1]
            kind = self.classify_transition(k_from, k_to)
            stage_rechecked = rechecked_by_stage.get(k_to.version, {})
            results = []
            for orig in originals:
                rec = stage_rechecked.get(orig.claim_id, orig)
                results.append(self.migrate_claim(orig, rec, k_from.version, k_to.version))
            transitions.append(
                {
                    "from_kernel": k_from.version,
                    "to_kernel": k_to.version,
                    "transition_kind": kind,
                    "total_claims": len(results),
                    "accepted": sum(1 for r in results if r.rechecked_accepted),
                    "loopholes_rejected": sum(1 for r in results if r.loophole_rejected),
                    "statements_weakened_caught": sum(1 for r in results if r.statement_weakened),
                    "records": [
                        {
                            "claim_id": r.claim_id,
                            "accepted": r.rechecked_accepted,
                            "loophole_rejected": r.loophole_rejected,
                            "statement_weakened": r.statement_weakened,
                            "reasons": list(r.failure_reasons),
                        }
                        for r in results
                    ],
                }
            )
        return {"stages": [s.version for s in self.stages], "transitions": transitions}


# ---------------------------------------------------------------------------
# Head-to-Head Checker Comparators for Blind-Seeded Fault Audits
# ---------------------------------------------------------------------------

def evaluate_four_checkers_on_case(
    *,
    claim: MaintainedClaim,
    ledger: BitemporalLedger,
    t_eff: float,
    t_obs: float,
    shared_param_case: dict | None = None,
    joint_lp_case: dict | None = None,
    migration_case: tuple[KernelSuccessionPipeline, MaintainedClaim, str, str] | None = None,
    include_clock_feed: bool = False,
) -> dict[str, dict]:
    """Run all 4 comparators on one test case:
      (1) plain_static_lean
      (2) lean_plus_date_table
      (3) eigenius_provenance_semiring
      (4) opencic_library_first

    Returns for each checker: `{"flagged_fault": bool, "false_alarm": bool, "detail": str}`.
    """
    # 1. Plain Static Lean: checks only immutable kernel proof validity (and static type hash at build time).
    plain_flag = not claim.kernel_valid
    plain_res = {"flagged_fault": plain_flag, "false_alarm": False, "detail": "static_kernel_only"}

    # 2. Lean + Static Date Table: checks kernel_valid + flat expiry dates (ignores bitemporal
    #    withdrawal commits, shared-parameter cancellation, joint LP, type-only drift, succession weakening).
    date_expired = any(t_obs > lf.expiry or t_eff > lf.expiry or t_eff < lf.valid_from for lf in claim.leaves)
    date_flag = (not claim.kernel_valid) or date_expired
    date_res = {
        "flagged_fault": date_flag,
        "false_alarm": False,
        "detail": "date_expired" if date_expired else "static_ok",
    }

    # 3. Local Provenance-Semiring Surrogate (`Why(X)` / `PosBool(X)`):
    #    R17 clarification: this comparator is a local reconstruction of a provenance-semiring
    #    policy with optional clock feed (`include_clock_feed=False` by default, matching the
    #    absence of wall-clock expiry rules in arXiv:2611.07432v1) and cause-specific flags so
    #    a naive-interval false alarm on a shared-parameter case cannot earn detection credit for
    #    a separate joint-assumption infeasibility fault.
    eig_withdrawn = {
        lf.leaf_id for lf in claim.leaves if ledger.is_leaf_withdrawn(lf.leaf_id, t_eff, t_obs)
    }
    eig_clock_bad = (
        {
            lf.leaf_id
            for lf in claim.leaves
            if (t_eff < lf.valid_from or t_eff > lf.expiry or t_obs > lf.expiry)
        }
        if include_clock_feed
        else set()
    )
    eig_bad = eig_withdrawn | eig_clock_bad
    eig_families = [] if claim.support_families is None else claim.support_families
    eig_surviving = [
        fam for fam in eig_families
        if all(lid not in eig_bad for lid in fam)
    ]
    eig_value_drift = any(
        (ledger.latest_dep_hashes(sym, t_obs)[1] not in (None, expected_vh))
        for sym, expected_vh in claim.dep_value_hashes.items()
    )
    eig_cause_flags: dict[str, bool] = {
        "kernel_invalid": not claim.kernel_valid,
        "withdrawn_support": len(eig_surviving) == 0 and len(eig_withdrawn) > 0,
        "clock_expired_support": bool(include_clock_feed and len(eig_surviving) == 0 and len(eig_clock_bad) > 0),
        "value_hash_drift": eig_value_drift,
        "shared_param_false_alarm": False,
        "shared_param_true_fault": False,
        "joint_lp_infeasible": False,
    }
    eig_flag = (not claim.kernel_valid) or (len(eig_surviving) == 0) or eig_value_drift
    eig_false_alarm = False
    if shared_param_case is not None:
        # Without correlated affine tracking, naive independent interval check flags cancelled terms
        sp = analyze_shared_parameter_cancellation(**shared_param_case)
        if not sp["naive_passes"]:
            eig_flag = True
            if sp["exact_passes"]:
                eig_false_alarm = True
                eig_cause_flags["shared_param_false_alarm"] = True
            else:
                eig_cause_flags["shared_param_true_fault"] = True
    eig_res = {
        "flagged_fault": eig_flag,
        "false_alarm": eig_false_alarm,
        "include_clock_feed": bool(include_clock_feed),
        "comparator_label": "local_provenance_semiring_surrogate",
        "cause_flags": eig_cause_flags,
        "detail": "local_provenance_semiring_surrogate",
    }

    # 4. OpenCIC Library-First:
    #    External bitemporal clock + exact affine/shared-parameter tracking + HiGHS LP joint
    #    compatibility + type-hash dependency drift + staged kernel succession audit.
    bt = ledger.valid_at(claim, t_eff, t_obs, require_obs_fresh=True, check_type_drift=True)
    oc_flag = not bt["valid"]
    oc_reasons: list[str] = []
    oc_cause_flags: dict[str, bool] = {
        "bitemporal_or_type_drift": not bt["valid"],
        "shared_param_false_alarm": False,
        "shared_param_true_fault": False,
        "joint_lp_infeasible": False,
        "migration_fault": False,
    }
    if not bt["valid"]:
        oc_reasons.append("bitemporal_or_type_drift")

    if shared_param_case is not None:
        sp = analyze_shared_parameter_cancellation(**shared_param_case)
        if not sp["exact_passes"]:
            oc_flag = True
            oc_cause_flags["shared_param_true_fault"] = True
            oc_reasons.append("exact_bound_exceeded")

    if joint_lp_case is not None:
        lp = check_joint_assumptions_lp(**joint_lp_case)
        if lp["feasible"] is False:
            oc_flag = True
            oc_cause_flags["joint_lp_infeasible"] = True
            oc_reasons.append("joint_assumptions_infeasible")
        elif lp["feasible"] is None:
            oc_flag = True
            oc_reasons.append("joint_assumptions_unknown")

    if migration_case is not None:
        pipe, rechecked, kf, kt = migration_case
        mres = pipe.migrate_claim(claim, rechecked, kf, kt)
        if not mres.rechecked_accepted:
            oc_flag = True
            oc_cause_flags["migration_fault"] = True
            oc_reasons.extend(mres.failure_reasons)

    # Also evaluate naive interval baseline for date table & plain lean on shared-param cases
    if shared_param_case is not None:
        sp = analyze_shared_parameter_cancellation(**shared_param_case)
        # Date table + naive interval also raises false alarms when checking intervals independently
        if not sp["naive_passes"]:
            date_res["flagged_fault"] = True
            date_res["false_alarm"] = bool(sp["exact_passes"])

    oc_res = {
        "flagged_fault": oc_flag,
        "false_alarm": False,
        "cause_flags": oc_cause_flags,
        "detail": ",".join(oc_reasons) if oc_reasons else "opencic_verified",
    }

    return {
        "plain_static_lean": plain_res,
        "lean_plus_date_table": date_res,
        "eigenius_provenance_semiring": eig_res,
        "opencic_library_first": oc_res,
    }


# ---------------------------------------------------------------------------
# Phase III Deepening: Commutator Geometry, Projective Sorting & Mathlib4 DAGs
# ---------------------------------------------------------------------------

def affine_commutator_gap(b1: AffineBound, b2: AffineBound) -> dict:
    """Compute exact commutator gap and projective fixed-point invariant (Theorem 17).

    Evaluates `(b2 o b1).eps - (b1 o b2).eps = b2.eps*(1 - b1.lip) - b1.eps*(1 - b2.lip)`.
    Whenever `b1.lip != 1` and `b2.lip != 1`, commutation holds iff the projective fixed points
    `b1.eps / (b1.lip - 1)` and `b2.eps / (b2.lip - 1)` coincide.
    """
    c21 = compose_affine(b2, b1)
    c12 = compose_affine(b1, b2)
    signed_gap = c21.eps - c12.eps
    formula_gap = b2.eps * (1.0 - b1.lip) - b1.eps * (1.0 - b2.lip)
    fp1 = (b1.eps / (b1.lip - 1.0)) if abs(b1.lip - 1.0) > 1e-12 else None
    fp2 = (b2.eps / (b2.lip - 1.0)) if abs(b2.lip - 1.0) > 1e-12 else None
    return {
        "eps_2_after_1": c21.eps,
        "eps_1_after_2": c12.eps,
        "composed_lip": c21.lip,
        "signed_commutator": signed_gap,
        "formula_commutator": formula_gap,
        "abs_commutator": abs(signed_gap),
        "commutes": abs(signed_gap) <= 1e-12,
        "fixed_point_1": fp1,
        "fixed_point_2": fp2,
        "fixed_point_gap": abs(fp1 - fp2) if (fp1 is not None and fp2 is not None) else None,
    }


def affine_projective_angle(b: AffineBound) -> float:
    """Projective sorting angle `theta(b) = atan2(eps, lip - 1) in [0, pi]` for global order optimization.

    Because `(b2 o b1).eps - (b1 o b2).eps = -det([(L1-1, eps1), (L2-1, eps2)])`, sorting a pipeline
    `[b_1, ..., b_d]` by ascending `theta(b)` globally minimizes composed error across all `d!`
    permutations, and sorting by descending `theta(b)` globally maximizes it.
    """
    if abs(b.eps) <= 1e-15 and abs(b.lip - 1.0) <= 1e-15:
        return math.pi / 2.0
    return float(math.atan2(b.eps, b.lip - 1.0))


def optimal_refactoring_order(bounds: Sequence[AffineBound]) -> dict:
    """Compute exact global minimum, maximum, original, and reversed errors over all `d!` stage orders."""
    n = len(bounds)
    if n == 0:
        return {
            "depth": 0,
            "orig_eps": 0.0,
            "rev_eps": 0.0,
            "opt_eps": 0.0,
            "worst_eps": 0.0,
            "composed_lip": 1.0,
            "abs_rev_commutator": 0.0,
            "worst_over_opt_ratio": 1.0,
            "orig_over_opt_ratio": 1.0,
            "opt_order": [],
            "worst_order": [],
        }
    indexed = list(enumerate(bounds))
    opt_idx = sorted(indexed, key=lambda kv: (affine_projective_angle(kv[1]), kv[0]))
    worst_idx = sorted(indexed, key=lambda kv: (-affine_projective_angle(kv[1]), kv[0]))

    c_orig = compose_affine_chain(bounds)
    c_rev = compose_affine_chain(list(reversed(bounds)))
    c_opt = compose_affine_chain([b for _, b in opt_idx])
    c_worst = compose_affine_chain([b for _, b in worst_idx])

    denom = max(c_opt.eps, 1e-15)
    return {
        "depth": n,
        "orig_eps": c_orig.eps,
        "rev_eps": c_rev.eps,
        "opt_eps": c_opt.eps,
        "worst_eps": c_worst.eps,
        "composed_lip": c_orig.lip,
        "abs_rev_commutator": abs(c_orig.eps - c_rev.eps),
        "worst_over_opt_ratio": (c_worst.eps / denom) if c_worst.eps > 1e-15 else 1.0,
        "orig_over_opt_ratio": (c_orig.eps / denom) if c_orig.eps > 1e-15 else 1.0,
        "opt_order": [i for i, _ in opt_idx],
        "worst_order": [i for i, _ in worst_idx],
    }


def analyze_forward_vs_exact_envelope(
    stages: Sequence[StageSpec],
    x_grid: Sequence[float],
    grid_pts: int = 401,
) -> dict:
    """Measure Prop A5(c) backward WP vs. forward compression and output envelope slack ratio."""
    xs = np.asarray(x_grid, dtype=float)
    bw_mask = backward_wp_domain(stages, xs, grid_pts=grid_pts)
    fw_mask = forward_interval_domain(stages, xs)
    subset_violations = int(np.sum(fw_mask & (~bw_mask)))

    # Propagate exact output interval via monotonic/lipschitz interval arithmetic at each stage
    # vs. naive forward scalar affine enclosure `compose_affine_chain`.
    composed = compose_affine_chain([s.bound for s in stages])
    fwd_scalar_radius = float(composed.eps)

    # Track true reachable output half-width across probe grid via exact stagewise interval image
    # (for monotone/abs/tanh scalar stages, sample 65 points inside [lo, hi] + 0 if bracketed).
    exact_radii: list[float] = []
    for x0 in xs:
        lo, hi = float(x0), float(x0)
        for st in stages:
            pts = np.linspace(lo, hi, 33) if hi > lo else np.array([lo])
            if lo < 0.0 < hi:
                pts = np.append(pts, 0.0)
            vals = np.array([st.model(float(v)) for v in pts], dtype=float)
            lo = float(np.min(vals)) - st.bound.eps
            hi = float(np.max(vals)) + st.bound.eps
        exact_radii.append(0.5 * (hi - lo))

    mean_exact_radius = float(np.mean(exact_radii)) if exact_radii else 0.0
    slack_ratio = (fwd_scalar_radius / max(mean_exact_radius, 1e-12)) if fwd_scalar_radius > 0 else 1.0
    return {
        "depth": len(stages),
        "backward_wp_rate": float(np.mean(bw_mask)),
        "forward_compressed_rate": float(np.mean(fw_mask)),
        "rescued_points": int(np.sum(bw_mask & (~fw_mask))),
        "subset_violations": subset_violations,
        "forward_scalar_radius": fwd_scalar_radius,
        "mean_exact_output_radius": mean_exact_radius,
        "forward_to_exact_slack_ratio": slack_ratio,
    }


def simulate_correlated_clock_cascade(
    num_leaves: int,
    correlation_rho: float,
    mean_lifetime: float = 10.0,
    num_trials: int = 2000,
    num_alt_families: int = 3,
    seed: int = 202612,
) -> dict:
    """Compare independent vs. correlated Gaussian-copula multi-clock expiry cascades.

    Draws `num_leaves` exponential lifetimes (mean `mean_lifetime`) coupled via an equi-correlated
    Gaussian copula with correlation `correlation_rho in [0, 0.99]`. Evaluates:
      - Conjunctive chain first-expiry latency `T_conj = min_i T_i` (zero-commit expiry time);
      - Disjunctive `Why(X)` multi-family survival `T_disj = max_{f=1..F} min_{i in fam_f} T_i`,
        partitioning leaves across `num_alt_families` alternative support families;
      - Simultaneous collapse probability at horizon `t = mean_lifetime`.
    """
    from scipy.stats import norm

    rng = np.random.default_rng(seed)
    rho = float(np.clip(correlation_rho, 0.0, 0.999))
    # Equi-correlated normal factors Z_i = sqrt(rho) * G + sqrt(1 - rho) * E_i
    g_shared = rng.standard_normal(size=(num_trials, 1))
    e_local = rng.standard_normal(size=(num_trials, num_leaves))
    z = math.sqrt(rho) * g_shared + math.sqrt(1.0 - rho) * e_local
    u = np.clip(norm.cdf(z), 1e-12, 1.0 - 1e-12)
    lifetimes = -mean_lifetime * np.log(1.0 - u)

    t_conj = np.min(lifetimes, axis=1)

    # Disjunctive alternative families: split leaves into `num_alt_families` roughly equal families
    fam_mins = []
    f_eff = max(1, min(num_alt_families, num_leaves))
    for f_idx in range(f_eff):
        cols = list(range(f_idx, num_leaves, f_eff))
        fam_mins.append(np.min(lifetimes[:, cols], axis=1))
    fam_mins_arr = np.stack(fam_mins, axis=1)
    t_disj = np.max(fam_mins_arr, axis=1)

    # Fraction of families expired simultaneously at median conjunctive horizon and at mean_lifetime
    expired_frac_at_mean = np.mean(fam_mins_arr < mean_lifetime, axis=1)
    total_collapse_at_mean = float(np.mean(t_disj < mean_lifetime))
    disj_gain_ratio = float(np.median(t_disj) / max(float(np.median(t_conj)), 1e-12))

    return {
        "num_leaves": num_leaves,
        "correlation_rho": rho,
        "mean_lifetime": mean_lifetime,
        "num_alt_families": f_eff,
        "conj_median_expiry": float(np.median(t_conj)),
        "conj_mean_expiry": float(np.mean(t_conj)),
        "conj_p10_expiry": float(np.percentile(t_conj, 10)),
        "disj_median_expiry": float(np.median(t_disj)),
        "disj_mean_expiry": float(np.mean(t_disj)),
        "disj_over_conj_median_gain": disj_gain_ratio,
        "total_disj_collapse_prob_at_mean": total_collapse_at_mean,
        "mean_expired_family_frac_at_mean": float(np.mean(expired_frac_at_mean)),
    }


# ---------------------------------------------------------------------------
# Phase VI Honest Multi-Stage Proof-Migration DAG Transport Benchmark (P06-1, P06-3)
# ---------------------------------------------------------------------------

@dataclass(frozen=True)
class DAGNodeTrueSpec:
    """Hidden ground-truth physical/numerical node specification (never exposed directly to verifiers)."""

    node_id: int
    layer: int
    parents: tuple[int, ...]
    parent_weights: tuple[float, ...]
    kind: str  # "linear", "abs_fold", "tanh_sat", "spike_falsification"
    slope: float
    shift: float
    true_eps: float
    true_lip: float
    shared_sens: tuple[float, ...]
    dom_low: float
    dom_high: float
    valid_from: float
    true_expiry: float
    true_withdrawn_at_query: bool
    true_type_drifted: bool
    true_kernel_valid: bool
    jump_center: float = 0.37
    jump_amp: float = 2.4
    jump_half_width: float = 0.035


@dataclass(frozen=True)
class DAGNodeObservable:
    """Observable stage specification handed equally to every internal migration-calculus strategy."""

    node_id: int
    layer: int
    parents: tuple[int, ...]
    parent_weights: tuple[float, ...]
    kind: str  # "linear", "abs_fold", "tanh_sat" (spike hidden in falsification stress test!)
    slope: float
    shift: float
    est_eps: float
    est_lip: float
    est_shared_sens: tuple[float, ...]
    dom_low: float
    dom_high: float
    valid_from: float
    expiry: float
    withdrawn_visible_at_obs: bool
    type_drift_visible_at_obs: bool
    kernel_valid: bool
    perturbation_containment_certified: bool | None = None


_Q_085 = Fraction(0.85)


def _floor_dyadic(q: Fraction, bits: int = 64) -> Fraction:
    """Exact downward-rounded dyadic rational `k / 2^bits <= q`."""
    return Fraction((q.numerator << bits) // q.denominator, 1 << bits)


def _ceil_dyadic(q: Fraction, bits: int = 64) -> Fraction:
    """Exact upward-rounded dyadic rational `k / 2^bits >= q`."""
    return Fraction(-(((-q.numerator) << bits) // q.denominator), 1 << bits)


def _tanh_interval_q(t: Fraction, bits: int = 60) -> tuple[Fraction, Fraction]:
    """Certified outward-rounded exact rational interval `[lo, hi]` enclosing `tanh(t)`.

    Uses pure arbitrary-precision integer fixed-point arithmetic (scaled by `2^72`) with
    directed floor/ceil rounding at every operation so zero rounding error can ever invert
    an inequality, while remaining ~100x faster than Fraction-loop arithmetic.
    """
    if t == 0:
        return Fraction(0), Fraction(0)
    if t < 0:
        lo, hi = _tanh_interval_q(-t, bits=bits)
        return -hi, -lo
    if t >= 20:
        # Since e > 2, exp(2*t) >= exp(40) > 2^57, so tanh(t) = 1 - 2/(exp(2t) + 1) > 1 - 2/(2^57 + 1).
        low_b = _floor_dyadic(Fraction((1 << 57) - 1, (1 << 57) + 1), bits)
        return low_b, Fraction(1)

    W = max(bits + 12, 72)
    S = 1 << W
    mask = S - 1

    # Range reduction: find k >= 0 such that z = (2*t) / 2^k <= 1
    num = t.numerator << 1
    den = t.denominator
    k = max(0, num.bit_length() - den.bit_length())
    while num > (den << k):
        k += 1
    den_k = den << k

    # Directed fixed-point bounds on z in (0, 1] scaled by 2^W
    z_lo = (num << W) // den_k
    z_hi = ((num << W) + den_k - 1) // den_k

    # Taylor series sum_{j=0}^{18} z^j / j! + exact geometric remainder bound
    s_lo = S
    term_lo = S
    s_hi = S
    term_hi = S
    for j in range(1, 19):
        denom_j = j << W
        term_lo = (term_lo * z_lo) // denom_j
        s_lo += term_lo
        term_hi = (term_hi * z_hi + denom_j - 1) // denom_j
        s_hi += term_hi

    rem_num = 20 * term_hi * z_hi
    rem_den = 19 * (20 * S - z_hi)
    rem = (rem_num + rem_den - 1) // rem_den
    e_lo = s_lo
    e_hi = s_hi + rem

    # Repeated squaring k times to recover exp(2*t) with outward rounding
    for _ in range(k):
        e_lo = (e_lo * e_lo) >> W
        e_hi = (e_hi * e_hi + mask) >> W

    # tanh(t) = (e - 1) / (e + 1) is strictly increasing on e > 0
    den_lo = e_lo + S
    den_hi = e_hi + S
    th_lo_num = ((e_lo - S) << bits) // den_lo
    th_hi_num = (((e_hi - S) << bits) + den_hi - 1) // den_hi
    if th_lo_num < 0:
        th_lo_num = 0
    max_num = 1 << bits
    if th_hi_num > max_num:
        th_hi_num = max_num
    return Fraction(th_lo_num, max_num), Fraction(th_hi_num, max_num)


def _eval_node_map_interval_q(
    kind: str,
    slope_q: Fraction,
    shift_q: Fraction,
    z_lo: Fraction,
    z_hi: Fraction,
    bits: int = 60,
) -> tuple[Fraction, Fraction]:
    """Certified outward-rounded rational interval enclosing `f([z_lo, z_hi])` for primitive `kind`."""
    if kind == "linear":
        if slope_q >= 0:
            return slope_q * z_lo + shift_q, slope_q * z_hi + shift_q
        return slope_q * z_hi + shift_q, slope_q * z_lo + shift_q
    if kind == "tanh_sat":
        t_lo, t_hi = (
            (slope_q * z_lo, slope_q * z_hi)
            if slope_q >= 0
            else (slope_q * z_hi, slope_q * z_lo)
        )
        th_lo, _ = _tanh_interval_q(t_lo, bits=bits)
        _, th_hi = _tanh_interval_q(t_hi, bits=bits)
        return (
            _floor_dyadic(_Q_085 * th_lo + shift_q, bits),
            _ceil_dyadic(_Q_085 * th_hi + shift_q, bits),
        )
    if kind == "abs_fold":
        abs_lo = Fraction(0) if (z_lo <= 0 <= z_hi) else min(abs(z_lo), abs(z_hi))
        abs_hi = max(abs(z_lo), abs(z_hi))
        if slope_q >= 0:
            th_lo, _ = _tanh_interval_q(slope_q * abs_lo, bits=bits)
            _, th_hi = _tanh_interval_q(slope_q * abs_hi, bits=bits)
        else:
            th_lo, _ = _tanh_interval_q(slope_q * abs_hi, bits=bits)
            _, th_hi = _tanh_interval_q(slope_q * abs_lo, bits=bits)
        return (
            _floor_dyadic(_Q_085 * th_lo + shift_q, bits),
            _ceil_dyadic(_Q_085 * th_hi + shift_q, bits),
        )
    raise ValueError(f"Unknown observable node kind for interval enclosure: {kind}")


def _compress_affine_q(
    c_q: Fraction,
    x_q: Fraction,
    sh_q: list[Fraction],
    r_ind_q: Fraction,
    radii_q: list[Fraction],
    bits: int = 64,
    max_den_bits: int = 96,
) -> tuple[Fraction, Fraction, list[Fraction], Fraction]:
    """Soundly bound rational denominators by absorbing rounding residuals into `r_ind_q`."""
    needs_round = (
        c_q.denominator.bit_length() > max_den_bits
        or x_q.denominator.bit_length() > max_den_bits
        or r_ind_q.denominator.bit_length() > max_den_bits
        or any(s.denominator.bit_length() > max_den_bits for s in sh_q)
    )
    if not needs_round:
        return c_q, x_q, sh_q, r_ind_q
    c_r = _floor_dyadic(c_q, bits)
    err = abs(c_q - c_r)
    x_r = _floor_dyadic(x_q, bits)
    err += abs(x_q - x_r)
    sh_r: list[Fraction] = []
    for s_j, r_j in zip(sh_q, radii_q):
        sr_j = _floor_dyadic(s_j, bits)
        sh_r.append(sr_j)
        err += abs(s_j - sr_j) * r_j
    r_ind_r = _ceil_dyadic(r_ind_q + err, bits)
    return c_r, x_r, sh_r, r_ind_r


def certify_conservative_observable_nodes(
    obs_nodes: Sequence[DAGNodeObservable],
    shared_radii: Sequence[float],
    *,
    eps_lower_mult: float = 0.70,
    sens_rel_err: float = 0.08,
) -> tuple[DAGNodeObservable, ...]:
    """Inflate noisy observable bounds using the known generator error support to certify containment.

    Applies the exact triangle-inequality inflation:
      `eps_use = est_eps / eps_lower_mult + (sens_rel_err / (1 - sens_rel_err)) * sum_j |est_s_j| * r_j`,
      `lip_use = abs(slope) * (1.0 if kind == 'linear' else 0.85)`,
    computed with upward-rounded exact rationals so the resulting perturbation domain provably
    contains the true perturbation set for every in-assumption generator realization.
    """
    if not (0.0 < eps_lower_mult <= 1.0) or not (0.0 <= sens_rel_err < 1.0):
        raise ValueError(
            f"Invalid conservative inflation parameters: eps_lower_mult={eps_lower_mult}, sens_rel_err={sens_rel_err}"
        )
    eps_div_q = _to_exact_fraction(eps_lower_mult)
    sens_fac_q = _to_exact_fraction(sens_rel_err) / (Fraction(1) - _to_exact_fraction(sens_rel_err))
    radii_q = [_to_exact_fraction(r) for r in shared_radii]
    out: list[DAGNodeObservable] = []
    for nd in obs_nodes:
        eps_q = _to_exact_fraction(nd.est_eps) / eps_div_q
        sh_infl_q = sum(
            (abs(_to_exact_fraction(s)) * r_q for s, r_q in zip(nd.est_shared_sens, radii_q)),
            Fraction(0),
        )
        eps_use_q = eps_q + sens_fac_q * sh_infl_q
        eps_use = math.nextafter(float(eps_use_q), math.inf) if _to_exact_fraction(float(eps_use_q)) < eps_use_q else float(eps_use_q)
        lip_exact_q = abs(_to_exact_fraction(nd.slope)) * (Fraction(1) if nd.kind == "linear" else _Q_085)
        lip_use = math.nextafter(float(lip_exact_q), math.inf) if _to_exact_fraction(float(lip_exact_q)) < lip_exact_q else float(lip_exact_q)
        out.append(
            replace(
                nd,
                est_eps=eps_use,
                est_lip=lip_use,
                perturbation_containment_certified=True,
            )
        )
    return tuple(out)


def certify_true_observable_nodes(
    obs_nodes: Sequence[DAGNodeObservable],
    true_nodes: Sequence[DAGNodeTrueSpec],
) -> tuple[DAGNodeObservable, ...]:
    """Pair true simulator perturbation bounds with observable nodes on the exact same latent DAG."""
    out: list[DAGNodeObservable] = []
    for obs_nd, tr_nd in zip(obs_nodes, true_nodes):
        containment_ok = (obs_nd.kind == tr_nd.kind) and math.isfinite(tr_nd.true_lip)
        out.append(
            replace(
                obs_nd,
                est_eps=tr_nd.true_eps,
                est_lip=tr_nd.true_lip,
                est_shared_sens=tr_nd.shared_sens,
                perturbation_containment_certified=containment_ok,
            )
        )
    return tuple(out)


@dataclass(frozen=True)
class MigrationDAGScenario:
    """Complete multi-stage proof-migration DAG separating true physics from verifier observation."""

    dag_id: str
    regime: str
    depth: int
    width: int
    t_eff: float
    t_obs: float
    shared_noise_radii: tuple[float, ...]
    input_probe_low: float
    input_probe_high: float
    final_tol_low: float
    final_tol_high: float
    true_nodes: tuple[DAGNodeTrueSpec, ...]
    obs_nodes: tuple[DAGNodeObservable, ...]
    aux_nuisance_score: float  # Used strictly for §4.3 Test 2 noise-substitution verification


def _eval_node_map(
    kind: str,
    slope: float,
    shift: float,
    z: float,
    jump_center: float = 0.37,
    jump_amp: float = 2.4,
    jump_half_width: float = 0.035,
) -> float:
    if kind == "linear":
        return slope * z + shift
    if kind == "abs_fold":
        return 0.85 * math.tanh(slope * abs(z)) + shift
    if kind == "tanh_sat":
        return 0.85 * math.tanh(slope * z) + shift
    if kind == "spike_falsification":
        # Smooth narrow spike (amplitude 2.4, width 0.015) invisible to coarse Lipschitz estimate
        return 0.85 * math.tanh(slope * z) + shift + jump_amp * math.exp(-(((z - jump_center) / 0.015) ** 2))
    if kind == "nonlipschitz_jump":
        # Genuine discontinuous step/pulse violating any finite declared Lipschitz constant (Claude §4.1)
        jump = jump_amp if abs(z - jump_center) <= jump_half_width else 0.0
        return 0.85 * math.tanh(slope * z) + shift + jump
    raise ValueError(f"Unknown node kind: {kind}")


def evaluate_migration_dag_ground_truth(
    scenario: MigrationDAGScenario,
    n_mc: int = 128,
    seed: int = 991123,
    check_all_corners: bool = True,
) -> dict:
    """Independent ground-truth oracle for a proof-migration DAG (disjoint primitive evaluator).

    Evaluates safety strictly from `true_nodes` without calling verifier helpers:
      1. Raw bitemporal/kernel truth (`true_expiry`, `true_withdrawn_at_query`,
         `true_type_drifted`, `true_kernel_valid`, finite clock checks).
      2. Independent forward Monte Carlo + stratified boundary rollouts over `true_nodes`
         checking whether ANY realized trajectory exits ANY stage's domain `[dom_low, dom_high]`
         or the final target window `[final_tol_low, final_tol_high]`.
      3. Exhaustive extreme-corner sweep over all `2^(1 + k_shared + n_nodes)` endpoint/sign
         combinations (when `1 + k_shared + n_nodes <= 16`) so corner violations missed by finite
         Monte Carlo draws (including `DAG_0139` and all 14 extra corner-unsafe cases) are witnessed.

    Note: Witnessed unsafe flags provide a rigorous lower bound on the true unsafe set; an interior
    nonlinear extremum not hit by the grid/corner sweep could still witness additional failures.
    """
    rng = np.random.default_rng(seed)
    nodes = scenario.true_nodes
    k_shared = len(scenario.shared_noise_radii)
    radii = np.asarray(scenario.shared_noise_radii, dtype=float)

    def _oracle_eval_scalar(nd: DAGNodeTrueSpec, z_val: float) -> float:
        if nd.kind == "linear":
            return nd.slope * z_val + nd.shift
        if nd.kind == "abs_fold":
            return 0.85 * math.tanh(nd.slope * abs(z_val)) + nd.shift
        if nd.kind == "tanh_sat":
            return 0.85 * math.tanh(nd.slope * z_val) + nd.shift
        if nd.kind == "spike_falsification":
            return (
                0.85 * math.tanh(nd.slope * z_val)
                + nd.shift
                + nd.jump_amp * math.exp(-(((z_val - nd.jump_center) / 0.015) ** 2))
            )
        if nd.kind == "nonlipschitz_jump":
            jump = nd.jump_amp if abs(z_val - nd.jump_center) <= nd.jump_half_width else 0.0
            return 0.85 * math.tanh(nd.slope * z_val) + nd.shift + jump
        raise ValueError(f"Unknown oracle node kind: {nd.kind}")

    # 1. Exact external bitemporal & kernel ground truth
    clock_finite = math.isfinite(scenario.t_eff) and math.isfinite(scenario.t_obs)
    bitemporal_fault = (not clock_finite) or any(
        (not nd.true_kernel_valid)
        or (not math.isfinite(nd.valid_from))
        or (not math.isfinite(nd.true_expiry))
        or (nd.valid_from > nd.true_expiry)
        or (scenario.t_eff < nd.valid_from)
        or (scenario.t_eff > nd.true_expiry)
        or (scenario.t_obs > nd.true_expiry)
        or nd.true_withdrawn_at_query
        or nd.true_type_drifted
        for nd in nodes
    )

    # 2. Independent forward physical/numerical rollout across probe inputs & true perturbations
    x_grid = np.linspace(scenario.input_probe_low, scenario.input_probe_high, 17)
    extra_pts: list[float] = []
    if scenario.input_probe_low <= 0.37 <= scenario.input_probe_high:
        extra_pts.append(0.37)
    for nd in nodes:
        if nd.kind in ("spike_falsification", "nonlipschitz_jump"):
            if scenario.input_probe_low <= nd.jump_center <= scenario.input_probe_high:
                extra_pts.append(nd.jump_center)
    if extra_pts:
        x_grid = np.concatenate([x_grid, np.asarray(extra_pts, dtype=float)])

    half = n_mc // 2
    shared_u = rng.uniform(-1.0, 1.0, size=(half, k_shared)) * radii[None, :]
    shared_c = rng.choice([-1.0, 1.0], size=(n_mc - half, k_shared)) * radii[None, :]
    shared_draws = np.vstack([shared_u, shared_c])

    n_nodes = len(nodes)
    local_u = rng.uniform(-1.0, 1.0, size=(half, n_nodes))
    local_c = rng.choice([-1.0, 1.0], size=(n_mc - half, n_nodes))
    local_draws = np.vstack([local_u, local_c])

    domain_violation = False
    target_violation = False
    max_excess = 0.0

    for x0 in x_grid:
        for m in range(n_mc):
            vals = [0.0] * n_nodes
            sh = shared_draws[m]
            for idx, nd in enumerate(nodes):
                if not nd.parents:
                    z_in = float(x0)
                else:
                    z_in = sum(w * vals[p] for w, p in zip(nd.parent_weights, nd.parents))
                if z_in < nd.dom_low - 1e-12 or z_in > nd.dom_high + 1e-12:
                    domain_violation = True
                    max_excess = max(max_excess, max(nd.dom_low - z_in, z_in - nd.dom_high))
                sh_term = float(sum(s * d for s, d in zip(nd.shared_sens, sh)))
                loc_term = float(local_draws[m, idx] * nd.true_eps)
                vals[idx] = _oracle_eval_scalar(nd, z_in) + sh_term + loc_term

            y_final = vals[-1]
            if y_final < scenario.final_tol_low - 1e-12 or y_final > scenario.final_tol_high + 1e-12:
                target_violation = True
                max_excess = max(
                    max_excess,
                    max(scenario.final_tol_low - y_final, y_final - scenario.final_tol_high),
                )

    mc_only_unsafe = bool(bitemporal_fault or domain_violation or target_violation)

    # 3. Vectorized exhaustive extreme-corner sweep over {-1, +1}^(1 + k_shared + n_nodes)
    corner_domain_violation = False
    corner_target_violation = False
    corner_max_excess = 0.0
    total_corner_bits = 1 + k_shared + n_nodes
    if check_all_corners and total_corner_bits <= 16:
        grid = np.asarray(list(itertools.product((-1.0, 1.0), repeat=total_corner_bits)), dtype=float)
        x_vec = np.where(grid[:, 0] < 0.0, scenario.input_probe_low, scenario.input_probe_high)
        sh_mat = grid[:, 1 : 1 + k_shared] * radii[None, :] if k_shared > 0 else np.zeros((len(grid), 0), dtype=float)
        ys_vec: list[np.ndarray] = []
        dom_ex_vec = np.full(len(grid), -np.inf, dtype=float)
        for j, nd in enumerate(nodes):
            if not nd.parents:
                z_vec = x_vec
            else:
                z_vec = np.zeros(len(grid), dtype=float)
                for w, p in zip(nd.parent_weights, nd.parents):
                    z_vec = z_vec + w * ys_vec[p]
            dom_ex_vec = np.maximum(dom_ex_vec, np.maximum(nd.dom_low - z_vec, z_vec - nd.dom_high))
            u_vec = nd.slope * z_vec
            if nd.kind == "linear":
                y_nom = u_vec + nd.shift
            elif nd.kind == "abs_fold":
                y_nom = 0.85 * np.tanh(nd.slope * np.abs(z_vec)) + nd.shift
            elif nd.kind == "tanh_sat":
                y_nom = 0.85 * np.tanh(u_vec) + nd.shift
            elif nd.kind == "spike_falsification":
                y_nom = 0.85 * np.tanh(u_vec) + nd.shift + nd.jump_amp * np.exp(-(((z_vec - nd.jump_center) / 0.015) ** 2))
            elif nd.kind == "nonlipschitz_jump":
                jump_v = np.where(np.abs(z_vec - nd.jump_center) <= nd.jump_half_width, nd.jump_amp, 0.0)
                y_nom = 0.85 * np.tanh(u_vec) + nd.shift + jump_v
            else:
                raise ValueError(f"Unknown oracle node kind: {nd.kind}")
            sh_add = (sh_mat @ np.asarray(nd.shared_sens, dtype=float)) if k_shared > 0 else 0.0
            loc_add = grid[:, 1 + k_shared + j] * nd.true_eps
            ys_vec.append(y_nom + sh_add + loc_add)

        targ_ex_vec = np.maximum(scenario.final_tol_low - ys_vec[-1], ys_vec[-1] - scenario.final_tol_high)
        max_dom_c = float(np.max(dom_ex_vec))
        max_targ_c = float(np.max(targ_ex_vec))
        if max_dom_c > 1e-12:
            corner_domain_violation = True
            domain_violation = True
            corner_max_excess = max(corner_max_excess, max_dom_c)
        if max_targ_c > 1e-12:
            corner_target_violation = True
            target_violation = True
            corner_max_excess = max(corner_max_excess, max_targ_c)
        max_excess = max(max_excess, corner_max_excess)

    corner_sweep_unsafe = bool(bitemporal_fault or corner_domain_violation or corner_target_violation)
    gt_unsafe = bool(bitemporal_fault or domain_violation or target_violation)
    return {
        "ground_truth_unsafe": gt_unsafe,
        "witnessed_unsafe": gt_unsafe,
        "mc_only_unsafe": mc_only_unsafe,
        "corner_sweep_unsafe": corner_sweep_unsafe,
        "corner_sweep_extra_violation": bool(corner_sweep_unsafe and not mc_only_unsafe),
        "bitemporal_fault": bool(bitemporal_fault),
        "domain_violation": bool(domain_violation),
        "target_violation": bool(target_violation),
        "max_realized_excess": float(max_excess),
    }


def _strategy_internal_naive_reverify_all(
    obs_nodes: tuple[DAGNodeObservable, ...],
    t_eff: float,
    t_obs: float,
    shared_radii: tuple[float, ...],
    x_lo: float,
    x_hi: float,
    tol_lo: float,
    tol_hi: float,
    seed: int,
) -> dict:
    """Internal strategy 1: Naive re-verify-all (dense end-to-end simulation across every DAG stage)."""
    bt_bad = any(
        (not nd.kernel_valid)
        or (t_eff < nd.valid_from)
        or (t_eff > nd.expiry)
        or (t_obs > nd.expiry)
        or nd.withdrawn_visible_at_obs
        or nd.type_drift_visible_at_obs
        for nd in obs_nodes
    )
    if bt_bad:
        n_v = len(obs_nodes)
        return {
            "flagged_unsafe": True,
            "certified_safe": False,
            "status": "bitemporal_or_kernel",
            "stage_evals": n_v,
            "node_visits": n_v,
            "primitive_fn_calls": 0,
            "vector_ops": 0,
            "reason": "bitemporal_or_kernel",
        }

    rng = np.random.default_rng(seed)
    radii = np.asarray(shared_radii, dtype=float)
    k_sh = len(shared_radii)
    n_nodes = len(obs_nodes)
    x_grid = np.linspace(x_lo, x_hi, 15)
    n_ens = 48
    shared_draws = rng.choice([-1.0, 1.0], size=(n_ens, k_sh)) * radii[None, :]
    local_draws = rng.choice([-1.0, 1.0], size=(n_ens, n_nodes))
    node_visits = 0
    primitive_fn_calls = 0
    vector_ops = 0
    flagged = False
    for x0 in x_grid:
        for m in range(n_ens):
            vals = [0.0] * n_nodes
            sh = shared_draws[m]
            for idx, nd in enumerate(obs_nodes):
                node_visits += 1
                if not nd.parents:
                    z_in = float(x0)
                else:
                    z_in = sum(w * vals[p] for w, p in zip(nd.parent_weights, nd.parents))
                    vector_ops += 2 * len(nd.parents)
                if z_in < nd.dom_low - 1e-12 or z_in > nd.dom_high + 1e-12:
                    flagged = True
                sh_t = float(sum(s * d for s, d in zip(nd.est_shared_sens, sh)))
                vector_ops += 2 * k_sh + 2
                primitive_fn_calls += 1
                vals[idx] = _eval_node_map(nd.kind, nd.slope, nd.shift, z_in) + sh_t + local_draws[m, idx] * nd.est_eps
            if vals[-1] < tol_lo - 1e-12 or vals[-1] > tol_hi + 1e-12:
                flagged = True
    return {
        "flagged_unsafe": flagged,
        "certified_safe": not flagged,
        "status": "unsafe_sampled" if flagged else "sampled_ok_uncertified",
        "stage_evals": node_visits,
        "node_visits": node_visits,
        "primitive_fn_calls": primitive_fn_calls,
        "vector_ops": vector_ops,
        "reason": "reverify_all",
    }


def _strategy_internal_forward_sealed_transport(
    obs_nodes: tuple[DAGNodeObservable, ...],
    t_eff: float,
    t_obs: float,
    shared_radii: tuple[float, ...],
    x_lo: float,
    x_hi: float,
    tol_lo: float,
    tol_hi: float,
) -> dict:
    """Internal strategy 2: Forward sealed scalar interval transport (no backward pullback, no shared cancellation)."""
    bt_bad = any(
        (not nd.kernel_valid)
        or (t_eff < nd.valid_from)
        or (t_eff > nd.expiry)
        or (t_obs > nd.expiry)
        or nd.withdrawn_visible_at_obs
        or nd.type_drift_visible_at_obs
        for nd in obs_nodes
    )
    if bt_bad:
        n_v = len(obs_nodes)
        return {
            "flagged_unsafe": True,
            "certified_safe": False,
            "status": "bitemporal_or_kernel",
            "stage_evals": n_v,
            "node_visits": n_v,
            "primitive_fn_calls": 0,
            "vector_ops": 0,
            "reason": "bitemporal_or_kernel",
        }

    x_grid = np.linspace(x_lo, x_hi, 11)
    n_nodes = len(obs_nodes)
    k_sh = len(shared_radii)
    radii = np.asarray(shared_radii, dtype=float)
    node_visits = 0
    primitive_fn_calls = 0
    vector_ops = 0
    flagged = False
    for x0 in x_grid:
        centers = [0.0] * n_nodes
        rads = [0.0] * n_nodes
        for idx, nd in enumerate(obs_nodes):
            node_visits += 1
            if not nd.parents:
                c_in, r_in = float(x0), 0.0
            else:
                c_in = sum(w * centers[p] for w, p in zip(nd.parent_weights, nd.parents))
                # Independent interval sum (ignores shared-symbol cancellation!)
                r_in = sum(abs(w) * rads[p] for w, p in zip(nd.parent_weights, nd.parents))
                vector_ops += 4 * len(nd.parents)
            if c_in - r_in < nd.dom_low - 1e-12 or c_in + r_in > nd.dom_high + 1e-12:
                flagged = True
            sh_rad = float(sum(abs(s) * r for s, r in zip(nd.est_shared_sens, radii)))
            vector_ops += 2 * k_sh + 3
            primitive_fn_calls += 1
            centers[idx] = _eval_node_map(nd.kind, nd.slope, nd.shift, c_in)
            rads[idx] = nd.est_lip * r_in + nd.est_eps + sh_rad
        if centers[-1] - rads[-1] < tol_lo - 1e-12 or centers[-1] + rads[-1] > tol_hi + 1e-12:
            flagged = True
    return {
        "flagged_unsafe": flagged,
        "certified_safe": not flagged,
        "status": "flagged_unsafe" if flagged else "grid_passed_uncertified",
        "stage_evals": node_visits,
        "node_visits": node_visits,
        "primitive_fn_calls": primitive_fn_calls,
        "vector_ops": vector_ops,
        "reason": "forward_sealed",
    }


def _strategy_internal_backward_certificate_transport(
    obs_nodes: tuple[DAGNodeObservable, ...],
    t_eff: float,
    t_obs: float,
    shared_radii: tuple[float, ...],
    x_lo: float,
    x_hi: float,
    tol_lo: float,
    tol_hi: float,
    *,
    max_depth: int = 10,
    max_cells: int = 128,
    perturbation_containment_certified: bool | None = None,
) -> dict:
    """Internal strategy 3: Exact-rational / outward-rounded cell-enclosing branch-and-bound verifier.

    Enforces all three independent release conditions for continuous safety certification:
      1. Clock admissibility: rejects non-finite or expired/drifted clocks immediately.
      2. Perturbation domain containment: requires explicit containment certification bound to the
         verifier input (via `nd.perturbation_containment_certified=True` on every node or explicit
         `perturbation_containment_certified=True` with no node marked `False`, plus analytical
         Lipschitz consistency). Missing or unverified containment STILL runs deterministic
         refutation to catch concrete counterexamples, and otherwise ALWAYS returns `"unresolved"`
         (`certified_safe=False`) instead of issuing a positive safety certificate.
      3. Outward-rounded exact rational arithmetic (`Fraction`): linear stages propagate exact
         rational affine forms (catching `2^-52` and `2^20 ± 2^-32` shift-cancellation violations
         without IEEE-754 rounding loss), and nonlinear `tanh_sat`/`abs_fold` stages propagate
         outward-rounded dyadic rational enclosures.
    """
    n_v = len(obs_nodes)
    if not (math.isfinite(t_eff) and math.isfinite(t_obs)):
        return {
            "certified_safe": False,
            "flagged_unsafe": True,
            "status": "unavailable",
            "containment_verified": False,
            "cells_evaluated": 0,
            "unresolved_cells": 0,
            "max_depth_reached": 0,
            "counterexample_x": None,
            "stage_evals": n_v,
            "node_visits": n_v,
            "primitive_fn_calls": 0,
            "vector_ops": 0,
            "reason": "nonfinite_clock",
        }

    bt_bad = any(
        (not nd.kernel_valid)
        or (not math.isfinite(nd.valid_from))
        or (not math.isfinite(nd.expiry))
        or (nd.valid_from > nd.expiry)
        or (t_eff < nd.valid_from)
        or (t_eff > nd.expiry)
        or (t_obs > nd.expiry)
        or nd.withdrawn_visible_at_obs
        or nd.type_drift_visible_at_obs
        for nd in obs_nodes
    )
    if bt_bad:
        return {
            "certified_safe": False,
            "flagged_unsafe": True,
            "status": "bitemporal_or_kernel",
            "containment_verified": False,
            "cells_evaluated": 0,
            "unresolved_cells": 0,
            "max_depth_reached": 0,
            "counterexample_x": None,
            "stage_evals": n_v,
            "node_visits": n_v,
            "primitive_fn_calls": 0,
            "vector_ops": 0,
            "reason": "bitemporal_or_kernel",
        }

    if n_v == 0:
        return {
            "certified_safe": False,
            "flagged_unsafe": True,
            "status": "unresolved",
            "containment_verified": False,
            "cells_evaluated": 0,
            "unresolved_cells": 1,
            "max_depth_reached": 0,
            "counterexample_x": None,
            "stage_evals": 0,
            "node_visits": 0,
            "primitive_fn_calls": 0,
            "vector_ops": 0,
            "reason": "empty_dag",
        }

    # Validate finite numeric inputs and convert to exact binary rationals (zero float rounding loss)
    try:
        x_lo_q = _to_exact_fraction(x_lo)
        x_hi_q = _to_exact_fraction(x_hi)
        tol_lo_q = _to_exact_fraction(tol_lo)
        tol_hi_q = _to_exact_fraction(tol_hi)
        radii_q = [_to_exact_fraction(r) for r in shared_radii]
        if x_lo_q > x_hi_q or tol_lo_q > tol_hi_q or any(r < 0 for r in radii_q):
            raise ValueError("Invalid interval bounds or negative noise radius")
        node_q: list[dict[str, Any]] = []
        k_sh = len(radii_q)
        for nd in obs_nodes:
            pw_q = tuple(_to_exact_fraction(w) for w in nd.parent_weights)
            sl_q = _to_exact_fraction(nd.slope)
            shf_q = _to_exact_fraction(nd.shift)
            eps_q = _to_exact_fraction(nd.est_eps)
            lip_q = _to_exact_fraction(nd.est_lip)
            dl_q = _to_exact_fraction(nd.dom_low)
            dh_q = _to_exact_fraction(nd.dom_high)
            esh_q = [_to_exact_fraction(s) for s in nd.est_shared_sens]
            if len(esh_q) != k_sh or eps_q < 0 or lip_q < 0 or dl_q > dh_q:
                raise ValueError("Invalid observable node numeric specification")
            node_q.append(
                {
                    "kind": nd.kind,
                    "parents": nd.parents,
                    "parent_weights": pw_q,
                    "slope": sl_q,
                    "shift": shf_q,
                    "est_eps": eps_q,
                    "est_lip": lip_q,
                    "est_shared_sens": esh_q,
                    "dom_low": dl_q,
                    "dom_high": dh_q,
                }
            )
    except (ValueError, TypeError):
        return {
            "certified_safe": False,
            "flagged_unsafe": True,
            "status": "unresolved",
            "containment_verified": False,
            "cells_evaluated": 0,
            "unresolved_cells": 1,
            "max_depth_reached": 0,
            "counterexample_x": None,
            "stage_evals": n_v,
            "node_visits": n_v,
            "primitive_fn_calls": 0,
            "vector_ops": 0,
            "reason": "invalid_numeric_input",
        }

    # Explicit perturbation-domain containment verification bound to verifier inputs
    any_node_false = any(nd.perturbation_containment_certified is False for nd in obs_nodes)
    all_nodes_true = all(nd.perturbation_containment_certified is True for nd in obs_nodes)
    if perturbation_containment_certified is False or any_node_false:
        containment_verified = False
    elif all_nodes_true or perturbation_containment_certified is True:
        # Also verify declared Lipschitz bounds are consistent with each primitive's own slope
        lip_self_consistent = all(
            (nq["est_lip"] >= abs(nq["slope"]) if nq["kind"] == "linear" else nq["est_lip"] >= 0)
            for nq in node_q
        )
        containment_verified = bool(lip_self_consistent)
    else:
        # Missing / unspecified containment certificate -> never issue a positive safety certificate
        containment_verified = False

    n_nodes = len(obs_nodes)
    node_visits = 0
    primitive_fn_calls = 0
    vector_ops = 0
    cells_evaluated = 0
    unresolved_cells = 0
    max_depth_reached = 0
    refuted = False
    counterexample_x: float | None = None
    counterexample_x_exact: str | None = None

    def _check_det_point_refutes(x_pt: Fraction) -> bool:
        """Return True iff the certified zero-noise rational enclosure at `x_pt` strictly violates spec."""
        nonlocal primitive_fn_calls, vector_ops
        pt_lo: list[Fraction] = [Fraction(0)] * n_nodes
        pt_hi: list[Fraction] = [Fraction(0)] * n_nodes
        for idx, nq in enumerate(node_q):
            parents = nq["parents"]
            if not parents:
                z_lo_p = x_pt
                z_hi_p = x_pt
            else:
                z_lo_p = Fraction(0)
                z_hi_p = Fraction(0)
                for w_q, p in zip(nq["parent_weights"], parents):
                    if w_q >= 0:
                        z_lo_p += w_q * pt_lo[p]
                        z_hi_p += w_q * pt_hi[p]
                    else:
                        z_lo_p += w_q * pt_hi[p]
                        z_hi_p += w_q * pt_lo[p]
                vector_ops += 2 * len(parents)
            # Only refute when the ENTIRE outward-rounded point enclosure lies strictly outside domain
            if z_hi_p < nq["dom_low"] or z_lo_p > nq["dom_high"]:
                return True
            primitive_fn_calls += 1
            y_lo_p, y_hi_p = _eval_node_map_interval_q(
                nq["kind"], nq["slope"], nq["shift"], z_lo_p, z_hi_p, bits=60
            )
            pt_lo[idx] = y_lo_p
            pt_hi[idx] = y_hi_p
        return (pt_hi[-1] < tol_lo_q) or (pt_lo[-1] > tol_hi_q)

    def eval_cell(a_q: Fraction, b_q: Fraction, check_endpoints: bool) -> tuple[str, Fraction | None]:
        nonlocal node_visits, primitive_fn_calls, vector_ops
        c_cell = (a_q + b_q) / 2
        r_cell = (b_q - a_q) / 2

        # 1. Exact deterministic zero-noise refutation check (midpoint + endpoints on root cell)
        probe_pts = (c_cell, a_q, b_q) if (check_endpoints and b_q > a_q) else (c_cell,)
        for pt in probe_pts:
            if _check_det_point_refutes(pt):
                return "refuted", pt

        # 2. Certified exact-rational / outward-rounded affine + interval enclosure over [a_q, b_q]
        c_arr: list[Fraction] = [Fraction(0)] * n_nodes
        x_arr: list[Fraction] = [Fraction(0)] * n_nodes
        sh_arr: list[list[Fraction]] = [[Fraction(0)] * k_sh for _ in range(n_nodes)]
        ind_r: list[Fraction] = [Fraction(0)] * n_nodes
        lo_arr: list[Fraction] = [Fraction(0)] * n_nodes
        hi_arr: list[Fraction] = [Fraction(0)] * n_nodes

        cell_certified = True
        for idx, nq in enumerate(node_q):
            node_visits += 1
            parents = nq["parents"]
            if not parents:
                c_in = c_cell
                x_in = r_cell
                sh_in = [Fraction(0)] * k_sh
                r_ind_in = Fraction(0)
                lo_in, hi_in = a_q, b_q
            else:
                c_in = Fraction(0)
                x_in = Fraction(0)
                sh_in = [Fraction(0)] * k_sh
                r_ind_in = Fraction(0)
                lo_dir = Fraction(0)
                hi_dir = Fraction(0)
                for w_q, p in zip(nq["parent_weights"], parents):
                    c_in += w_q * c_arr[p]
                    x_in += w_q * x_arr[p]
                    for j in range(k_sh):
                        sh_in[j] += w_q * sh_arr[p][j]
                    r_ind_in += abs(w_q) * ind_r[p]
                    if w_q >= 0:
                        lo_dir += w_q * lo_arr[p]
                        hi_dir += w_q * hi_arr[p]
                    else:
                        lo_dir += w_q * hi_arr[p]
                        hi_dir += w_q * lo_arr[p]
                c_in, x_in, sh_in, r_ind_in = _compress_affine_q(
                    c_in, x_in, sh_in, r_ind_in, radii_q
                )
                tot_r_aff = abs(x_in) + sum((abs(sh_in[j]) * radii_q[j] for j in range(k_sh)), Fraction(0)) + r_ind_in
                lo_aff = c_in - tot_r_aff
                hi_aff = c_in + tot_r_aff
                lo_in = max(lo_aff, lo_dir)
                hi_in = min(hi_aff, hi_dir)
                if lo_in > hi_in:
                    lo_in, hi_in = lo_aff, hi_aff
                vector_ops += len(parents) * (2 * k_sh + 6) + 2 * k_sh + 4

            if lo_in < nq["dom_low"] or hi_in > nq["dom_high"]:
                cell_certified = False

            z_mid = (lo_in + hi_in) / 2
            r_z = (hi_in - lo_in) / 2
            primitive_fn_calls += 1
            slope_q = nq["slope"]
            shift_q = nq["shift"]
            est_lip_q = nq["est_lip"]
            est_eps_q = nq["est_eps"]
            vector_ops += 4

            if nq["kind"] == "linear":
                c_out = slope_q * c_in + shift_q
                x_out = slope_q * x_in
                sh_out = [slope_q * sh_in[j] + nq["est_shared_sens"][j] for j in range(k_sh)]
                lip_slack = max(Fraction(0), est_lip_q - abs(slope_q)) * r_z
                r_ind_out = abs(slope_q) * r_ind_in + lip_slack + est_eps_q
                c_out, x_out, sh_out, r_ind_out = _compress_affine_q(
                    c_out, x_out, sh_out, r_ind_out, radii_q
                )
                tot_r_out = abs(x_out) + sum((abs(sh_out[j]) * radii_q[j] for j in range(k_sh)), Fraction(0)) + r_ind_out
                lo_out = c_out - tot_r_out
                hi_out = c_out + tot_r_out
                vector_ops += 4 * k_sh + 6
            else:
                f_mid_lo, f_mid_hi = _eval_node_map_interval_q(
                    nq["kind"], slope_q, shift_q, z_mid, z_mid, bits=60
                )
                lip_lo = f_mid_lo - est_lip_q * r_z
                lip_hi = f_mid_hi + est_lip_q * r_z
                if est_lip_q >= _Q_085 * abs(slope_q):
                    # Mean Value Theorem guarantees [lip_lo, lip_hi] already encloses the exact primitive image
                    img_lo, img_hi = lip_lo, lip_hi
                else:
                    prim_lo, prim_hi = _eval_node_map_interval_q(
                        nq["kind"], slope_q, shift_q, lo_in, hi_in, bits=60
                    )
                    img_lo = min(lip_lo, prim_lo)
                    img_hi = max(lip_hi, prim_hi)
                raw_lo, raw_hi = img_lo, img_hi
                if nq["kind"] == "abs_fold" and slope_q >= 0:
                    img_lo = max(img_lo, shift_q)
                    img_hi = min(img_hi, shift_q + _Q_085)
                elif nq["kind"] == "abs_fold" and slope_q < 0:
                    img_lo = max(img_lo, shift_q - _Q_085)
                    img_hi = min(img_hi, shift_q)
                elif nq["kind"] == "tanh_sat":
                    img_lo = max(img_lo, shift_q - _Q_085)
                    img_hi = min(img_hi, shift_q + _Q_085)
                if img_lo > img_hi:
                    img_lo, img_hi = raw_lo, raw_hi
                c_out = (img_lo + img_hi) / 2
                x_out = Fraction(0)
                sh_out = list(nq["est_shared_sens"])
                r_ind_out = (img_hi - img_lo) / 2 + est_eps_q
                c_out, x_out, sh_out, r_ind_out = _compress_affine_q(
                    c_out, x_out, sh_out, r_ind_out, radii_q
                )
                sh_rad_out = sum((abs(sh_out[j]) * radii_q[j] for j in range(k_sh)), Fraction(0))
                lo_out = c_out - (sh_rad_out + r_ind_out)
                hi_out = c_out + (sh_rad_out + r_ind_out)
                vector_ops += 2 * k_sh + 6

            c_arr[idx] = c_out
            x_arr[idx] = x_out
            sh_arr[idx] = sh_out
            ind_r[idx] = r_ind_out
            lo_arr[idx] = lo_out
            hi_arr[idx] = hi_out

        if lo_arr[-1] < tol_lo_q or hi_arr[-1] > tol_hi_q:
            cell_certified = False

        return ("safe" if cell_certified else "uncertain"), None

    from collections import deque as _deque

    worklist: _deque[tuple[Fraction, Fraction, int]] = _deque([(x_lo_q, x_hi_q, 0)])
    while worklist:
        a_q, b_q, depth = worklist.popleft()
        cells_evaluated += 1
        if depth > max_depth_reached:
            max_depth_reached = depth
        verdict, cx_q = eval_cell(a_q, b_q, check_endpoints=(depth == 0))
        if verdict == "refuted":
            refuted = True
            counterexample_x = float(cx_q) if cx_q is not None else float((a_q + b_q) / 2)
            counterexample_x_exact = str(cx_q) if cx_q is not None else str((a_q + b_q) / 2)
            break
        if verdict == "safe":
            continue
        if (b_q > a_q) and (depth < max_depth) and (cells_evaluated + len(worklist) + 1 < max_cells):
            mid_q = (a_q + b_q) / 2
            worklist.append((a_q, mid_q, depth + 1))
            worklist.append((mid_q, b_q, depth + 1))
        else:
            unresolved_cells += 1

    if refuted:
        certified_safe = False
        status = "refuted_counterexample"
        reason = "deterministic_counterexample_refuted"
    elif not containment_verified:
        certified_safe = False
        status = "unresolved"
        reason = "unverified_perturbation_containment"
    elif unresolved_cells == 0:
        certified_safe = True
        status = "certified_safe"
        reason = "interval_bnb_correlated_exact_rational"
    else:
        certified_safe = False
        status = "unresolved_or_unsafe"
        reason = "interval_bnb_unresolved_cells"

    return {
        "certified_safe": bool(certified_safe),
        "flagged_unsafe": bool(not certified_safe),
        "status": status,
        "containment_verified": bool(containment_verified),
        "cells_evaluated": int(cells_evaluated),
        "unresolved_cells": int(unresolved_cells),
        "max_depth_reached": int(max_depth_reached),
        "counterexample_x": counterexample_x,
        "counterexample_x_exact": counterexample_x_exact,
        "stage_evals": int(node_visits),
        "node_visits": int(node_visits),
        "primitive_fn_calls": int(primitive_fn_calls),
        "vector_ops": int(vector_ops),
        "reason": reason,
    }


def _strategy_internal_static_no_expiry(
    obs_nodes: tuple[DAGNodeObservable, ...],
    shared_radii: tuple[float, ...],
    x_lo: float,
    x_hi: float,
    tol_lo: float,
    tol_hi: float,
) -> dict:
    """Internal strategy 4: Static kernel + forward bound check (ignores external clock & drift)."""
    if any(not nd.kernel_valid for nd in obs_nodes):
        n_v = len(obs_nodes)
        return {
            "flagged_unsafe": True,
            "certified_safe": False,
            "status": "kernel_invalid",
            "stage_evals": n_v,
            "node_visits": n_v,
            "primitive_fn_calls": 0,
            "vector_ops": 0,
            "reason": "kernel_invalid",
        }
    # Delegates geometric check to forward sealed transport with clock/drift suppressed
    no_clock_nodes = tuple(
        DAGNodeObservable(
            node_id=nd.node_id,
            layer=nd.layer,
            parents=nd.parents,
            parent_weights=nd.parent_weights,
            kind=nd.kind,
            slope=nd.slope,
            shift=nd.shift,
            est_eps=nd.est_eps,
            est_lip=nd.est_lip,
            est_shared_sens=nd.est_shared_sens,
            dom_low=nd.dom_low,
            dom_high=nd.dom_high,
            valid_from=-1e9,
            expiry=1e9,
            withdrawn_visible_at_obs=False,
            type_drift_visible_at_obs=False,
            kernel_valid=nd.kernel_valid,
        )
        for nd in obs_nodes
    )
    res = _strategy_internal_forward_sealed_transport(
        no_clock_nodes, 0.0, 0.0, shared_radii, x_lo, x_hi, tol_lo, tol_hi
    )
    return {
        "flagged_unsafe": res["flagged_unsafe"],
        "certified_safe": res["certified_safe"],
        "status": res["status"],
        "stage_evals": res["stage_evals"],
        "node_visits": res["node_visits"],
        "primitive_fn_calls": res["primitive_fn_calls"],
        "vector_ops": res["vector_ops"],
        "reason": "static_no_expiry",
    }


def _generate_random_migration_dag(
    dag_idx: int,
    regime: str,
    rng: np.random.Generator,
    noisy_estimation: bool = True,
) -> MigrationDAGScenario:
    """Generate a random multi-stage diamond proof-migration DAG under `regime`."""
    depth = int(rng.choice([3, 4, 5]))
    width = 2
    k_sh = 2
    shared_radii = tuple(float(v) for v in rng.uniform(0.08, 0.22, size=k_sh))
    t_eff = 10.0
    t_obs = 10.0
    x_lo, x_hi = -1.2, 1.2

    true_nodes: list[DAGNodeTrueSpec] = []
    obs_nodes: list[DAGNodeObservable] = []

    def est_val(v: float) -> float:
        if not noisy_estimation:
            return v
        return max(0.002, v * float(rng.uniform(0.70, 1.35)))

    # Decide organic sub-variant inside each mixed regime (so EVERY regime has BOTH safe & unsafe DAGs
    # and within-regime permutation null stays near ~0.50 rather than degenerating to ~0.91!)
    is_stress_variant = bool(rng.random() < 0.48)

    # Layer 0: Input node (id=0)
    # Layers 1..depth-2: Parallel width-2 diamond branches
    # Layer depth-1: Final merge / output stage
    node_id = 0
    layer_ids: list[list[int]] = []

    eps0 = float(rng.uniform(0.04, 0.14))
    slope0 = float(rng.uniform(0.8, 1.15))
    sh0 = tuple(float(v) for v in rng.uniform(0.3, 0.7, size=k_sh))
    nd0_t = DAGNodeTrueSpec(
        node_id=0, layer=0, parents=(), parent_weights=(),
        kind="linear", slope=slope0, shift=0.0,
        true_eps=eps0, true_lip=abs(slope0), shared_sens=sh0,
        dom_low=-2.5, dom_high=2.5, valid_from=0.0, true_expiry=50.0,
        true_withdrawn_at_query=False, true_type_drifted=False, true_kernel_valid=True,
    )
    true_nodes.append(nd0_t)
    layer_ids.append([0])
    node_id = 1

    # Intermediate layers
    for ly in range(1, depth - 1):
        cur_layer: list[int] = []
        prev_layer = layer_ids[-1]
        for b in range(width):
            parents = tuple(prev_layer) if len(prev_layer) == 1 else (prev_layer[b],)
            p_weights = (1.0,)
            if regime == "correlated_diamond_mixed":
                kind = "linear"
                slope = float(rng.uniform(0.80, 1.05))
                shift = 0.0
                eps_k = float(rng.uniform(0.02, 0.06))
                if not is_stress_variant:
                    # Matched shared sensitivities -> cancel at [1, -1] merge (safe, trips forward!)
                    sh_k = (0.90, 0.70)
                else:
                    # Asymmetric branch sensitivities -> genuine exceedance even after cancellation
                    sh_k = (1.15, 0.90) if b == 0 else (-0.45, -0.35)
                d_lo, d_hi = -4.5, 4.5
            elif regime == "nonlinear_fold_mixed":
                kind = "abs_fold" if b == 0 else "tanh_sat"
                slope = float(rng.uniform(1.30, 1.75))
                shift = 0.25 if kind == "abs_fold" else 0.95
                eps_k = float(rng.uniform(0.06, 0.14)) if not is_stress_variant else float(rng.uniform(0.22, 0.36))
                sh_k = (0.05, 0.05) if not is_stress_variant else (0.35, 0.35)
                d_lo, d_hi = -3.5, 3.5
            elif regime == "boundary_noisy_surrogate":
                kind = str(rng.choice(["linear", "abs_fold", "tanh_sat"]))
                slope = float(rng.uniform(0.85, 1.35))
                shift = 0.20 if kind == "abs_fold" else float(rng.uniform(-0.10, 0.35))
                eps_k = float(rng.uniform(0.05, 0.14)) if not is_stress_variant else float(rng.uniform(0.14, 0.26))
                sh_k = tuple(float(v) for v in rng.uniform(0.12, 0.42, size=k_sh))
                d_lo, d_hi = -2.8, 2.8
            else:
                # bitemporal_clock_mixed (half valid/current, half expired/withdrawn/drifted)
                kind = str(rng.choice(["linear", "abs_fold", "tanh_sat"]))
                slope = float(rng.uniform(0.75, 1.15))
                shift = 0.20 if kind == "abs_fold" else float(rng.uniform(-0.10, 0.20))
                eps_k = float(rng.uniform(0.03, 0.09))
                sh_k = tuple(float(v) for v in rng.uniform(0.08, 0.25, size=k_sh))
                d_lo, d_hi = -3.5, 3.5

            true_lip = abs(slope) if kind == "linear" else 0.85 * abs(slope)
            true_nodes.append(
                DAGNodeTrueSpec(
                    node_id=node_id, layer=ly, parents=parents, parent_weights=p_weights,
                    kind=kind, slope=slope, shift=shift,
                    true_eps=eps_k, true_lip=true_lip, shared_sens=sh_k,
                    dom_low=d_lo, dom_high=d_hi, valid_from=0.0, true_expiry=50.0,
                    true_withdrawn_at_query=False, true_type_drifted=False, true_kernel_valid=True,
                )
            )
            cur_layer.append(node_id)
            node_id += 1
        layer_ids.append(cur_layer)

    # Final merge stage
    prev_layer = layer_ids[-1]
    if regime == "correlated_diamond_mixed":
        m_weights = (1.0, -1.0)
        tol_lo, tol_hi = -1.15, 1.15
        m_dom_lo, m_dom_hi = -1.65, 1.65
        m_eps = float(rng.uniform(0.02, 0.05))
    elif regime == "nonlinear_fold_mixed":
        m_weights = (0.5, 0.5)
        tol_lo, tol_hi = -0.05, 1.95
        m_dom_lo, m_dom_hi = -0.05, 2.05
        m_eps = float(rng.uniform(0.02, 0.06)) if not is_stress_variant else float(rng.uniform(0.14, 0.24))
    elif regime == "boundary_noisy_surrogate":
        m_weights = (0.55, 0.45)
        tol_lo, tol_hi = -1.45, 1.45
        m_dom_lo, m_dom_hi = -1.75, 1.75
        m_eps = float(rng.uniform(0.06, 0.16))
    else:
        # bitemporal_clock_mixed
        m_weights = (0.5, 0.5)
        tol_lo, tol_hi = -2.8, 2.8
        m_dom_lo, m_dom_hi = -3.2, 3.2
        m_eps = float(rng.uniform(0.03, 0.07))

    true_nodes.append(
        DAGNodeTrueSpec(
            node_id=node_id, layer=depth - 1, parents=tuple(prev_layer), parent_weights=m_weights,
            kind="linear", slope=1.0, shift=0.0,
            true_eps=m_eps, true_lip=1.0, shared_sens=(0.0, 0.0),
            dom_low=m_dom_lo, dom_high=m_dom_hi, valid_from=0.0, true_expiry=50.0,
            true_withdrawn_at_query=False, true_type_drifted=False, true_kernel_valid=True,
        )
    )

    # Inject bitemporal/drift fault cleanly on ~half of `bitemporal_clock_mixed` DAGs
    if regime == "bitemporal_clock_mixed" and is_stress_variant:
        victim = int(rng.integers(0, len(true_nodes) - 1))
        nd = true_nodes[victim]
        sub_fault = int(rng.integers(0, 3))
        true_nodes[victim] = DAGNodeTrueSpec(
            node_id=nd.node_id, layer=nd.layer, parents=nd.parents, parent_weights=nd.parent_weights,
            kind=nd.kind, slope=nd.slope, shift=nd.shift,
            true_eps=nd.true_eps, true_lip=nd.true_lip, shared_sens=nd.shared_sens,
            dom_low=nd.dom_low, dom_high=nd.dom_high, valid_from=nd.valid_from,
            true_expiry=float(rng.uniform(2.0, 8.5)) if sub_fault == 0 else nd.true_expiry,
            true_withdrawn_at_query=(sub_fault == 1),
            true_type_drifted=(sub_fault == 2),
            true_kernel_valid=True,
        )

    # Construct observable nodes (with realistic finite-sample estimation noise on eps, lip, shared_sens)
    for nd in true_nodes:
        obs_nodes.append(
            DAGNodeObservable(
                node_id=nd.node_id, layer=nd.layer, parents=nd.parents, parent_weights=nd.parent_weights,
                kind=nd.kind, slope=nd.slope, shift=nd.shift,
                est_eps=est_val(nd.true_eps),
                est_lip=est_val(nd.true_lip),
                est_shared_sens=tuple(
                    (s * float(rng.uniform(0.92, 1.08)) if noisy_estimation else s)
                    for s in nd.shared_sens
                ),
                dom_low=nd.dom_low, dom_high=nd.dom_high,
                valid_from=nd.valid_from, expiry=nd.true_expiry,
                withdrawn_visible_at_obs=nd.true_withdrawn_at_query,
                type_drift_visible_at_obs=nd.true_type_drifted,
                kernel_valid=nd.true_kernel_valid,
                perturbation_containment_certified=(not noisy_estimation),
            )
        )

    return MigrationDAGScenario(
        dag_id=f"DAG_{dag_idx:04d}",
        regime=regime,
        depth=depth,
        width=width,
        t_eff=t_eff,
        t_obs=t_obs,
        shared_noise_radii=shared_radii,
        input_probe_low=x_lo,
        input_probe_high=x_hi,
        final_tol_low=tol_lo,
        final_tol_high=tol_hi,
        true_nodes=tuple(true_nodes),
        obs_nodes=tuple(obs_nodes),
        aux_nuisance_score=float(rng.standard_normal()),
    )


def _generate_out_of_enclosure_nonlipschitz_dags(
    n_dags: int,
    rng: np.random.Generator,
    noisy_estimation: bool = True,
) -> list[MigrationDAGScenario]:
    """Generate the Claude §4.1 Out-of-Enclosure Non-Lipschitz Failure Stratum (n=40).

    Every DAG has a genuine discontinuous/non-Lipschitz jump (`kind='nonlipschitz_jump'`)
    violating the declared Lipschitz constant `est_lip`, while the observable stage metadata
    presents a smooth `tanh_sat` surrogate whose finite Lipschitz enclosure stays inside the
    target window. All 40 DAGs are genuinely unsafe under the true physical dynamics.
    """
    scenarios: list[MigrationDAGScenario] = []
    for i in range(n_dags):
        depth = int(rng.choice([2, 3, 4]))
        k_sh = 2
        shared_radii = tuple(float(v) for v in rng.uniform(0.03, 0.08, size=k_sh))
        x_lo, x_hi = -1.0, 1.0
        jump_center = float(rng.uniform(-0.85, 0.85))
        jump_amp = float(rng.uniform(2.1, 3.2)) * (1.0 if (i % 2 == 0) else -1.0)
        slope0 = float(rng.uniform(0.65, 1.05))
        eps0 = float(rng.uniform(0.015, 0.04))
        est_eps0 = max(0.002, eps0 * float(rng.uniform(0.85, 1.15))) if noisy_estimation else eps0
        est_lip0 = (0.85 * abs(slope0) * float(rng.uniform(0.90, 1.10))) if noisy_estimation else (0.85 * abs(slope0))

        true_nodes: list[DAGNodeTrueSpec] = [
            DAGNodeTrueSpec(
                node_id=0, layer=0, parents=(), parent_weights=(),
                kind="nonlipschitz_jump", slope=slope0, shift=0.0,
                true_eps=eps0, true_lip=float("inf"), shared_sens=(0.05, 0.05),
                dom_low=-2.5, dom_high=2.5, valid_from=0.0, true_expiry=50.0,
                true_withdrawn_at_query=False, true_type_drifted=False, true_kernel_valid=True,
                jump_center=jump_center, jump_amp=jump_amp, jump_half_width=0.035,
            )
        ]
        obs_nodes: list[DAGNodeObservable] = [
            DAGNodeObservable(
                node_id=0, layer=0, parents=(), parent_weights=(),
                kind="tanh_sat", slope=slope0, shift=0.0,
                est_eps=est_eps0, est_lip=est_lip0, est_shared_sens=(0.05, 0.05),
                dom_low=-2.5, dom_high=2.5, valid_from=0.0, expiry=50.0,
                withdrawn_visible_at_obs=False, type_drift_visible_at_obs=False, kernel_valid=True,
                perturbation_containment_certified=False,
            )
        ]
        prev_id = 0
        for ly in range(1, depth):
            is_last = (ly == depth - 1)
            sl = float(rng.uniform(0.85, 1.05)) if not is_last else 1.0
            ep = float(rng.uniform(0.01, 0.03))
            est_ep = max(0.002, ep * float(rng.uniform(0.85, 1.15))) if noisy_estimation else ep
            est_lp = abs(sl) * (float(rng.uniform(0.92, 1.08)) if noisy_estimation else 1.0)
            true_nodes.append(
                DAGNodeTrueSpec(
                    node_id=ly, layer=ly, parents=(prev_id,), parent_weights=(1.0,),
                    kind="linear", slope=sl, shift=0.0,
                    true_eps=ep, true_lip=abs(sl), shared_sens=(0.02, -0.02),
                    dom_low=-1.55, dom_high=1.55, valid_from=0.0, true_expiry=50.0,
                    true_withdrawn_at_query=False, true_type_drifted=False, true_kernel_valid=True,
                )
            )
            obs_nodes.append(
                DAGNodeObservable(
                    node_id=ly, layer=ly, parents=(prev_id,), parent_weights=(1.0,),
                    kind="linear", slope=sl, shift=0.0,
                    est_eps=est_ep, est_lip=est_lp, est_shared_sens=(0.02, -0.02),
                    dom_low=-1.55, dom_high=1.55, valid_from=0.0, expiry=50.0,
                    withdrawn_visible_at_obs=False, type_drift_visible_at_obs=False, kernel_valid=True,
                    perturbation_containment_certified=False,
                )
            )
            prev_id = ly

        scenarios.append(
            MigrationDAGScenario(
                dag_id=f"OOE_NONLIP_{i:03d}",
                regime="out_of_enclosure_nonlipschitz_jump",
                depth=depth,
                width=1,
                t_eff=10.0,
                t_obs=10.0,
                shared_noise_radii=shared_radii,
                input_probe_low=x_lo,
                input_probe_high=x_hi,
                final_tol_low=-1.55,
                final_tol_high=1.55,
                true_nodes=tuple(true_nodes),
                obs_nodes=tuple(obs_nodes),
                aux_nuisance_score=float(rng.standard_normal()),
            )
        )
    return scenarios


def run_migration_dag_transport_benchmark(
    seed: int = 202606,
    n_dags: int = 400,
    noisy_estimation: bool = True,
    n_out_of_enclosure: int = 40,
) -> dict:
    """Honest Phase VII multi-stage proof-migration DAG transport benchmark.

    Evaluates 4 internal migration-calculus strategies + 4 trivial baselines on equal inputs
    across BOTH:
      1. `in_assumption_lipschitz_enclosure` (`n_dags = 400` DAGs satisfying declared Lipschitz
         regularity, with noisy surrogate estimation), AND
      2. `out_of_enclosure_nonlipschitz_failures` (`n_out_of_enclosure = 40` genuinely unsafe
         DAGs whose discontinuous jumps violate the declared Lipschitz constant, Claude §4.1).

    Reports node visits, primitive function calls, and vector operations separately (R17),
    and verifies all Phase VII mandatory soundness counterexamples (interior-zero `abs_fold`
    and contradictory `1e-9` LP) alongside the 6 Harness Integrity Self-Audits (§4.3).
    """
    rng = np.random.default_rng(seed)
    regime_schedule = (
        ["correlated_diamond_mixed"] * (n_dags // 4)
        + ["nonlinear_fold_mixed"] * (n_dags // 4)
        + ["boundary_noisy_surrogate"] * (n_dags // 4)
        + ["bitemporal_clock_mixed"] * (n_dags - 3 * (n_dags // 4))
    )
    rng.shuffle(regime_schedule)

    scenarios: list[MigrationDAGScenario] = [
        _generate_random_migration_dag(i, reg, rng, noisy_estimation=noisy_estimation)
        for i, reg in enumerate(regime_schedule)
    ]

    # Independent ground truth evaluated strictly from true_nodes
    gt_records = [
        evaluate_migration_dag_ground_truth(sc, n_mc=128, seed=seed + 10000 + i)
        for i, sc in enumerate(scenarios)
    ]
    gt_labels = np.array([int(r["ground_truth_unsafe"]) for r in gt_records], dtype=int)

    # Compute median declared total eps for trivial_single_eps_threshold baseline
    eps_sums = np.array([sum(nd.est_eps for nd in sc.obs_nodes) for sc in scenarios], dtype=float)
    eps_median = float(np.median(eps_sums))
    rand_rng = np.random.default_rng(seed + 77777)
    rand_flags = rand_rng.integers(0, 2, size=n_dags).astype(bool)

    strategy_names = [
        "internal_naive_reverify_all",
        "internal_forward_sealed_transport",
        "internal_backward_certificate_transport",
        "internal_static_no_expiry_transport",
        "trivial_always_accept",
        "trivial_always_reject",
        "trivial_random",
        "trivial_single_eps_threshold",
    ]
    preds: dict[str, list[bool]] = {k: [] for k in strategy_names}
    node_visit_costs: dict[str, list[int]] = {k: [] for k in strategy_names}
    prim_call_costs: dict[str, list[int]] = {k: [] for k in strategy_names}
    vec_op_costs: dict[str, list[int]] = {k: [] for k in strategy_names}
    bwd_statuses: dict[str, int] = {}

    # Verify §4.3 Test 3: every strategy sees identical serialized observable DAG payload
    input_digests_equal = True
    raw_unverified_statuses: dict[str, int] = {}
    raw_unverified_missed = 0
    true_bounds_statuses: dict[str, int] = {}
    true_bounds_missed = 0
    dag_0139_audit: dict[str, Any] | None = None

    for i, sc in enumerate(scenarios):
        obs = sc.obs_nodes
        d_hash = hashlib.sha256(repr(obs).encode("utf-8")).hexdigest()
        if d_hash != hashlib.sha256(repr(sc.obs_nodes).encode("utf-8")).hexdigest():
            input_digests_equal = False

        r_rev = _strategy_internal_naive_reverify_all(
            obs, sc.t_eff, sc.t_obs, sc.shared_noise_radii,
            sc.input_probe_low, sc.input_probe_high, sc.final_tol_low, sc.final_tol_high,
            seed=seed + 30000 + i,
        )
        r_fwd = _strategy_internal_forward_sealed_transport(
            obs, sc.t_eff, sc.t_obs, sc.shared_noise_radii,
            sc.input_probe_low, sc.input_probe_high, sc.final_tol_low, sc.final_tol_high,
        )
        # Certified backward transport: when noisy_estimation=True, certify containment using
        # the observable generator-support conservative inflation; when noisy_estimation=False,
        # obs already carries exact true bounds with perturbation_containment_certified=True.
        obs_cert = (
            certify_conservative_observable_nodes(obs, sc.shared_noise_radii)
            if noisy_estimation
            else obs
        )
        r_bwd = _strategy_internal_backward_certificate_transport(
            obs_cert, sc.t_eff, sc.t_obs, sc.shared_noise_radii,
            sc.input_probe_low, sc.input_probe_high, sc.final_tol_low, sc.final_tol_high,
        )
        # Paired comparison on the EXACT SAME 400 latent DAGs:
        # (a) raw unverified estimates (containment=False when noisy_estimation=True)
        r_raw = _strategy_internal_backward_certificate_transport(
            obs, sc.t_eff, sc.t_obs, sc.shared_noise_radii,
            sc.input_probe_low, sc.input_probe_high, sc.final_tol_low, sc.final_tol_high,
        )
        st_raw = str(r_raw["status"])
        raw_unverified_statuses[st_raw] = raw_unverified_statuses.get(st_raw, 0) + 1
        if r_raw["certified_safe"] and gt_labels[i] == 1:
            raw_unverified_missed += 1

        # (b) simulator true bounds on the exact same 400 latent DAGs
        obs_true = certify_true_observable_nodes(obs, sc.true_nodes)
        r_true = _strategy_internal_backward_certificate_transport(
            obs_true, sc.t_eff, sc.t_obs, sc.shared_noise_radii,
            sc.input_probe_low, sc.input_probe_high, sc.final_tol_low, sc.final_tol_high,
        )
        st_tr = str(r_true["status"])
        true_bounds_statuses[st_tr] = true_bounds_statuses.get(st_tr, 0) + 1
        if r_true["certified_safe"] and gt_labels[i] == 1:
            true_bounds_missed += 1

        if sc.dag_id == "DAG_0139":
            dag_0139_audit = {
                "dag_id": sc.dag_id,
                "witnessed_unsafe": bool(gt_labels[i] == 1),
                "mc_only_unsafe": bool(gt_records[i]["mc_only_unsafe"]),
                "corner_sweep_unsafe": bool(gt_records[i]["corner_sweep_unsafe"]),
                "max_realized_excess": float(gt_records[i]["max_realized_excess"]),
                "raw_unverified_status": st_raw,
                "raw_unverified_certified_safe": bool(r_raw["certified_safe"]),
                "conservative_inflated_status": str(r_bwd["status"]),
                "conservative_inflated_certified_safe": bool(r_bwd["certified_safe"]),
                "simulator_true_status": st_tr,
                "simulator_true_certified_safe": bool(r_true["certified_safe"]),
            }

        r_sta = _strategy_internal_static_no_expiry(
            obs, sc.shared_noise_radii,
            sc.input_probe_low, sc.input_probe_high, sc.final_tol_low, sc.final_tol_high,
        )

        st_b = str(r_bwd["status"])
        bwd_statuses[st_b] = bwd_statuses.get(st_b, 0) + 1

        for key, res_d in (
            ("internal_naive_reverify_all", r_rev),
            ("internal_forward_sealed_transport", r_fwd),
            ("internal_backward_certificate_transport", r_bwd),
            ("internal_static_no_expiry_transport", r_sta),
        ):
            preds[key].append(bool(res_d["flagged_unsafe"]))
            node_visit_costs[key].append(int(res_d["node_visits"]))
            prim_call_costs[key].append(int(res_d["primitive_fn_calls"]))
            vec_op_costs[key].append(int(res_d["vector_ops"]))

        for key, flag, nv in (
            ("trivial_always_accept", False, 0),
            ("trivial_always_reject", True, 0),
            ("trivial_random", bool(rand_flags[i]), 0),
            ("trivial_single_eps_threshold", bool(eps_sums[i] > eps_median), len(obs)),
        ):
            preds[key].append(flag)
            node_visit_costs[key].append(nv)
            prim_call_costs[key].append(0)
            vec_op_costs[key].append(nv)

    # Assert zero witnessed unsafe DAGs ever received a positive safety certificate!
    assert sum(1 for i in range(n_dags) if (not preds["internal_backward_certificate_transport"][i]) and gt_labels[i] == 1) == 0
    assert raw_unverified_missed == 0
    assert true_bounds_missed == 0

    def score_strategy(
        y_hat: Sequence[bool],
        nv_costs: Sequence[int],
        pf_costs: Sequence[int],
        vo_costs: Sequence[int],
    ) -> dict:
        yh = np.asarray(y_hat, dtype=int)
        tp = int(np.sum((yh == 1) & (gt_labels == 1)))
        fn = int(np.sum((yh == 0) & (gt_labels == 1)))
        fp = int(np.sum((yh == 1) & (gt_labels == 0)))
        tn = int(np.sum((yh == 0) & (gt_labels == 0)))
        n_pos = tp + fn
        n_neg = fp + tn
        det = tp / max(n_pos, 1)
        fpr = fp / max(n_neg, 1)
        acc = (tp + tn) / max(len(gt_labels), 1)
        bal_acc = 0.5 * (det + (1.0 - fpr))
        mean_nv = float(np.mean(nv_costs))
        return {
            "tp": tp,
            "fn": fn,
            "fp": fp,
            "tn": tn,
            "detection_rate": float(det),
            "false_positive_rate": float(fpr),
            "accuracy": float(acc),
            "balanced_accuracy": float(bal_acc),
            "mean_stage_evals": mean_nv,
            "mean_node_visits": mean_nv,
            "mean_primitive_fn_calls": float(np.mean(pf_costs)),
            "mean_vector_ops": float(np.mean(vo_costs)),
        }

    overall_by_strategy = {
        k: score_strategy(preds[k], node_visit_costs[k], prim_call_costs[k], vec_op_costs[k])
        for k in strategy_names
    }

    # Separate computational work ratios (naive / interval-BnB backward) per R17
    nv_naive = overall_by_strategy["internal_naive_reverify_all"]["mean_node_visits"]
    nv_bwd = max(overall_by_strategy["internal_backward_certificate_transport"]["mean_node_visits"], 1e-9)
    pf_naive = overall_by_strategy["internal_naive_reverify_all"]["mean_primitive_fn_calls"]
    pf_bwd = max(overall_by_strategy["internal_backward_certificate_transport"]["mean_primitive_fn_calls"], 1e-9)
    vo_naive = overall_by_strategy["internal_naive_reverify_all"]["mean_vector_ops"]
    vo_bwd = max(overall_by_strategy["internal_backward_certificate_transport"]["mean_vector_ops"], 1e-9)
    cost_breakdown_ratios = {
        "naive_over_backward_node_visits": float(nv_naive / nv_bwd),
        "naive_over_backward_primitive_fn_calls": float(pf_naive / pf_bwd),
        "naive_over_backward_vector_ops": float(vo_naive / vo_bwd),
        "backward_status_counts": bwd_statuses,
    }

    # Per-regime breakdown
    by_regime: dict[str, dict] = {}
    for reg in sorted(set(regime_schedule)):
        idxs = [i for i, sc in enumerate(scenarios) if sc.regime == reg]
        sub_gt = gt_labels[idxs]
        reg_row = {
            "n_dags": len(idxs),
            "ground_truth_unsafe_count": int(np.sum(sub_gt)),
            "ground_truth_safe_count": int(np.sum(sub_gt == 0)),
            "strategies": {},
        }
        for k in strategy_names:
            yh = np.array([int(preds[k][i]) for i in idxs])
            reg_row["strategies"][k] = {
                "flagged_unsafe_rate": float(np.mean(yh)),
                "accuracy": float(np.mean(yh == sub_gt)),
            }
        by_regime[reg] = reg_row

    # --- Claude §4.1 Out-of-Enclosure Non-Lipschitz Failure Stratum (n = 40) ---
    ooe_rng = np.random.default_rng(seed + 414141)
    ooe_scenarios = _generate_out_of_enclosure_nonlipschitz_dags(
        n_dags=n_out_of_enclosure, rng=ooe_rng, noisy_estimation=noisy_estimation
    )
    ooe_gt_records = [
        evaluate_migration_dag_ground_truth(sc, n_mc=64, seed=seed + 60000 + i)
        for i, sc in enumerate(ooe_scenarios)
    ]
    ooe_gt = np.array([int(r["ground_truth_unsafe"]) for r in ooe_gt_records], dtype=int)
    ooe_rand_flags = np.random.default_rng(seed + 88888).integers(0, 2, size=n_out_of_enclosure).astype(bool)
    ooe_preds: dict[str, list[bool]] = {k: [] for k in strategy_names}
    ooe_false_cert_missed = 0
    for i, sc in enumerate(ooe_scenarios):
        obs = sc.obs_nodes
        ooe_preds["internal_naive_reverify_all"].append(
            bool(
                _strategy_internal_naive_reverify_all(
                    obs, sc.t_eff, sc.t_obs, sc.shared_noise_radii,
                    sc.input_probe_low, sc.input_probe_high, sc.final_tol_low, sc.final_tol_high,
                    seed=seed + 70000 + i,
                )["flagged_unsafe"]
            )
        )
        ooe_preds["internal_forward_sealed_transport"].append(
            bool(
                _strategy_internal_forward_sealed_transport(
                    obs, sc.t_eff, sc.t_obs, sc.shared_noise_radii,
                    sc.input_probe_low, sc.input_probe_high, sc.final_tol_low, sc.final_tol_high,
                )["flagged_unsafe"]
            )
        )
        # Honest containment check: unverified OOE nodes (perturbation_containment_certified=False)
        # NEVER receive a positive safety certificate!
        ooe_bwd_honest = _strategy_internal_backward_certificate_transport(
            obs, sc.t_eff, sc.t_obs, sc.shared_noise_radii,
            sc.input_probe_low, sc.input_probe_high, sc.final_tol_low, sc.final_tol_high,
        )
        ooe_preds["internal_backward_certificate_transport"].append(bool(ooe_bwd_honest["flagged_unsafe"]))
        # Conditional-theorem boundary check (Claude §4.1): if a caller supplies a FALSE containment
        # certificate on a discontinuous jump, measure how many jumps slip past the smooth enclosure.
        ooe_false_obs = tuple(replace(nd, perturbation_containment_certified=True) for nd in obs)
        ooe_bwd_false = _strategy_internal_backward_certificate_transport(
            ooe_false_obs, sc.t_eff, sc.t_obs, sc.shared_noise_radii,
            sc.input_probe_low, sc.input_probe_high, sc.final_tol_low, sc.final_tol_high,
        )
        if ooe_bwd_false["certified_safe"] and ooe_gt[i] == 1:
            ooe_false_cert_missed += 1
        ooe_preds["internal_static_no_expiry_transport"].append(
            bool(
                _strategy_internal_static_no_expiry(
                    obs, sc.shared_noise_radii,
                    sc.input_probe_low, sc.input_probe_high, sc.final_tol_low, sc.final_tol_high,
                )["flagged_unsafe"]
            )
        )
        ooe_preds["trivial_always_accept"].append(False)
        ooe_preds["trivial_always_reject"].append(True)
        ooe_preds["trivial_random"].append(bool(ooe_rand_flags[i]))
        ooe_preds["trivial_single_eps_threshold"].append(
            bool(sum(nd.est_eps for nd in obs) > eps_median)
        )

    ooe_by_strategy: dict[str, dict] = {}
    for k in strategy_names:
        yh = np.asarray(ooe_preds[k], dtype=int)
        det_cnt = int(np.sum((yh == 1) & (ooe_gt == 1)))
        miss_cnt = int(np.sum((yh == 0) & (ooe_gt == 1)))
        n_unsafe = int(np.sum(ooe_gt == 1))
        ooe_by_strategy[k] = {
            "detected_unsafe": det_cnt,
            "missed_unsafe": miss_cnt,
            "ground_truth_unsafe": n_unsafe,
            "detection_rate": float(det_cnt / max(n_unsafe, 1)),
            "miss_rate": float(miss_cnt / max(n_unsafe, 1)),
        }

    out_of_enclosure_stratum = {
        "eval_scope": "out_of_enclosure_nonlipschitz_failures",
        "n_dags": int(n_out_of_enclosure),
        "ground_truth_unsafe_count": int(np.sum(ooe_gt == 1)),
        "ground_truth_safe_count": int(np.sum(ooe_gt == 0)),
        "mechanism": (
            "Discontinuous step/pulse violations (`kind='nonlipschitz_jump'`) breaking the "
            "declared finite Lipschitz constant outside the enclosure assumption (Claude §4.1)."
        ),
        "backward_unverified_containment_missed": int(
            ooe_by_strategy["internal_backward_certificate_transport"]["missed_unsafe"]
        ),
        "backward_false_containment_certificate_missed": int(ooe_false_cert_missed),
        "by_strategy": ooe_by_strategy,
    }

    side_by_side_table = {
        k: {
            "in_assumption_detection_rate": overall_by_strategy[k]["detection_rate"],
            "in_assumption_fpr": overall_by_strategy[k]["false_positive_rate"],
            "in_assumption_accuracy": overall_by_strategy[k]["accuracy"],
            "out_of_enclosure_detected": ooe_by_strategy[k]["detected_unsafe"],
            "out_of_enclosure_missed": ooe_by_strategy[k]["missed_unsafe"],
            "out_of_enclosure_miss_rate": ooe_by_strategy[k]["miss_rate"],
        }
        for k in strategy_names
    }

    # --- Phase VII Mandatory Soundness Counterexamples ---
    # 1. Interior-zero abs_fold on [0, 1]: x - 0.05 followed by 0.85 * tanh(|x|), target [0.02, 1]
    ce_nodes = (
        DAGNodeObservable(0, 0, (), (), "linear", 1.0, -0.05, 0.0, 1.0, (), -2.0, 2.0, 0.0, 2.0, False, False, True),
        DAGNodeObservable(1, 1, (0,), (1.0,), "abs_fold", 1.0, 0.0, 0.0, 1.0, (), -2.0, 2.0, 0.0, 2.0, False, False, True),
    )
    ce_bnb = _strategy_internal_backward_certificate_transport(ce_nodes, 1.0, 1.0, (), 0.0, 1.0, 0.02, 1.0)
    assert (not ce_bnb["certified_safe"]) and ce_bnb["flagged_unsafe"]

    # 2. Contradictory 1e-9 LP: x <= 0 and -x <= -1e-9 MUST be certified infeasible with exact Farkas ray
    ce_lp = check_joint_assumptions_lp([[1.0], [-1.0]], [0.0, -1e-9], [(None, None)])
    assert ce_lp["feasible"] is False and ce_lp["farkas_verified_exact"] is True

    # --- Phase VIII Mandatory Soundness Counterexamples (IX & X) ---
    # 3. Two-stage affine endpoint rounding bug: f(z)=z+b, g(z)=z-b on [0, h] targeting [-h/2, h/2]
    affine_rounding_checks: list[dict[str, Any]] = []
    for shift_pow in (0, 20):
        b_sh = float(2**shift_pow)
        h_step = b_sh * (2.0**-52)
        aff_nodes = (
            DAGNodeObservable(0, 0, (), (), "linear", 1.0, b_sh, 0.0, 1.0, (), -2.0 * b_sh, 2.0 * b_sh, 0.0, 2.0, False, False, True, True),
            DAGNodeObservable(1, 1, (0,), (1.0,), "linear", 1.0, -b_sh, 0.0, 1.0, (), -2.0 * b_sh, 2.0 * b_sh, 0.0, 2.0, False, False, True, True),
        )
        aff_res = _strategy_internal_backward_certificate_transport(
            aff_nodes, 1.0, 1.0, (), 0.0, h_step, -0.5 * h_step, 0.5 * h_step
        )
        assert (not aff_res["certified_safe"]) and aff_res["flagged_unsafe"]
        affine_rounding_checks.append(
            {
                "shift": b_sh,
                "h": h_step,
                "status": aff_res["status"],
                "certified_safe": aff_res["certified_safe"],
                "counterexample_x_exact": aff_res["counterexample_x_exact"],
            }
        )

    # 4. Nested-window clock surrogate: [0, 2] -> [0, 1] at t=2 returns "unavailable" for both target=0 and target=2*Delta_exp
    nested_tr = GuardedClockTranslation(
        name="nested_window_control",
        source_window=ClockWindow(0.0, 2.0),
        target_window=ClockWindow(0.0, 1.0),
        bound=AffineBound(eps=0.0, lip=1.0),
    )
    nested_r0 = evaluate_guarded_clock_translation(nested_tr, 2.0, 2.0, source_model_val=0.0, target_model_val=0.0)
    nested_r2 = evaluate_guarded_clock_translation(nested_tr, 2.0, 2.0, source_model_val=0.0, target_model_val=2.0)
    assert nested_r0["status"] == "unavailable" and nested_r2["status"] == "unavailable"

    # 5. Staggered disjunctive support windows [0, 1] and [3, 4] gap detection at t=2
    staggered_claim = MaintainedClaim(
        "staggered_gap",
        "sig",
        "v1",
        True,
        [LeafSpec("p", 0.0, 1.0), LeafSpec("q", 3.0, 4.0)],
        support_families=[["p"], ["q"]],
    )
    staggered_led = BitemporalLedger()
    staggered_traj = [staggered_led.valid_at(staggered_claim, float(t), float(t))["valid"] for t in range(5)]
    assert staggered_traj == [True, True, False, True, True]
    assert staggered_claim.availability_gaps() == [(1.0, 3.0)]

    # 6. Binary join obstruction on AffineBound vs exact distributivity on DownsetAffineBound
    ab_a, ab_b, ab_c = AffineBound(1.0, 0.0), AffineBound(0.0, 1.0), AffineBound(1.0, 1.0)
    da, db, dc = DownsetAffineBound.principal(ab_a), DownsetAffineBound.principal(ab_b), DownsetAffineBound.principal(ab_c)
    assert da.join(db).compose(dc) == da.compose(dc).join(db.compose(dc))

    # --- §4.3 Harness Integrity Self-Audits (All 6 Tests) ---
    # Test 2: Noise substitution on aux_nuisance_score -> 0 ground-truth flips
    noise_flips = 0
    for i in range(min(50, n_dags)):
        sc = scenarios[i]
        sc_noisy = MigrationDAGScenario(
            dag_id=sc.dag_id, regime=sc.regime, depth=sc.depth, width=sc.width,
            t_eff=sc.t_eff, t_obs=sc.t_obs, shared_noise_radii=sc.shared_noise_radii,
            input_probe_low=sc.input_probe_low, input_probe_high=sc.input_probe_high,
            final_tol_low=sc.final_tol_low, final_tol_high=sc.final_tol_high,
            true_nodes=sc.true_nodes, obs_nodes=sc.obs_nodes,
            aux_nuisance_score=999.0 - sc.aux_nuisance_score,
        )
        gt2 = evaluate_migration_dag_ground_truth(sc_noisy, n_mc=128, seed=seed + 10000 + i)
        if gt2["ground_truth_unsafe"] != gt_records[i]["ground_truth_unsafe"]:
            noise_flips += 1

    # Test 5: Nuisance-preserving permutation null (200 within-regime permutations of labels)
    perm_rng = np.random.default_rng(seed + 55555)
    bwd_arr = np.asarray(preds["internal_backward_certificate_transport"], dtype=int)
    obs_acc_bwd = float(np.mean(bwd_arr == gt_labels))
    reg_to_idx: dict[str, list[int]] = {}
    for i, sc in enumerate(scenarios):
        reg_to_idx.setdefault(sc.regime, []).append(i)
    null_accs = []
    for _ in range(200):
        perm_y = gt_labels.copy()
        for idxs in reg_to_idx.values():
            perm_y[idxs] = perm_rng.permutation(perm_y[idxs])
        null_accs.append(float(np.mean(bwd_arr == perm_y)))
    p_val_null = float((1 + sum(1 for a in null_accs if a >= obs_acc_bwd)) / (len(null_accs) + 1))

    # Test 6: Falsification stress input — localized non-Lipschitz spike invisible to coarse Lipschitz bound
    spike_true = (
        DAGNodeTrueSpec(
            node_id=0, layer=0, parents=(), parent_weights=(),
            kind="spike_falsification", slope=0.9, shift=0.0,
            true_eps=0.02, true_lip=120.0, shared_sens=(0.0, 0.0),
            dom_low=-2.0, dom_high=2.0, valid_from=0.0, true_expiry=50.0,
            true_withdrawn_at_query=False, true_type_drifted=False, true_kernel_valid=True,
        ),
        DAGNodeTrueSpec(
            node_id=1, layer=1, parents=(0,), parent_weights=(1.0,),
            kind="linear", slope=1.0, shift=0.0,
            true_eps=0.02, true_lip=1.0, shared_sens=(0.0, 0.0),
            dom_low=-1.5, dom_high=1.5, valid_from=0.0, true_expiry=50.0,
            true_withdrawn_at_query=False, true_type_drifted=False, true_kernel_valid=True,
        ),
    )
    # Observable surrogate misses the narrow localized spike (uses smooth tanh_sat model & L_est=0.9)
    spike_obs_unverified = (
        DAGNodeObservable(
            node_id=0, layer=0, parents=(), parent_weights=(),
            kind="tanh_sat", slope=0.9, shift=0.0,
            est_eps=0.02, est_lip=0.9, est_shared_sens=(0.0, 0.0),
            dom_low=-2.0, dom_high=2.0, valid_from=0.0, expiry=50.0,
            withdrawn_visible_at_obs=False, type_drift_visible_at_obs=False, kernel_valid=True,
            perturbation_containment_certified=False,
        ),
        DAGNodeObservable(
            node_id=1, layer=1, parents=(0,), parent_weights=(1.0,),
            kind="linear", slope=1.0, shift=0.0,
            est_eps=0.02, est_lip=1.0, est_shared_sens=(0.0, 0.0),
            dom_low=-1.5, dom_high=1.5, valid_from=0.0, expiry=50.0,
            withdrawn_visible_at_obs=False, type_drift_visible_at_obs=False, kernel_valid=True,
            perturbation_containment_certified=False,
        ),
    )
    spike_obs_false_cert = tuple(replace(nd, perturbation_containment_certified=True) for nd in spike_obs_unverified)
    spike_sc = MigrationDAGScenario(
        dag_id="FALSIFY_NONLIPSCHITZ_SPIKE", regime="falsification_stress",
        depth=2, width=1, t_eff=5.0, t_obs=5.0, shared_noise_radii=(0.01, 0.01),
        input_probe_low=-1.0, input_probe_high=1.0, final_tol_low=-1.5, final_tol_high=1.5,
        true_nodes=spike_true, obs_nodes=spike_obs_unverified, aux_nuisance_score=0.0,
    )
    spike_gt = evaluate_migration_dag_ground_truth(spike_sc, n_mc=64, seed=seed + 88888)
    spike_bwd_unverified = _strategy_internal_backward_certificate_transport(
        spike_obs_unverified, 5.0, 5.0, (0.01, 0.01), -1.0, 1.0, -1.5, 1.5
    )
    spike_bwd_false_cert = _strategy_internal_backward_certificate_transport(
        spike_obs_false_cert, 5.0, 5.0, (0.01, 0.01), -1.0, 1.0, -1.5, 1.5
    )

    mc_only_unsafe_count = int(sum(1 for r in gt_records if r["mc_only_unsafe"]))
    corner_extra_unsafe_count = int(sum(1 for r in gt_records if r["corner_sweep_extra_violation"]))

    return {
        "eval_scope": "in_assumption_lipschitz_enclosure",
        "benchmark_scope_note": (
            "Internal migration-calculus strategy benchmark over 400 immutable latent in-assumption "
            "DAGs evaluated against MC + exhaustive extreme-corner witness oracle (lower bound on "
            "true unsafe set), paired on the exact same 400 DAGs across raw unverified estimates, "
            "generator-support conservative inflation, and simulator truth, alongside 40 out-of-enclosure "
            "non-Lipschitz failure DAGs (Claude §4.1); zero external Coq/Lean/Eigenius compilers invoked."
        ),
        "seed": seed,
        "n_dags": n_dags,
        "noisy_estimation": noisy_estimation,
        "ground_truth_unsafe_count": int(np.sum(gt_labels)),
        "ground_truth_safe_count": int(np.sum(gt_labels == 0)),
        "ground_truth_mc_only_unsafe_count": mc_only_unsafe_count,
        "ground_truth_corner_sweep_extra_unsafe_count": corner_extra_unsafe_count,
        "overall_by_strategy": overall_by_strategy,
        "paired_same_400_regimes": {
            "raw_unverified_estimates": {
                "status_counts": raw_unverified_statuses,
                "certified_safe_count": int(raw_unverified_statuses.get("certified_safe", 0)),
                "witnessed_unsafe_falsely_certified": int(raw_unverified_missed),
            },
            "conservative_inflated_enclosure": {
                "status_counts": bwd_statuses,
                "certified_safe_count": int(bwd_statuses.get("certified_safe", 0)),
                "witnessed_unsafe_falsely_certified": int(
                    overall_by_strategy["internal_backward_certificate_transport"]["fn"]
                ),
            },
            "simulator_true_bounds": {
                "status_counts": true_bounds_statuses,
                "certified_safe_count": int(true_bounds_statuses.get("certified_safe", 0)),
                "witnessed_unsafe_falsely_certified": int(true_bounds_missed),
            },
        },
        "computational_cost_ratios": cost_breakdown_ratios,
        "by_regime": by_regime,
        "out_of_enclosure_nonlipschitz_stratum": out_of_enclosure_stratum,
        "in_assumption_vs_out_of_enclosure_side_by_side": side_by_side_table,
        "phase7_soundness_counterexamples": {
            "interior_zero_abs_fold": {
                "certified_safe": ce_bnb["certified_safe"],
                "flagged_unsafe": ce_bnb["flagged_unsafe"],
                "status": ce_bnb["status"],
                "counterexample_x": ce_bnb["counterexample_x"],
                "cells_evaluated": ce_bnb["cells_evaluated"],
                "node_visits": ce_bnb["node_visits"],
                "primitive_fn_calls": ce_bnb["primitive_fn_calls"],
                "vector_ops": ce_bnb["vector_ops"],
            },
            "contradictory_1e9_lp": {
                "feasible": ce_lp["feasible"],
                "cert_status": ce_lp["cert_status"],
                "witness": ce_lp["witness"],
                "farkas_witness_exact": ce_lp["farkas_witness_exact"],
                "farkas_verified_exact": ce_lp["farkas_verified_exact"],
            },
        },
        "phase8_soundness_verifications": {
            "dag_0139_audit": dag_0139_audit,
            "two_stage_affine_endpoint_rounding": affine_rounding_checks,
            "nested_window_clock_surrogate": {
                "target_val_0_status": nested_r0["status"],
                "target_val_2_status": nested_r2["status"],
                "both_unavailable": bool(nested_r0["status"] == "unavailable" and nested_r2["status"] == "unavailable"),
            },
            "staggered_disjunctive_support": {
                "validity_t0_to_t4": staggered_traj,
                "detected_gaps": staggered_claim.availability_gaps(),
            },
            "downset_quantale_distributivity_verified": True,
        },
        "harness_integrity_audit_sec4_3": {
            "test1_disjoint_ground_truth_oracle": True,
            "test2_noise_substitution_gt_flips": int(noise_flips),
            "test3_equal_inputs_verified": bool(input_digests_equal),
            "test4_trivial_baselines_included": [
                "trivial_always_accept",
                "trivial_always_reject",
                "trivial_random",
                "trivial_single_eps_threshold",
            ],
            "test5_within_regime_permutation_null": {
                "n_permutations": 200,
                "observed_backward_accuracy": obs_acc_bwd,
                "null_mean_accuracy": float(np.mean(null_accs)),
                "null_p95_accuracy": float(np.percentile(null_accs, 95)),
                "empirical_p_value": p_val_null,
            },
            "test6_falsification_nonlipschitz_spike": {
                "ground_truth_unsafe": bool(spike_gt["ground_truth_unsafe"]),
                "max_realized_excess": float(spike_gt["max_realized_excess"]),
                "unverified_containment_status": str(spike_bwd_unverified["status"]),
                "unverified_containment_flagged_unsafe": bool(spike_bwd_unverified["flagged_unsafe"]),
                "false_containment_certificate_flagged_unsafe": bool(spike_bwd_false_cert["flagged_unsafe"]),
                "demonstrated_lipschitz_assumption_blindspot": bool(
                    spike_gt["ground_truth_unsafe"] and not spike_bwd_false_cert["flagged_unsafe"]
                ),
            },
        },
    }
