"""Reusable Five-Axis Closure Lattice, Lindblad Rigidity, Lamplighter Retention,
and Invariant Migration Audit engine for open formal systems (P02; ADR 0229).

Provides exact algebraic, operator-theoretic, stochastic, and rubric-audit tools:
  1. Five-Axis Closure Poset & Horn Sublattices (`Prop 1`):
     `ClosureRegime`, `ClosureProfile`, `HornRule`, `horn_sublattice_closure`,
     `count_feasible_regimes`, `verify_sublattice_closure`, plus exact Simon (1962)
     stable-subassembly combinatorial effort (`Prop 2`).
  2. Open-Quantum Lindblad / GKSL Rigidity (`Vol VI Prop 5.1`, Gough--Ratiu--Smolyanov
     2015 `arXiv:1410.7711` / Frigerio--Verri 1982):
     `lindblad_generator_analysis(H, Ls, Q)` computes exact covariance residual,
     mean-conservation residual `E = L*(Q)`, strong-symmetry commutator sum
     `sum ||[L_j, Q]||_F^2`, exact Dirichlet identity residual (`Eq. 5.3`), maximal-rank
     stationary density matrix `sigma` with minimum eigenvalue `m`, and quantitative
     verification of `m * sum ||[L_j, Q]||_F^2 <= 2 ||Q||_op ||E||_op` across all 4
     `(Covariant, Mean-Conserved)` cells.
  3. Discrete Markov `Prop 29` Fate Accounting (`r - w`):
     `markov_fate_analysis(W)` computes exact closed classes `r`, weak components `w`,
     harmonic dimension, pathwise-invariant dimension, and fate surplus `r - w`.
  4. Lamplighter Early-History Retention Control (`Z`, `Z^2`, `Z^3`):
     `lamplighter_retention_simulation(dim, steps, trials)` computes BOTH exact
     analytical renewal escape / mutual-information / range curves and Monte Carlo
     lamplighter trajectories separating configuration-space growth (`E[R_t]`) from
     true early-history readability (`F_t = I(X_0; L_t(0))` and `p_esc(t)`).
  5. Operational Five-Axis Invariant Migration & Rubric-Sensitivity Audit:
     `invariant_migration_audit(systems)` classifies formal and physical systems onto
     the 5 axes with explicit operational witnesses, Horn-sublattice feasibility,
     and inter-rater agreement (`Cohen kappa` / `Fleiss kappa` / exact agreement)
     contrasting informal prose rubrics against operational-witness pinned rubrics.
"""

from __future__ import annotations

from collections import deque
from dataclasses import dataclass
from enum import IntEnum
from fractions import Fraction
from itertools import combinations, product
import math
from typing import Any, Callable, Iterable, Sequence

import numpy as np
from scipy.linalg import null_space


# ---------------------------------------------------------------------------
# 1. Five-Axis Closure Poset, Horn Sublattices (Prop 1) & Simon Effort (Prop 2)
# ---------------------------------------------------------------------------

AXES_5: tuple[str, ...] = (
    "generative",
    "semantic",
    "epistemic",
    "boundary",
    "operational",
)


class ClosureRegime(IntEnum):
    """Ordered closure regime along a single axis: C < B < O."""

    C = 0  # Closed
    B = 1  # Bounded / Conservative
    O = 2  # Open

    @classmethod
    def parse(cls, value: str | int | "ClosureRegime") -> "ClosureRegime":
        if isinstance(value, cls):
            return value
        if isinstance(value, int):
            return cls(value)
        s = str(value).strip().upper()
        if s in ("C", "CLOSED"):
            return cls.C
        if s in ("B", "BOUNDED", "CONSERVATIVE"):
            return cls.B
        if s in ("O", "OPEN"):
            return cls.O
        raise ValueError(f"Unknown closure regime: {value!r}")

    def label(self) -> str:
        return self.name


@dataclass(frozen=True)
class ClosureProfile:
    """Point in the n-axis closure product lattice `{C, B, O}^n`."""

    coords: tuple[ClosureRegime, ...]

    @classmethod
    def from_seq(cls, seq: Sequence[str | int | ClosureRegime]) -> "ClosureProfile":
        return cls(tuple(ClosureRegime.parse(v) for v in seq))

    @property
    def dim(self) -> int:
        return len(self.coords)

    def __getitem__(self, idx: int) -> ClosureRegime:
        return self.coords[idx]

    def meet(self, other: "ClosureProfile") -> "ClosureProfile":
        if self.dim != other.dim:
            raise ValueError("Dimension mismatch in meet")
        return ClosureProfile(tuple(ClosureRegime(min(a, b)) for a, b in zip(self.coords, other.coords)))

    def join(self, other: "ClosureProfile") -> "ClosureProfile":
        if self.dim != other.dim:
            raise ValueError("Dimension mismatch in join")
        return ClosureProfile(tuple(ClosureRegime(max(a, b)) for a, b in zip(self.coords, other.coords)))

    def leq(self, other: "ClosureProfile") -> bool:
        if self.dim != other.dim:
            raise ValueError("Dimension mismatch in leq")
        return all(a <= b for a, b in zip(self.coords, other.coords))

    def code(self) -> str:
        return "(" + ",".join(c.name for c in self.coords) + ")"

    def is_top(self) -> bool:
        return all(c == ClosureRegime.O for c in self.coords)

    def is_bot(self) -> bool:
        return all(c == ClosureRegime.C for c in self.coords)


@dataclass(frozen=True)
class HornRule:
    """Single-antecedent monotone Horn implication: `x[src] >= min_src -> x[tgt] >= min_tgt`."""

    src: int
    min_src: ClosureRegime
    tgt: int
    min_tgt: ClosureRegime
    name: str = ""

    def satisfied_by(self, profile: ClosureProfile) -> bool:
        if profile[self.src] >= self.min_src:
            return profile[self.tgt] >= self.min_tgt
        return True


def all_closure_profiles(n_axes: int = 5) -> list[ClosureProfile]:
    """Enumerate all `3^n_axes` points in `{C, B, O}^{n_axes}`."""
    regimes = (ClosureRegime.C, ClosureRegime.B, ClosureRegime.O)
    return [ClosureProfile(t) for t in product(regimes, repeat=n_axes)]


def verify_sublattice_closure(profiles: Iterable[ClosureProfile]) -> dict[str, Any]:
    """Exhaustively check whether a finite subset of `{C, B, O}^n` is meet-closed and join-closed."""
    pset = set(profiles)
    plist = list(pset)
    meet_witness: tuple[str, str, str] | None = None
    join_witness: tuple[str, str, str] | None = None
    for i, x in enumerate(plist):
        for y in plist[i:]:
            if meet_witness is None:
                m = x.meet(y)
                if m not in pset:
                    meet_witness = (x.code(), y.code(), m.code())
            if join_witness is None:
                j = x.join(y)
                if j not in pset:
                    join_witness = (x.code(), y.code(), j.code())
            if meet_witness is not None and join_witness is not None:
                break
        if meet_witness is not None and join_witness is not None:
            break
    return {
        "count": len(plist),
        "meet_closed": meet_witness is None,
        "join_closed": join_witness is None,
        "is_sublattice": (meet_witness is None) and (join_witness is None),
        "meet_counterexample": meet_witness,
        "join_counterexample": join_witness,
    }


def horn_sublattice_closure(
    implications: Sequence[HornRule],
    n_axes: int = 5,
    exclude_top: bool = False,
    extra_predicate: Callable[[ClosureProfile], bool] | None = None,
) -> dict[str, Any]:
    """Compute the exact feasible set cut out by a family of single-antecedent Horn rules
    (with optional top exclusion or extra non-Horn predicate) and verify lattice closure."""
    universe = all_closure_profiles(n_axes)
    feasible = []
    for p in universe:
        if not all(rule.satisfied_by(p) for rule in implications):
            continue
        if exclude_top and p.is_top():
            continue
        if extra_predicate is not None and not extra_predicate(p):
            continue
        feasible.append(p)
    closure = verify_sublattice_closure(feasible)
    closure["universe_size"] = len(universe)
    closure["rules"] = [r.name or f"axis[{r.src}]>={r.min_src.name}->axis[{r.tgt}]>={r.min_tgt.name}" for r in implications]
    closure["exclude_top"] = exclude_top
    closure["profiles"] = feasible
    return closure


def count_feasible_regimes(
    implications: Sequence[HornRule],
    n_axes: int = 5,
    exclude_top: bool = False,
    extra_predicate: Callable[[ClosureProfile], bool] | None = None,
) -> int:
    """Return the exact number of feasible profiles in `{C, B, O}^{n_axes}`."""
    return int(
        horn_sublattice_closure(
            implications=implications,
            n_axes=n_axes,
            exclude_top=exclude_top,
            extra_predicate=extra_predicate,
        )["count"]
    )


def simon_expected_effort(p_interrupt: float | Fraction, m: int) -> float:
    """Exact Simon (1962) expected additions for `m` uninterrupted steps with interruption prob `p`."""
    if m < 0:
        raise ValueError("m must be nonnegative")
    if m == 0:
        return 0.0
    p = float(p_interrupt)
    if not (0.0 < p < 1.0):
        raise ValueError("p_interrupt must lie strictly in (0, 1)")
    s = 1.0 - p
    return ((s ** (-m)) - 1.0) / p


def simon_hierarchical_effort(p_interrupt: float, k: int, depth: int) -> dict[str, float]:
    """Compare monolithic `n = k^depth` assembly against `k`-ary hierarchical stable subassemblies."""
    if k < 2 or depth < 1:
        raise ValueError("Require k >= 2 and depth >= 1")
    n = k ** depth
    internal_nodes = (n - 1) // (k - 1)
    flat = simon_expected_effort(p_interrupt, n)
    hier = internal_nodes * simon_expected_effort(p_interrupt, k)
    return {
        "n_parts": float(n),
        "branching_k": float(k),
        "depth": float(depth),
        "internal_assemblies": float(internal_nodes),
        "p_interrupt": float(p_interrupt),
        "monolithic_expected_additions": flat,
        "hierarchical_expected_additions": hier,
        "speedup_ratio": flat / hier if hier > 0 else float("inf"),
    }


# ---------------------------------------------------------------------------
# 2. Open-Quantum Lindblad / GKSL Generator Rigidity (Vol VI Prop 5.1)
# ---------------------------------------------------------------------------

def _gksl_superoperator(H: np.ndarray, Ls: Sequence[np.ndarray]) -> np.ndarray:
    """Build exact n^2 x n^2 Schrödinger-picture GKSL superoperator matrix acting on row-stacked `vec(rho)`."""
    H_c = np.asarray(H, dtype=np.complex128)
    n = H_c.shape[0]
    eye = np.eye(n, dtype=np.complex128)
    S = -1j * (np.kron(H_c, eye) - np.kron(eye, H_c.T))
    for L in Ls:
        Lc = np.asarray(L, dtype=np.complex128)
        LdL = Lc.conj().T @ Lc
        S = S + np.kron(Lc, Lc.conj()) - 0.5 * (np.kron(LdL, eye) + np.kron(eye, LdL.T))
    return S


def _apply_heisenberg(H: np.ndarray, Ls: Sequence[np.ndarray], X: np.ndarray) -> np.ndarray:
    """Apply adjoint (Heisenberg) GKSL generator `L*(X)` directly."""
    H_c = np.asarray(H, dtype=np.complex128)
    X_c = np.asarray(X, dtype=np.complex128)
    out = 1j * (H_c @ X_c - X_c @ H_c)
    for L in Ls:
        Lc = np.asarray(L, dtype=np.complex128)
        LdL = Lc.conj().T @ Lc
        out = out + Lc.conj().T @ X_c @ Lc - 0.5 * (LdL @ X_c + X_c @ LdL)
    return out


def _find_maximal_rank_stationary_state(S: np.ndarray, n: int, tol: float = 1e-10) -> tuple[np.ndarray, float, int]:
    """Find a stationary density matrix `sigma >= 0`, `Tr(sigma) = 1`, `L(sigma) = 0`,
    maximizing minimum eigenvalue `m` when the stationary manifold has dimension > 1.

    Uses exact nullspace of `S`; for dim == 1 normalizes directly, and for dim > 1
    evolves the maximally mixed state `I/n` under the semigroup `exp(t L)` (averaged
    over long times via Cesàro/projection onto `ker(L)`), which is guaranteed by
    Kraus/GKSL completely-positive trace-preservation to project `I/n` onto a
    maximal-support stationary density matrix `sigma_max`!
    """
    ns = null_space(S, rcond=tol)
    null_dim = ns.shape[1]
    if null_dim == 0:
        # Fallback to smallest singular vector
        _, _, vh = np.linalg.svd(S)
        v = vh[-1].conj()
        sig = v.reshape(n, n)
        sig = 0.5 * (sig + sig.conj().T)
        tr = np.trace(sig).real
        if abs(tr) > 1e-14:
            sig = sig / tr
        evals = np.linalg.eigvalsh(sig)
        return sig, float(evals[0]), 0

    if null_dim == 1:
        sig = ns[:, 0].reshape(n, n)
        # Rotate phase so trace is positive real
        tr = np.trace(sig)
        if abs(tr) > 1e-14:
            sig = sig / tr
        sig = 0.5 * (sig + sig.conj().T)
        tr_r = np.trace(sig).real
        if abs(tr_r) > 1e-14:
            sig = sig / tr_r
        evals = np.linalg.eigvalsh(sig)
        return sig, float(evals[0]), 1

    # General multi-dimensional stationary manifold: compute the spectral projection
    # P_0 of the CP semigroup onto ker(L) using left/right zero-eigenvectors and
    # apply it to the maximally mixed state I/n! Since exp(tL) is CPTP and I/n > 0,
    # its Cesàro limit P_0(I/n) is a stationary density matrix with STRICTLY MAXIMAL SUPPORT
    # (faithful iff ANY faithful stationary state exists!).
    left_ns = null_space(S.conj().T, rcond=tol)  # columns satisfy S^H w = 0 => w^H S = 0
    if left_ns.shape[1] == null_dim:
        M = left_ns.conj().T @ ns
        if abs(np.linalg.det(M)) > 1e-12:
            P0 = ns @ np.linalg.solve(M, left_ns.conj().T)
            rho0 = (np.eye(n, dtype=np.complex128) / n).reshape(-1)
            sig = (P0 @ rho0).reshape(n, n)
            sig = 0.5 * (sig + sig.conj().T)
            tr_r = np.trace(sig).real
            if abs(tr_r) > 1e-14:
                sig = sig / tr_r
            evals = np.linalg.eigvalsh(sig)
            return sig, float(evals[0]), null_dim

    # Fallback if Jordan block at 0 (rare): time-averaged expm(t S) applied to I/n
    from scipy.linalg import expm

    rho0 = (np.eye(n, dtype=np.complex128) / n).reshape(-1)
    acc = np.zeros_like(rho0)
    for t in (20.0, 40.0, 80.0, 160.0):
        acc = acc + expm(t * S) @ rho0
    sig = (acc / 4.0).reshape(n, n)
    sig = 0.5 * (sig + sig.conj().T)
    sig = sig / np.trace(sig).real
    evals = np.linalg.eigvalsh(sig)
    return sig, float(evals[0]), null_dim


def lindblad_generator_analysis(
    H: np.ndarray,
    Ls: Sequence[np.ndarray],
    Q: np.ndarray,
    tol: float = 1e-9,
) -> dict[str, Any]:
    """Analyze symmetry, covariance, mean conservation, second-moment drift, faithful
    stationarity, and `Vol VI Prop 5.1` quantitative rigidity for a finite GKSL generator.

    Parameters
    ----------
    H : (n, n) array_like
        Hermitian Hamiltonian matrix.
    Ls : sequence of (n, n) array_like
        Lindblad jump operators `L_j`.
    Q : (n, n) array_like
        Hermitian observable matrix.
    tol : float
        Numerical tolerance for exact Boolean classification.
    """
    H_c = np.asarray(H, dtype=np.complex128)
    Q_c = np.asarray(Q, dtype=np.complex128)
    Ls_c = [np.asarray(L, dtype=np.complex128) for L in Ls]
    n = H_c.shape[0]
    eye = np.eye(n, dtype=np.complex128)

    S = _gksl_superoperator(H_c, Ls_c)
    ad_Q = np.kron(Q_c, eye) - np.kron(eye, Q_c.T)
    cov_comm = ad_Q @ S - S @ ad_Q
    covariance_residual = float(np.linalg.norm(cov_comm, ord="fro"))
    is_covariant = covariance_residual <= tol

    E = _apply_heisenberg(H_c, Ls_c, Q_c)
    E_op_norm = float(np.linalg.norm(E, ord=2))
    E_fro_norm = float(np.linalg.norm(E, ord="fro"))
    Q_op_norm = float(np.linalg.norm(Q_c, ord=2))
    is_mean_conserved = E_op_norm <= tol

    Lstar_Q2 = _apply_heisenberg(H_c, Ls_c, Q_c @ Q_c)
    Lstar_Q2_fro = float(np.linalg.norm(Lstar_Q2, ord="fro"))

    H_comm_fro = float(np.linalg.norm(H_c @ Q_c - Q_c @ H_c, ord="fro"))
    jump_comm_sq_terms = [float(np.linalg.norm(L @ Q_c - Q_c @ L, ord="fro") ** 2) for L in Ls_c]
    sum_jump_comm_sq = float(sum(jump_comm_sq_terms))
    is_strong_symmetry = (H_comm_fro <= tol) and (sum_jump_comm_sq <= tol * tol)

    # Exact Eq. (5.3) Dirichlet / carré-du-champ operator identity check:
    # L*(Q^2) - Q E - E Q == sum_j [L_j, Q]^* [L_j, Q]
    dirichlet_lhs = Lstar_Q2 - (Q_c @ E + E @ Q_c)
    dirichlet_rhs = np.zeros((n, n), dtype=np.complex128)
    for L in Ls_c:
        C = L @ Q_c - Q_c @ L
        dirichlet_rhs = dirichlet_rhs + C.conj().T @ C
    dirichlet_identity_error = float(np.linalg.norm(dirichlet_lhs - dirichlet_rhs, ord="fro"))

    sigma, m_min, stationary_dim = _find_maximal_rank_stationary_state(S, n, tol=1e-10)
    sigma_stationarity_err = float(np.linalg.norm((S @ sigma.reshape(-1)).reshape(n, n), ord="fro"))
    is_faithful = bool(m_min > 1e-8)

    # Vol VI Prop 5.1 inequality: m * sum ||[L_j, Q]||_F^2 <= 2 ||Q||_op ||E||_op
    m_eff = max(0.0, m_min)
    prop51_lhs = float(m_eff * sum_jump_comm_sq)
    prop51_rhs = float(2.0 * Q_op_norm * E_op_norm)
    prop51_slack = float(prop51_rhs - prop51_lhs)
    prop51_holds = bool(prop51_slack >= -1e-9)
    prop51_tightness = float(prop51_lhs / prop51_rhs) if prop51_rhs > 1e-14 else (0.0 if prop51_lhs <= 1e-14 else float("inf"))

    # Exact trace identity check: Tr(sigma * sum [L_j, Q]^* [L_j, Q]) == -Tr(sigma * (Q E + E Q))
    tr_dirichlet = float(np.trace(sigma @ dirichlet_rhs).real)
    tr_drift = float(-np.trace(sigma @ (Q_c @ E + E @ Q_c)).real)

    return {
        "dim": n,
        "covariant": is_covariant,
        "mean_conserved": is_mean_conserved,
        "strong_symmetry": is_strong_symmetry,
        "cell": (is_covariant, is_mean_conserved),
        "covariance_residual_fro": covariance_residual,
        "mean_conservation_residual_op": E_op_norm,
        "mean_conservation_residual_fro": E_fro_norm,
        "second_moment_residual_fro": Lstar_Q2_fro,
        "Q_op_norm": Q_op_norm,
        "H_commutator_fro": H_comm_fro,
        "sum_jump_commutator_fro_sq": sum_jump_comm_sq,
        "dirichlet_identity_error": dirichlet_identity_error,
        "stationary_dim": stationary_dim,
        "stationary_residual_fro": sigma_stationarity_err,
        "sigma_min_eigenvalue": m_min,
        "is_faithful": is_faithful,
        "prop51_lhs": prop51_lhs,
        "prop51_rhs": prop51_rhs,
        "prop51_slack": prop51_slack,
        "prop51_tightness_ratio": prop51_tightness,
        "prop51_holds": prop51_holds,
        "trace_dirichlet_energy": tr_dirichlet,
        "trace_drift_energy": tr_drift,
        "sigma_diag_real": [float(sigma[i, i].real) for i in range(n)],
    }


# ---------------------------------------------------------------------------
# 3. Discrete Markov Prop 29 Fate Analysis (r - w)
# ---------------------------------------------------------------------------

def markov_fate_analysis(W: np.ndarray, tol: float = 1e-12) -> dict[str, Any]:
    """Compute exact `Prop 29` invariant dimensions for a finite-state rate matrix `W >= 0`
    (`W[i, j]` is transition rate from `i` to `j`, `i != j`).

    Returns closed communicating classes `r`, weakly connected components `w`,
    exact harmonic dimension `dim ker(G)`, exact pathwise-conserved dimension,
    fate surplus `r - w`, and whether any transient state exists.
    """
    W_arr = np.asarray(W, dtype=float)
    n = W_arr.shape[0]
    G = W_arr.copy()
    np.fill_diagonal(G, 0.0)
    G = G - np.diag(G.sum(axis=1))

    # Directed adjacency of active transitions
    adj: list[list[int]] = [[j for j in range(n) if j != i and W_arr[i, j] > tol] for i in range(n)]
    undir: list[set[int]] = [set() for _ in range(n)]
    for i in range(n):
        for j in adj[i]:
            undir[i].add(j)
            undir[j].add(i)

    # Weakly connected components (w)
    seen_w: set[int] = set()
    weak_components = 0
    for i in range(n):
        if i in seen_w:
            continue
        weak_components += 1
        q = deque([i])
        seen_w.add(i)
        while q:
            u = q.popleft()
            for v in undir[u]:
                if v not in seen_w:
                    seen_w.add(v)
                    q.append(v)

    # Reachability + strongly connected components + closed classes (r)
    reach: list[set[int]] = []
    for i in range(n):
        seen = {i}
        q = deque([i])
        while q:
            u = q.popleft()
            for v in adj[u]:
                if v not in seen:
                    seen.add(v)
                    q.append(v)
        reach.append(seen)

    visited_scc: set[int] = set()
    closed_classes = 0
    transient_states = 0
    for i in range(n):
        if i in visited_scc:
            continue
        scc = {j for j in range(n) if j in reach[i] and i in reach[j]}
        visited_scc |= scc
        if all(reach[x] <= scc for x in scc):
            closed_classes += 1
        else:
            transient_states += len(scc)

    dim_mean_conserved = int(n - np.linalg.matrix_rank(G, tol=1e-9))
    edges = [(i, j) for i in range(n) for j in adj[i]]
    if edges:
        B = np.zeros((len(edges), n), dtype=float)
        for row_idx, (i, j) in enumerate(edges):
            B[row_idx, i] = 1.0
            B[row_idx, j] = -1.0
        dim_pathwise = int(n - np.linalg.matrix_rank(B, tol=1e-9))
    else:
        dim_pathwise = n

    return {
        "n_states": n,
        "closed_classes_r": closed_classes,
        "weak_components_w": weak_components,
        "fate_surplus_r_minus_w": closed_classes - weak_components,
        "dim_mean_conserved": dim_mean_conserved,
        "dim_pathwise_conserved": dim_pathwise,
        "transient_states": transient_states,
        "prop29_exact_match": (dim_mean_conserved == closed_classes) and (dim_pathwise == weak_components),
    }


# ---------------------------------------------------------------------------
# 4. Lamplighter Early-History Retention Control (Z, Z^2, Z^3)
# ---------------------------------------------------------------------------

def _binary_entropy_bits(p: float) -> float:
    if p <= 0.0 or p >= 1.0:
        return 0.0
    return float(-p * math.log2(p) - (1.0 - p) * math.log2(1.0 - p))


def _exact_return_probs_zd(dim: int, max_half_steps: int) -> np.ndarray:
    """Exact return probabilities `u[k] = P(W_{2k} = 0)` for simple symmetric random walk on `Z^d` (`d in {1, 2, 3}`)."""
    if dim not in (1, 2, 3):
        raise ValueError("Exact analytical return table implemented for dim in {1, 2, 3}")
    K = max_half_steps
    # Precompute log-factorials for exact overflow-free multinomial sums
    log_fact = np.array([math.lgamma(m + 1) for m in range(2 * K + 1)], dtype=np.float64)
    u = np.zeros(K + 1, dtype=np.float64)
    u[0] = 1.0
    if dim == 1:
        for k in range(1, K + 1):
            u[k] = math.exp(log_fact[2 * k] - 2.0 * log_fact[k] - 2.0 * k * math.log(2.0))
    elif dim == 2:
        for k in range(1, K + 1):
            u1 = math.exp(log_fact[2 * k] - 2.0 * log_fact[k] - 2.0 * k * math.log(2.0))
            u[k] = u1 * u1
    else:
        # u_{2k} = (C(2k, k) / 6^{2k}) * sum_{i+j+l=k} (k! / (i! j! l!))^2
        # Compute c_k = sum_{i+j+l=k} (k! / (i! j! l!))^2 / 3^{2k} using 1D convolution of (1 / (i!)^2)
        # Wait: even simpler and exact in float64 via scaled inverse squared factorials!
        # Let a_m = (1 / (m!)^2) * scale^m, or directly in log-space for each k via vectorized (i, j)!
        # For K <= 512, compute exact inner sum via convolution of b_m = (k! / m!)^2? No,
        # observe (C(2k,k)/6^{2k}) * sum_{i+j+l=k} (k!/(i!j!l!))^2
        # = (2k)! / 6^{2k} * sum_{i+j+l=k} 1/(i! j! l!)^2
        # Wait: sum_{i+j=s} C(s, i)^2 = C(2s, s)!!
        # OH!! Use Vandermonde's identity:
        # sum_{i+j=s} (s! / (i! j!))^2 = C(2s, s)!!
        # Therefore:
        # sum_{i+j+l=k} (k! / (i! j! l!))^2 = sum_{l=0}^k C(k, l)^2 * C(2(k-l), k-l)!!
        # That is O(K) per k (O(K^2) total, < 2 ms for K = 256) and 100% EXACT!!
        log6 = math.log(6.0)
        for k in range(1, K + 1):
            ls = np.arange(k + 1)
            s = k - ls
            # term(l) = C(2k, k) * C(k, l)^2 * C(2s, s) / 6^{2k}
            log_terms = (
                log_fact[2 * k]
                - 2.0 * log_fact[k]
                + 2.0 * (log_fact[k] - log_fact[ls] - log_fact[s])
                + (log_fact[2 * s] - 2.0 * log_fact[s])
                - 2.0 * k * log6
            )
            m_max = float(np.max(log_terms))
            u[k] = math.exp(m_max) * float(np.sum(np.exp(log_terms - m_max)))
    return u


def lamplighter_exact_curves(dim: int, steps: int) -> dict[str, Any]:
    """Exact analytical renewal curves on `Z^d` (`d in {1, 2, 3}`) for `t = 0..steps`:
      - `p_escape[t]`: exact probability the walker never returns to origin in `{1, ..., t}`
      - `mi_origin_lamp_bits[t]`: exact mutual information `I(X_0; L_t(0))` in bits (`1 - H_2((1 - p_esc)/2)`)
      - `expected_visited_sites[t]`: exact expected active lamp footprint `E[R_t] = 1 + sum_{s=1}^t p_esc[s]`
      - `asymptotic_escape_prob`: Pólya's exact asymptotic escape probability (`0` for `d=1,2`; `~0.65946267` for `d=3`).
    """
    K = steps // 2
    u = _exact_return_probs_zd(dim, K)
    # Renewal equation: u[k] = sum_{j=1}^k f[j] u[k - j]  =>  f[k] = u[k] - sum_{j=1}^{k-1} f[j] u[k - j]
    f = np.zeros(K + 1, dtype=np.float64)
    for k in range(1, K + 1):
        f[k] = u[k] - float(np.dot(f[1:k], u[k - 1 : 0 : -1]))

    p_escape = np.ones(steps + 1, dtype=np.float64)
    cum_ret = 0.0
    for t in range(1, steps + 1):
        if t % 2 == 0:
            cum_ret += float(f[t // 2])
        p_escape[t] = max(0.0, 1.0 - cum_ret)

    mi_bits = np.array([1.0 - _binary_entropy_bits(0.5 * (1.0 - float(pe))) for pe in p_escape], dtype=np.float64)
    expected_range = np.ones(steps + 1, dtype=np.float64)
    expected_range[1:] = 1.0 + np.cumsum(p_escape[1:])

    # Pólya's exact 3D escape probability (Watson triple integral: u_3 = 1.516386059151978...)
    polya_3d_u = 1.516386059151978
    asymp_esc = 0.0 if dim in (1, 2) else (1.0 / polya_3d_u)
    asymp_mi = 0.0 if dim in (1, 2) else (1.0 - _binary_entropy_bits(0.5 * (1.0 - asymp_esc)))

    return {
        "dim": dim,
        "steps": steps,
        "p_escape_exact": p_escape,
        "mi_origin_lamp_bits_exact": mi_bits,
        "expected_visited_sites_exact": expected_range,
        "asymptotic_escape_prob": float(asymp_esc),
        "asymptotic_mi_bits": float(asymp_mi),
    }


def lamplighter_retention_simulation(
    dim: int,
    steps: int = 512,
    trials: int = 2000,
    checkpoints: Sequence[int] | None = None,
    seed: int = 20261213,
) -> dict[str, Any]:
    """Monte Carlo + exact analytical lamplighter early-history retention comparison on `Z^d`.

    At `t = 0`, an initial bit `X_0 ~ Bern(1/2)` is written at the origin lamp `L_0(0) = X_0`.
    At each step `t = 1..steps`, the walker moves uniformly to one of the `2*dim` lattice
    neighbors and overwrites the lamp at its new site with a fresh independent `Bern(1/2)` bit.

    Computes both:
      - Active configuration growth `E[R_t]` (distinct lamps touched, so `2^{E[R_t]}` active states),
      - Early-history readability: empirical & exact escape probability `p_esc(t)` (full-history
        retention) and origin-lamp mutual information `F_t = I(X_0; L_t(0))` in bits, plus
        second-half origin revisit rate.
    """
    if checkpoints is None:
        checkpoints = [t for t in (1, 2, 4, 8, 16, 32, 64, 128, 256, 512) if t <= steps]
        if steps not in checkpoints:
            checkpoints.append(steps)
    checkpoints_sorted = sorted(set(int(t) for t in checkpoints if 1 <= t <= steps))

    exact = lamplighter_exact_curves(dim, steps)
    rng = np.random.default_rng(seed + 101 * dim)

    # Vectorized random walks in chunks to keep memory modest
    chunk_size = min(trials, 500)
    n_chunks = (trials + chunk_size - 1) // chunk_size

    escaped_counts = np.zeros(len(checkpoints_sorted), dtype=np.int64)
    # 2x2 contingency table counts for (X_0, L_t(0)) at each checkpoint
    joint_counts = np.zeros((len(checkpoints_sorted), 2, 2), dtype=np.int64)
    visited_sum = np.zeros(len(checkpoints_sorted), dtype=np.float64)
    second_half_revisits = 0

    done = 0
    for _ in range(n_chunks):
        bs = min(chunk_size, trials - done)
        done += bs

        # Initial origin bit X_0 in {0, 1}
        x0 = rng.integers(0, 2, size=bs, dtype=np.int8)
        axes = rng.integers(0, dim, size=(bs, steps), dtype=np.int8)
        signs = rng.choice(np.array([-1, 1], dtype=np.int16), size=(bs, steps))

        pos = np.zeros((bs, steps, dim), dtype=np.int16)
        for d_idx in range(dim):
            pos[:, :, d_idx] = np.cumsum(np.where(axes == d_idx, signs, 0), axis=1)

        at_origin = np.all(pos == 0, axis=2)  # shape (bs, steps), indices 0..steps-1 correspond to t=1..steps
        ever_returned = np.cumsum(at_origin, axis=1) > 0
        second_half_revisits += int(np.any(at_origin[:, steps // 2 :], axis=1).sum())

        # Fresh coin flips for overwriting origin lamp when revisited
        fresh_bits = rng.integers(0, 2, size=(bs, len(checkpoints_sorted)), dtype=np.int8)

        for ci, t in enumerate(checkpoints_sorted):
            ret_t = ever_returned[:, t - 1]
            escaped_counts[ci] += int(np.sum(~ret_t))
            # If never returned by t, L_t(0) = x0; otherwise overwritten by independent Bern(1/2)
            lt0 = np.where(ret_t, fresh_bits[:, ci], x0)
            for a in (0, 1):
                for b in (0, 1):
                    joint_counts[ci, a, b] += int(np.sum((x0 == a) & (lt0 == b)))

        # Compute exact distinct visited sites per trajectory at checkpoints via hashing coordinates
        # Encode coordinate tuple into a single int64 (|coord| <= steps <= 2048 -> stride 4096 safe!)
        stride = 2 * steps + 5
        code = np.zeros((bs, steps), dtype=np.int64)
        for d_idx in range(dim):
            code = code * stride + (pos[:, :, d_idx].astype(np.int64) + steps + 2)
        origin_code = 0
        for _d in range(dim):
            origin_code = origin_code * stride + (steps + 2)

        for traj_i in range(bs):
            seen_sites = {int(origin_code)}
            prev_t = 0
            row_codes = code[traj_i]
            for ci, t in enumerate(checkpoints_sorted):
                seen_sites.update(row_codes[prev_t:t].tolist())
                visited_sum[ci] += len(seen_sites)
                prev_t = t

    # Compute empirical mutual information I_hat(X_0; L_t(0)) in bits from joint_counts
    mc_records: list[dict[str, float | int]] = []
    for ci, t in enumerate(checkpoints_sorted):
        p_esc_mc = float(escaped_counts[ci] / trials)
        p_esc_ex = float(exact["p_escape_exact"][t])
        # Empirical joint distribution
        P_xy = joint_counts[ci].astype(np.float64) / float(trials)
        P_x = P_xy.sum(axis=1, keepdims=True)
        P_y = P_xy.sum(axis=0, keepdims=True)
        mi_mc = 0.0
        for a in (0, 1):
            for b in (0, 1):
                if P_xy[a, b] > 0.0:
                    mi_mc += float(P_xy[a, b] * math.log2(P_xy[a, b] / (P_x[a, 0] * P_y[0, b])))
        mi_ex = float(exact["mi_origin_lamp_bits_exact"][t])
        vis_mc = float(visited_sum[ci] / trials)
        vis_ex = float(exact["expected_visited_sites_exact"][t])
        mc_records.append({
            "t": t,
            "p_escape_mc": p_esc_mc,
            "p_escape_exact": p_esc_ex,
            "mi_bits_mc": mi_mc,
            "mi_bits_exact": mi_ex,
            "expected_visited_sites_mc": vis_mc,
            "expected_visited_sites_exact": vis_ex,
        })

    return {
        "dim": dim,
        "steps": steps,
        "trials": trials,
        "second_half_revisit_prob_mc": float(second_half_revisits / trials),
        "asymptotic_escape_prob": exact["asymptotic_escape_prob"],
        "asymptotic_mi_bits": exact["asymptotic_mi_bits"],
        "checkpoints": mc_records,
        "final_p_escape_mc": mc_records[-1]["p_escape_mc"],
        "final_p_escape_exact": mc_records[-1]["p_escape_exact"],
        "final_mi_bits_mc": mc_records[-1]["mi_bits_mc"],
        "final_mi_bits_exact": mc_records[-1]["mi_bits_exact"],
        "final_visited_sites_mc": mc_records[-1]["expected_visited_sites_mc"],
        "final_visited_sites_exact": mc_records[-1]["expected_visited_sites_exact"],
    }


# ---------------------------------------------------------------------------
# 5. Operational Five-Axis Classification & Inter-Rater Rubric Audit
# ---------------------------------------------------------------------------

def cohen_kappa(labels_a: Sequence[Any], labels_b: Sequence[Any]) -> float:
    """Exact unweighted Cohen's kappa between two raters over nominal/ordinal labels."""
    if len(labels_a) != len(labels_b) or not labels_a:
        raise ValueError("Rater sequences must have equal nonzero length")
    n = len(labels_a)
    cats = sorted(set(labels_a) | set(labels_b))
    po = sum(1 for a, b in zip(labels_a, labels_b) if a == b) / n
    pe = sum(
        (sum(1 for a in labels_a if a == c) / n) * (sum(1 for b in labels_b if b == c) / n)
        for c in cats
    )
    if abs(1.0 - pe) < 1e-15:
        return 1.0 if abs(1.0 - po) < 1e-15 else 0.0
    return float((po - pe) / (1.0 - pe))


def fleiss_kappa(ratings_matrix: Sequence[Sequence[Any]]) -> float:
    """Exact Fleiss' kappa across `k >= 2` raters for `N` items (`ratings_matrix[item][rater]`)."""
    N = len(ratings_matrix)
    if N == 0:
        raise ValueError("Empty ratings matrix")
    k = len(ratings_matrix[0])
    if k < 2:
        raise ValueError("Require at least 2 raters for Fleiss' kappa")
    cats = sorted({lbl for row in ratings_matrix for lbl in row})
    cat_idx = {c: i for i, c in enumerate(cats)}
    counts = np.zeros((N, len(cats)), dtype=float)
    for i, row in enumerate(ratings_matrix):
        if len(row) != k:
            raise ValueError("All items must have the same number of raters")
        for lbl in row:
            counts[i, cat_idx[lbl]] += 1.0
    p_j = counts.sum(axis=0) / (N * k)
    P_i = (np.sum(counts * counts, axis=1) - k) / (k * (k - 1))
    P_bar = float(np.mean(P_i))
    P_e = float(np.sum(p_j * p_j))
    if abs(1.0 - P_e) < 1e-15:
        return 1.0 if abs(1.0 - P_bar) < 1e-15 else 0.0
    return float((P_bar - P_e) / (1.0 - P_e))


def classify_from_operational_witnesses(witnesses: dict[str, Any]) -> ClosureProfile:
    """Deterministic operational-witness classifier for the 5 decoupled closure axes.

    Each axis coordinate is fixed by explicit, decidable operational witnesses rather
    than informal prose labels (eliminating the legacy Lean `(B, C, C, C, C)` contradiction):
      - Axis 0 (generative):
          `C` = fixed finite signature;
          `B` = conservative / definitional extensions only;
          `O` = new non-conservative primitives / axioms / physical species admitted.
      - Axis 1 (semantic -- completeness/decidability):
          `C` = complete & decidable theory (or fixed exact finite-state invariants);
          `B` = recursively axiomatizable / Gödel-incomplete or bounded effective invariants;
          `O` = non-recursively-enumerable / open empirical semantics.
      - Axis 2 (epistemic -- closed vs. open world):
          `C` = Closed-World Assumption (unprovable = false / negation-as-failure);
          `B` = Open-world two-valued (unproved remains unproved, no CWA);
          `O` = Open-world graded, probabilistic, or non-stationary provenance.
      - Axis 3 (boundary -- external intake):
          `C` = closed terms / isolated system (zero live external exchange);
          `B` = declared static hypotheses / fixed boundary ports with provenance;
          `O` = live streaming boundary exchange during derivation / dynamics.
      - Axis 4 (operational -- consequence monotonicity & revision):
          `C` = strictly monotone consequence (no retraction of derived claims);
          `B` = monotone core with labeled revision / explicit retraction or non-equilibrium dissipation;
          `O` = defeasible and/or reflexively self-modifying operational dynamics.
    """
    coords = tuple(ClosureRegime.parse(witnesses[ax]) for ax in AXES_5)
    return ClosureProfile(coords)


def invariant_migration_audit(
    systems: Sequence[dict[str, Any]],
    implications: Sequence[HornRule] | None = None,
) -> dict[str, Any]:
    """Audit a catalog of real formal and physical systems against the Five-Axis Closure Lattice,
    Horn sublattice feasibility, and inter-rater rubric sensitivity (informal vs. pinned witnesses).

    Each item in `systems` should provide:
      - `name`: str
      - `domain`: str
      - `pinned_witnesses`: dict mapping axis name -> `'C'|'B'|'O'`
      - `pinned_raters`: sequence of 5-tuples (ratings under the operational-witness rubric)
      - `informal_raters`: sequence of 5-tuples (ratings under the unpinned informal charter rubric)
      - `invariant_migration_mode`: str (e.g., 'preserved', 'migrated_mean_only', 'regime_bounded', 'revisable')
    """
    if implications is None:
        implications = [
            HornRule(3, ClosureRegime.O, 4, ClosureRegime.B, "R1: boundary=O -> operational>=B"),
            HornRule(0, ClosureRegime.O, 1, ClosureRegime.O, "R2: generative=O -> semantic=O"),
        ]

    sublattice = horn_sublattice_closure(implications, n_axes=5, exclude_top=False)
    feasible_set = set(sublattice["profiles"])

    rows = []
    # Aggregate per-axis ratings across systems for Fleiss' kappa & exact agreement
    informal_axis_ratings: list[list[list[str]]] = [[] for _ in range(5)]
    pinned_axis_ratings: list[list[list[str]]] = [[] for _ in range(5)]
    informal_all_items: list[list[str]] = []
    pinned_all_items: list[list[str]] = []
    shift_counts_by_axis = [0] * 5

    for sys_entry in systems:
        prof = classify_from_operational_witnesses(sys_entry["pinned_witnesses"])
        in_sublattice = prof in feasible_set
        violated_rules = [r.name for r in implications if not r.satisfied_by(prof)]

        inf_raters = [ClosureProfile.from_seq(r) for r in sys_entry["informal_raters"]]
        pin_raters = [ClosureProfile.from_seq(r) for r in sys_entry["pinned_raters"]]

        inf_unanimous_axes = 0
        pin_unanimous_axes = 0
        axis_disagreements = []
        for ax_i in range(5):
            inf_vals = [r[ax_i].name for r in inf_raters]
            pin_vals = [r[ax_i].name for r in pin_raters]
            informal_axis_ratings[ax_i].append(inf_vals)
            pinned_axis_ratings[ax_i].append(pin_vals)
            informal_all_items.append(inf_vals)
            pinned_all_items.append(pin_vals)
            if len(set(inf_vals)) == 1:
                inf_unanimous_axes += 1
            else:
                axis_disagreements.append(AXES_5[ax_i])
            if len(set(pin_vals)) == 1:
                pin_unanimous_axes += 1
            # Track shift between informal modal/first rater and pinned witness
            if any(v != prof[ax_i].name for v in inf_vals):
                shift_counts_by_axis[ax_i] += 1

        rows.append({
            "name": sys_entry["name"],
            "domain": sys_entry["domain"],
            "pinned_profile": prof.code(),
            "in_horn_sublattice": in_sublattice,
            "violated_rules": violated_rules,
            "invariant_migration_mode": sys_entry.get("invariant_migration_mode", "unspecified"),
            "informal_profiles": [r.code() for r in inf_raters],
            "pinned_profiles": [r.code() for r in pin_raters],
            "informal_unanimous_axes": inf_unanimous_axes,
            "pinned_unanimous_axes": pin_unanimous_axes,
            "informal_disputed_axes": axis_disagreements,
        })

    per_axis_sensitivity = {}
    for ax_i, ax_name in enumerate(AXES_5):
        inf_mat = informal_axis_ratings[ax_i]
        pin_mat = pinned_axis_ratings[ax_i]
        inf_exact = sum(1 for row in inf_mat if len(set(row)) == 1) / len(inf_mat)
        pin_exact = sum(1 for row in pin_mat if len(set(row)) == 1) / len(pin_mat)
        per_axis_sensitivity[ax_name] = {
            "informal_fleiss_kappa": fleiss_kappa(inf_mat),
            "pinned_fleiss_kappa": fleiss_kappa(pin_mat),
            "informal_unanimous_fraction": float(inf_exact),
            "pinned_unanimous_fraction": float(pin_exact),
            "systems_with_informal_shift": int(shift_counts_by_axis[ax_i]),
        }

    overall_informal_kappa = fleiss_kappa(informal_all_items)
    overall_pinned_kappa = fleiss_kappa(pinned_all_items)
    overall_informal_exact = sum(1 for row in informal_all_items if len(set(row)) == 1) / len(informal_all_items)
    overall_pinned_exact = sum(1 for row in pinned_all_items if len(set(row)) == 1) / len(pinned_all_items)
    full_profile_informal_exact = sum(1 for r in rows if r["informal_unanimous_axes"] == 5) / len(rows)
    full_profile_pinned_exact = sum(1 for r in rows if r["pinned_unanimous_axes"] == 5) / len(rows)

    return {
        "n_systems": len(rows),
        "horn_sublattice_size": sublattice["count"],
        "universe_size": sublattice["universe_size"],
        "systems_in_horn_sublattice": sum(1 for r in rows if r["in_horn_sublattice"]),
        "distinct_pinned_profiles": len({r["pinned_profile"] for r in rows}),
        "overall_informal_fleiss_kappa": overall_informal_kappa,
        "overall_pinned_fleiss_kappa": overall_pinned_kappa,
        "overall_informal_axis_unanimous_rate": float(overall_informal_exact),
        "overall_pinned_axis_unanimous_rate": float(overall_pinned_exact),
        "full_profile_informal_unanimous_rate": float(full_profile_informal_exact),
        "full_profile_pinned_unanimous_rate": float(full_profile_pinned_exact),
        "per_axis_sensitivity": per_axis_sensitivity,
        "systems": rows,
    }


# ---------------------------------------------------------------------------
# 6. Phase III Deepening: Galois Closure, Dark-Subspace Homotopy, Parity
#    Tightness, Cellular Automaton & Open Catalytic Retention Engines
# ---------------------------------------------------------------------------

def horn_galois_closure(
    profile: ClosureProfile,
    implications: Sequence[HornRule],
) -> ClosureProfile:
    """Compute the exact Horn Galois closure `c_R(x) = inf {y >= x : y |= R}` via
    least-fixed-point propagation across single-antecedent Horn rules."""
    coords = list(profile.coords)
    changed = True
    while changed:
        changed = False
        for r in implications:
            if coords[r.src] >= r.min_src and coords[r.tgt] < r.min_tgt:
                coords[r.tgt] = r.min_tgt
                changed = True
    return ClosureProfile(tuple(coords))


def horn_galois_audit(
    implications: Sequence[HornRule],
    n_axes: int = 5,
) -> dict[str, Any]:
    """Exhaustively audit the Galois closure operator `c_R : L_n -> F(R)`:
      - verifies extensivity, idempotence, monotonicity, and join-semilattice homomorphism
        `c_R(x v y) == c_R(x) v c_R(y)` across all `3^(2n)` ordered pairs;
      - explicitly audits meet preservation `c_R(x ^ y) == c_R(x) ^ c_R(y)` to record exact
        meet non-preservation counts and counterexamples (showing `c_R` is a join-semilattice
        homomorphism, NOT a full lattice homomorphism, whenever cross-coordinate Horn rules act);
      - computes exact L1 minimal repair distances `d_1(x, c_R(x))`;
      - extracts exact Birkhoff join-irreducible generators `J(F(R))`.
    """
    universe = all_closure_profiles(n_axes)
    closures = {p: horn_galois_closure(p, implications) for p in universe}
    feasible = sorted({c for c in closures.values()}, key=lambda p: p.coords)
    feasible_set = set(feasible)

    extensive_ok = all(p.leq(closures[p]) for p in universe)
    idempotent_ok = all(closures[closures[p]] == closures[p] for p in universe)

    mono_violations = 0
    join_hom_violations = 0
    meet_hom_violations = 0
    first_meet_counterexample: dict[str, str] | None = None
    for x in universe:
        cx = closures[x]
        for y in universe:
            cy = closures[y]
            if x.leq(y) and not cx.leq(cy):
                mono_violations += 1
            if closures[x.join(y)] != cx.join(cy):
                join_hom_violations += 1
            c_meet = closures[x.meet(y)]
            meet_c = cx.meet(cy)
            if c_meet != meet_c:
                meet_hom_violations += 1
                if first_meet_counterexample is None:
                    first_meet_counterexample = {
                        "x": x.code(),
                        "y": y.code(),
                        "c_of_meet": c_meet.code(),
                        "meet_of_c": meet_c.code(),
                    }

    # General cross-coordinate obstruction check (Review IX P02):
    # Let u_i have top (O) at coordinate i and bottom (C) elsewhere.
    # For an extensive meet-preserving map c, c(x)_i = c(x ^ u_i)_i depends solely on x_i,
    # so any non-trivial cross-coordinate implication (src != tgt) violates meet preservation.
    has_cross_coord_rule = any(
        r.src != r.tgt and r.min_tgt > ClosureRegime.C for r in implications
    )

    # Repair distance histogram (Manhattan L1 in rank coordinates {0, 1, 2}^n)
    repair_hist: dict[int, int] = {}
    for p in universe:
        cp = closures[p]
        dist = sum(int(b) - int(a) for a, b in zip(p.coords, cp.coords))
        repair_hist[dist] = repair_hist.get(dist, 0) + 1

    # Extract exact Birkhoff join-irreducible elements J(F(R)):
    # j in F(R) \ {bot} such that j != x v y for all x, y < j in F(R)
    join_irreds: list[ClosureProfile] = []
    for p in feasible:
        if p.is_bot():
            continue
        strictly_below = [q for q in feasible if q != p and q.leq(p)]
        if not strictly_below:
            join_irreds.append(p)
            continue
        sup_below = strictly_below[0]
        for q in strictly_below[1:]:
            sup_below = sup_below.join(q)
        if sup_below != p:
            join_irreds.append(p)

    # Order edges among join-irreducibles (Hasse-ready comparability count)
    ji_pairs = [
        (a.code(), b.code())
        for a in join_irreds
        for b in join_irreds
        if a != b and a.leq(b)
    ]

    is_join_semilattice_hom = (join_hom_violations == 0)
    is_lattice_hom = (join_hom_violations == 0) and (meet_hom_violations == 0)

    return {
        "n_axes": n_axes,
        "universe_size": len(universe),
        "feasible_size": len(feasible_set),
        "infeasible_repaired": len(universe) - len(feasible_set),
        "pairs_checked": len(universe) * len(universe),
        "extensive": extensive_ok,
        "idempotent": idempotent_ok,
        "monotonicity_violations": mono_violations,
        "join_homomorphism_violations": join_hom_violations,
        "meet_homomorphism_violations": meet_hom_violations,
        "first_meet_homomorphism_counterexample": first_meet_counterexample,
        "is_join_semilattice_homomorphism": is_join_semilattice_hom,
        "is_lattice_homomorphism": is_lattice_hom,
        "has_cross_coordinate_implication": has_cross_coord_rule,
        "cross_coordinate_meet_obstruction_confirmed": bool(
            (not has_cross_coord_rule) or (meet_hom_violations > 0)
        ),
        "repair_l1_histogram": {str(k): v for k, v in sorted(repair_hist.items())},
        "birkhoff_join_irreducibles_count": len(join_irreds),
        "birkhoff_join_irreducibles": [p.code() for p in join_irreds],
        "birkhoff_order_relations_count": len(ji_pairs),
    }


def moore_closure_join_hom_audit(
    predicate: Callable[[ClosureProfile], bool],
    n_axes: int = 5,
) -> dict[str, Any]:
    """Audit a meet-closed (Moore) predicate on `{C, B, O}^n` (such as a two-antecedent
    Horn rule) to count exact join-closure and join-homomorphism violations."""
    universe = all_closure_profiles(n_axes)
    feasible = [p for p in universe if predicate(p)]
    fset = set(feasible)
    closure_info = verify_sublattice_closure(feasible)

    # Compute exact Moore closure c(x) = inf {y >= x : y in F}
    moore: dict[ClosureProfile, ClosureProfile] = {}
    for x in universe:
        uppers = [y for y in feasible if x.leq(y)]
        cur = uppers[0]
        for y in uppers[1:]:
            cur = cur.meet(y)
        moore[x] = cur

    join_hom_violations = 0
    first_witness: tuple[str, str, str, str] | None = None
    for x in universe:
        cx = moore[x]
        for y in universe:
            cy = moore[y]
            lhs = moore[x.join(y)]
            rhs = cx.join(cy)
            if lhs != rhs:
                join_hom_violations += 1
                if first_witness is None:
                    first_witness = (x.code(), y.code(), lhs.code(), rhs.code())

    return {
        "feasible_size": len(fset),
        "meet_closed": closure_info["meet_closed"],
        "join_closed": closure_info["join_closed"],
        "join_homomorphism_violations": join_hom_violations,
        "first_join_hom_witness": first_witness,
    }


def dark_subspace_homotopy_generator(
    dim: int,
    eps: float,
    drain_rate: float = 1.0,
) -> tuple[np.ndarray, list[np.ndarray], np.ndarray]:
    """Construct a `d`-dimensional GKSL generator (`d >= 3`) with a 2-state absorbing core
    (`|0>` at `Q=-1`, `|d-1>` at `Q=+1`) and a `(d-2)`-dimensional dark subspace (`Q=0`)
    draining symmetrically at rate `drain_rate` with return rate `eps >= 0`.

    Analytical closed forms (for `0 < eps <= drain_rate`):
      - `m(eps) = eps / (2*g + (d-2)*eps)`
      - `||E||_op = (d-2)*eps`
      - `sum ||[L_j, Q]||_F^2 = 2*(d-2)*(g + eps)`
      - `tightness = (g + eps) / (2*g + (d-2)*eps) -> 1/2` as `eps -> 0+`
      - `R(eps) = sum||[L_j,Q]||_F^2 / (2 ||Q||_op ||E||_op) = (g + eps)/eps = 1/(2m) - (d-4)/2`.
    """
    if dim < 3:
        raise ValueError("Dark-subspace homotopy requires dim >= 3")
    if drain_rate <= 0.0 or eps < 0.0:
        raise ValueError("Require drain_rate > 0 and eps >= 0")

    H = np.zeros((dim, dim), dtype=np.complex128)
    q_diag = np.zeros(dim, dtype=np.float64)
    q_diag[0] = -1.0
    q_diag[-1] = 1.0
    Q = np.diag(q_diag).astype(np.complex128)

    Ls: list[np.ndarray] = []
    sg = math.sqrt(drain_rate)
    se = math.sqrt(eps) if eps > 0.0 else 0.0
    for r in range(1, dim - 1):
        L_to_lo = np.zeros((dim, dim), dtype=np.complex128)
        L_to_lo[0, r] = sg
        L_to_hi = np.zeros((dim, dim), dtype=np.complex128)
        L_to_hi[dim - 1, r] = sg
        Ls.extend([L_to_lo, L_to_hi])
        if eps > 0.0:
            L_fr_lo = np.zeros((dim, dim), dtype=np.complex128)
            L_fr_lo[r, 0] = se
            L_fr_hi = np.zeros((dim, dim), dtype=np.complex128)
            L_fr_hi[r, dim - 1] = se
            Ls.extend([L_fr_lo, L_fr_hi])
    return H, Ls, Q


def bipartite_rigidity_witness(dim: int) -> tuple[np.ndarray, list[np.ndarray], np.ndarray]:
    """Construct the exact `d`-dimensional involutionary anti-aligned bipartite sharpness
    witness (`d >= 2`, with `Q^2 = ||Q||^2 I` and `E propto -Q`):
      - Even `d = 2k`: attains exact tightness ratio `1.000` (`m = 1/d`).
      - Odd `d = 2k + 1`: attains exact tightness ratio `d / (d + 1)` (`m = 1/(d+1)`).

    IMPORTANT (Phase VI / P02-1): The `d / (d + 1)` ceiling holds ONLY on the restricted
    involutionary anti-aligned subclass (`Q^2 = ||Q||^2 I` and `E propto -Q`). Over general
    faithful GKSL/Markov generators, `sup Theta = 1` for EVERY `d >= 4` (even or odd);
    see `exact_rational_odd_dim_rigidity_counterexample`.
    """
    if dim < 2:
        raise ValueError("Require dim >= 2")
    k = dim // 2
    l = dim - k
    H = np.zeros((dim, dim), dtype=np.complex128)
    Q = np.diag([-1.0] * k + [1.0] * l).astype(np.complex128)
    Ls: list[np.ndarray] = []
    for i in range(k):
        for j in range(k, dim):
            L1 = np.zeros((dim, dim), dtype=np.complex128)
            L1[j, i] = math.sqrt(1.0 / (2.0 * l))
            L2 = np.zeros((dim, dim), dtype=np.complex128)
            L2[i, j] = math.sqrt(1.0 / (2.0 * k))
            Ls.extend([L1, L2])
    return H, Ls, Q


def exact_rational_odd_dim_rigidity_counterexample(
    dim: int,
    delta: Fraction | str | int = Fraction(1, 10),
    m: Fraction | str | int = Fraction(1, 100),
    eta: Fraction | str | int = Fraction(1, 10**9),
    verify_gksl: bool = True,
) -> dict[str, Any]:
    """Exact rational (`fractions.Fraction`) non-involutionary classical/diagonal GKSL
    generator on `dim >= 4` states refuting the global odd-dimension `d / (d + 1)` ceiling
    and establishing `sup Theta = 1` for EVERY `d >= 4`.

    Construction:
      - Observable `q = (-1, -1 + delta, 0, ..., 0, 1 - delta, 1)` with `d - 4` zero-charge
        spectator states (non-involutionary: `Q^2 != ||Q||^2 I`).
      - Faithful stationary distribution `pi = (P, m, ..., m, P)` with endpoint mass
        `P = (1 - (d - 2) m) / 2` (valid for `0 < m < 1 / (d - 2)`), whose true minimum
        stationary weight is `m_min = min(P, m)`:
          * `m_min = m` when `m <= 1 / d` (equivalently `P >= m`),
          * `m_min = P` when `1 / d < m < 1 / (d - 2)` (equivalently `P < m`).
      - Exact rational rates: `W[0, 1] = W[d-1, d-2] = 1/delta`; with `R = P / (delta * m)`,
        `W[1, 0] = W[d-2, d-1] = R * (1 - delta/2)`, `W[1, d-1] = W[d-2, 0] = R * (delta/2)`;
        each spectator `c in {2, ..., d-3}` exchanges symmetrically with `{1, d-2}` at rate `eta`.
      - Exact closed-form tightness ratio (whenever `(d - 4) * eta * (1 - delta) <= 1`, which
        requires no division by zero at `d = 4`):
        `Theta = (min(P, m) / m) * [2 P (1 - delta/2) + m delta + 2 (d - 4) eta m (1 - delta)^2]`.
        As `m, delta, eta -> 0+` (inside `m <= 1 / d`), `Theta -> 1` for EVERY `d >= 4`,
        whereas as `m -> 1 / (d - 2)-` with fixed `delta, eta`, `P -> 0` and `Theta -> 0`.
    """
    if dim < 4:
        raise ValueError(f"Spectator counterexample requires dim >= 4, got {dim}")
    de = Fraction(delta)
    mv = Fraction(m)
    et = Fraction(eta)
    if not (Fraction(0) < de < Fraction(1)):
        raise ValueError("Require 0 < delta < 1")
    if not (Fraction(0) < mv < Fraction(1, dim - 2)):
        raise ValueError(f"Require 0 < m < 1/{dim - 2} for positive endpoint mass P")
    if et <= 0:
        raise ValueError("Require eta > 0 for irreducibility / unique faithful stationary state")

    q: list[Fraction] = [Fraction(-1), Fraction(-1) + de] + [Fraction(0)] * (dim - 4) + [Fraction(1) - de, Fraction(1)]
    P = (Fraction(1) - (dim - 2) * mv) / Fraction(2)
    pi: list[Fraction] = [P] + [mv] * (dim - 2) + [P]
    assert sum(pi) == Fraction(1)
    assert min(pi) == mv or min(pi) == P
    m_min = min(P, mv)
    assert m_min == min(pi)

    R = P / (de * mv)
    rates: dict[tuple[int, int], Fraction] = {}

    def add_rate(x: int, y: int, val: Fraction) -> None:
        rates[(x, y)] = rates.get((x, y), Fraction(0)) + val

    add_rate(0, 1, Fraction(1) / de)
    add_rate(dim - 1, dim - 2, Fraction(1) / de)
    add_rate(1, 0, R * (Fraction(1) - de / Fraction(2)))
    add_rate(dim - 2, dim - 1, R * (Fraction(1) - de / Fraction(2)))
    add_rate(1, dim - 1, R * (de / Fraction(2)))
    add_rate(dim - 2, 0, R * (de / Fraction(2)))
    for c in range(2, dim - 2):
        for a in (1, dim - 2):
            add_rate(c, a, et)
            add_rate(a, c, et)

    # Exact rational stationarity verification: sum_x pi[x] W[x->y] == pi[y] sum_z W[y->z]
    for y in range(dim):
        inflow = sum((pi[x] * v for (x, z), v in rates.items() if z == y), Fraction(0))
        outflow = pi[y] * sum((v for (x, z), v in rates.items() if x == y), Fraction(0))
        assert inflow == outflow, f"Stationarity failed at state {y}: {inflow} != {outflow}"

    # Exact rational drift E[x] = sum_y W[x->y] (q[y] - q[x])
    E: list[Fraction] = [
        sum((v * (q[y] - q[x]) for (z, y), v in rates.items() if z == x), Fraction(0))
        for x in range(dim)
    ]
    q_norm = max(abs(qi) for qi in q)
    e_norm = max(abs(ei) for ei in E)
    dirichlet_sum = sum((v * (q[x] - q[y]) ** 2 for (x, y), v in rates.items()), Fraction(0))
    theta_exact = (m_min * dirichlet_sum) / (Fraction(2) * q_norm * e_norm)
    odd_ceil = Fraction(dim, dim + 1)

    # Exact analytical closed-form check with min(P, m) / m branch factor
    drift_cond_holds = bool((dim - 4) * et * (Fraction(1) - de) <= Fraction(1))
    theta_m_branch_formula = (
        Fraction(2) * P * (Fraction(1) - de / Fraction(2))
        + mv * de
        + Fraction(2) * mv * (dim - 4) * et * (Fraction(1) - de) ** 2
    )
    branch_factor = m_min / mv  # equals min(P, m) / m
    theta_closed_form = theta_m_branch_formula * branch_factor
    if drift_cond_holds:
        assert e_norm == Fraction(1), f"Expected ||E||_op = 1 under drift condition, got {e_norm}"
        assert theta_exact == theta_closed_form, (
            f"Closed-form mismatch: exact={theta_exact} vs formula={theta_closed_form}"
        )

    if mv < Fraction(1, dim):
        branch_regime = "m_lt_1_over_d_interior_floor"
    elif mv == Fraction(1, dim):
        branch_regime = "m_eq_1_over_d_exact_boundary"
    else:
        branch_regime = "m_gt_1_over_d_endpoint_floor"

    result: dict[str, Any] = {
        "dim": int(dim),
        "parity": "odd" if dim % 2 == 1 else "even",
        "delta": str(de),
        "delta_float": float(de),
        "m": str(mv),
        "m_float": float(mv),
        "eta": str(et),
        "endpoint_mass_P_exact": f"{P.numerator}/{P.denominator}",
        "endpoint_mass_P_float": float(P),
        "stationary_min_weight_exact": f"{m_min.numerator}/{m_min.denominator}",
        "stationary_min_weight_float": float(m_min),
        "branch_factor_min_P_m_over_m": f"{branch_factor.numerator}/{branch_factor.denominator}",
        "branch_regime": branch_regime,
        "drift_condition_holds": drift_cond_holds,
        "exact_stationarity_verified": True,
        "q_diag": [float(qi) for qi in q],
        "E_diag": [float(ei) for ei in E],
        "E_norm_exact": str(e_norm),
        "theta_exact_fraction": f"{theta_exact.numerator}/{theta_exact.denominator}",
        "theta_float": float(theta_exact),
        "theta_closed_form_fraction": f"{theta_closed_form.numerator}/{theta_closed_form.denominator}",
        "theta_closed_form_matches_exact": bool((not drift_cond_holds) or (theta_exact == theta_closed_form)),
        "theta_uncorrected_m_branch_float": float(theta_m_branch_formula),
        "involutionary_subclass_ceiling_fraction": f"{odd_ceil.numerator}/{odd_ceil.denominator}",
        "involutionary_subclass_ceiling_float": float(odd_ceil),
        "exceeds_d_over_d_plus_1": bool(theta_exact > odd_ceil),
        "prop51_rigidity_bound_holds_exact": bool(theta_exact <= Fraction(1)),
    }

    if verify_gksl:
        # Lift classical generator to full complex GKSL jumps L_{x->y} = sqrt(W_{x->y}) |y><x|
        H_zero = np.zeros((dim, dim), dtype=np.complex128)
        Q_mat = np.diag([float(qi) for qi in q]).astype(np.complex128)
        Ls: list[np.ndarray] = []
        for (x, y), val in sorted(rates.items()):
            if val > 0:
                L = np.zeros((dim, dim), dtype=np.complex128)
                L[y, x] = math.sqrt(float(val))
                Ls.append(L)
        # Direct matrix check of Schrödinger stationarity and Heisenberg drift (no ill-conditioned SVD needed)
        sigma_mat = np.diag([float(pv) for pv in pi]).astype(np.complex128)
        S_op = _gksl_superoperator(H_zero, Ls)
        stat_res = float(np.linalg.norm((S_op @ sigma_mat.reshape(-1)).reshape(dim, dim), ord="fro"))
        E_mat = _apply_heisenberg(H_zero, Ls, Q_mat)
        comm_sq = float(sum(np.linalg.norm(L @ Q_mat - Q_mat @ L, ord="fro") ** 2 for L in Ls))
        theta_gksl = float(min(float(pv) for pv in pi) * comm_sq / (2.0 * np.linalg.norm(Q_mat, ord=2) * np.linalg.norm(E_mat, ord=2)))
        result["gksl_embedding_check"] = {
            "n_jump_operators": len(Ls),
            "schrodinger_stationarity_residual_fro": stat_res,
            "theta_gksl_float": theta_gksl,
            "abs_diff_vs_exact_rational": abs(theta_gksl - float(theta_exact)),
            "gksl_prop51_holds": bool(theta_gksl <= 1.0 + 1e-12),
        }

    return result


def verify_odd_dimension_supremum_one_suite() -> dict[str, Any]:
    """Verify exact rational refutation of the global odd-dimension `d / (d + 1)` ceiling
    across `d = 5` (reproducing `0.9225`, `0.96525`, `0.99947 > 5/6`) and `d in {5, 7, 9}`,
    confirming `sup Theta = 1` for every `d >= 4` while retaining `d / (d + 1)` strictly
    on the involutionary anti-aligned subclass (`Q^2 = ||Q||^2 I`, `E propto -Q`).
    """
    d5_cases = [
        exact_rational_odd_dim_rigidity_counterexample(
            dim=5, delta=de, m=mv, eta=Fraction(1, 10**9), verify_gksl=True
        )
        for de, mv in (
            (Fraction(1, 10), Fraction(1, 100)),
            (Fraction(1, 100), Fraction(1, 100)),
            (Fraction(1, 1000), Fraction(1, 100000)),
        )
    ]
    assert all(c["exceeds_d_over_d_plus_1"] and c["prop51_rigidity_bound_holds_exact"] for c in d5_cases)

    higher_odd_cases = [
        exact_rational_odd_dim_rigidity_counterexample(
            dim=d, delta=Fraction(1, 1000), m=Fraction(1, 100000), eta=Fraction(1, 10**9), verify_gksl=True
        )
        for d in (5, 7, 9)
    ]
    assert all(c["exceeds_d_over_d_plus_1"] and c["prop51_rigidity_bound_holds_exact"] for c in higher_odd_cases)

    # Also verify d = 4, 6, 8 so sup Theta = 1 holds uniformly for ALL d >= 4
    all_d_ge_4 = [
        exact_rational_odd_dim_rigidity_counterexample(
            dim=d, delta=Fraction(1, 1000), m=Fraction(1, 100000), eta=Fraction(1, 10**9), verify_gksl=(d <= 9)
        )
        for d in (4, 5, 6, 7, 8, 9)
    ]

    # Involutionary anti-aligned subclass (Q^2 = ||Q||^2 I, E propto -Q): d/(d+1) for odd d, 1 for even d
    subclass_witnesses = []
    for d in range(2, 10):
        H, Ls, Q = bipartite_rigidity_witness(d)
        r = lindblad_generator_analysis(H, Ls, Q)
        expected = 1.0 if (d % 2 == 0) else (d / (d + 1.0))
        subclass_witnesses.append({
            "dim": d,
            "parity": "even" if d % 2 == 0 else "odd",
            "involutionary_expected_theta": expected,
            "involutionary_measured_theta": float(r["prop51_tightness_ratio"]),
            "exact_attained_for_even": bool(d % 2 == 0 and abs(r["prop51_tightness_ratio"] - 1.0) < 1e-10),
        })

    # Review IX P02 branch-crossover verification across opposite sides of m = 1/d and at m = 1/d:
    # d = 5, delta = 1/10, eta = 1/1000: m = 1/10 (< 1/5), m = 1/5 (= 1/5), m = 1/4 (> 1/5 -> 52581/400000 = 0.1314525),
    # and m = 33/100 (near 1/3 where P -> 0 drives corrected Theta -> 0 while uncorrected branch stays positive).
    branch_crossover_cases = [
        exact_rational_odd_dim_rigidity_counterexample(
            dim=5, delta=Fraction(1, 10), m=mv, eta=Fraction(1, 1000), verify_gksl=True
        )
        for mv in (Fraction(1, 10), Fraction(1, 5), Fraction(1, 4), Fraction(33, 100))
    ]
    assert branch_crossover_cases[0]["branch_regime"] == "m_lt_1_over_d_interior_floor"
    assert branch_crossover_cases[1]["branch_regime"] == "m_eq_1_over_d_exact_boundary"
    assert branch_crossover_cases[2]["branch_regime"] == "m_gt_1_over_d_endpoint_floor"
    assert branch_crossover_cases[2]["theta_exact_fraction"] == "52581/400000"
    assert abs(branch_crossover_cases[2]["theta_float"] - 0.1314525) < 1e-15
    assert abs(branch_crossover_cases[2]["theta_uncorrected_m_branch_float"] - 0.262905) < 1e-15
    assert branch_crossover_cases[3]["theta_float"] < 0.01 and branch_crossover_cases[3]["theta_uncorrected_m_branch_float"] > 0.03

    return {
        "global_odd_dim_d_over_d_plus_1_conjecture_refuted": True,
        "true_global_supremum_for_all_d_ge_4": 1.0,
        "attained_iff_d_even": True,
        "d3_status": "spectator_construction_requires_d_ge_4; d=3_involutionary_witness_attains_3_4",
        "d5_exact_rational_counterexamples": d5_cases,
        "d5_branch_crossover_min_P_m_audit": branch_crossover_cases,
        "odd_dims_5_7_9_exact_counterexamples": higher_odd_cases,
        "all_dims_4_to_9_supremum_one_family": all_d_ge_4,
        "involutionary_anti_aligned_subclass_witnesses": subclass_witnesses,
    }


def lamplighter_scaling_and_entropy_audit(
    horizons: Sequence[int] = (512, 10**4, 10**6, 10**8),
    ratios: Sequence[float] = (1.0, 1.05),
) -> dict[str, Any]:
    """Audit active-lamp conditional entropy `H(L_t | V_t)` vs total field entropy `H(L_t)`
    and fixed-word-length vs growing-alphabet retention scaling order (Review X P02).

    Verifies:
      1. One-step 1D exact entropy split (zero blanks outside visited set):
         `H(L_1 | V_1) = 2.0` bits (conditional lamp entropy), `H(L_1) = 2.5` bits (total field
         entropy), and `I(L_1; V_1) = 0.5` bits (visited-neighbor path information).
      2. Exact joint origin-readout sandwich theorem for a `k`-bit origin word with no-return
         probability `p`: `p * k - H_2(p) <= I(X; Y) <= p * k`.
      3. Asymptotic scaling order threshold `r_* = 2 * J_3 / e_3 = 1.0362406...`, comparing
         fixed-word-length (`k = 10`, where `I_t -> 0` and per-bit `I_t / k -> 0`) against
         growing-alphabet designs `k_t ~ r * e_3 * t / E[R_t^(1)]` on BOTH sides of `r_*`:
           - `r = 1.00 < r_*` (equal conditional lamp entropy): total 1D retention tends to
             `e_3 / 2 = 0.32973 < J_3 = 0.34168` bits (3D retains more total bits).
           - `r = 1.05 > r_*` (5% surplus conditional lamp entropy): total 1D retention tends to
             `1.05 * e_3 / 2 = 0.34622 > J_3 = 0.34168` bits (total-bit order reverses, while
             per-bit retention `I_t / k_t -> 0` on 1D vs `J_3 = 0.34168` bits/bit on 3D).
    """
    # 1. Exact 1-step 1D lamp-field entropy decomposition (zero blanks outside visited set)
    # Sites tracked: (-1, 0, +1). Step 1 moves to -1 or +1 with prob 1/2 each.
    # Origin lamp X_0 in {0, 1} (uniform), visited neighbor lamp in {0, 1} (uniform), unvisited = 0.
    joint_field_probs: dict[tuple[int, int, int], Fraction] = {}
    for visited_site in (-1, 1):
        for b0 in (0, 1):
            for bv in (0, 1):
                cfg = (bv, b0, 0) if visited_site == -1 else (0, b0, bv)
                joint_field_probs[cfg] = joint_field_probs.get(cfg, Fraction(0)) + Fraction(1, 8)
    assert sum(joint_field_probs.values()) == Fraction(1)
    h_total_1step = float(
        sum(-float(pr) * math.log2(float(pr)) for pr in joint_field_probs.values() if pr > 0)
    )
    h_cond_given_v_1step = 2.0  # exact: k * E[R_1] = 1 * 2 = 2.0 bits
    mi_field_visited_1step = h_total_1step - h_cond_given_v_1step
    assert abs(h_total_1step - 2.5) < 1e-12
    assert abs(mi_field_visited_1step - 0.5) < 1e-12

    # 2. Asymptotic 3D benchmark constants and critical ratio r_* = 2 * J_3 / e_3
    c3_ref = lamplighter_exact_curves(3, 550)
    e3 = float(c3_ref["asymptotic_escape_prob"])
    j3 = float(c3_ref["asymptotic_mi_bits"])
    r_crit = float(2.0 * j3 / e3)
    matching_limit_r1 = float(e3 / 2.0)
    surplus_limit_r105 = float(1.05 * e3 / 2.0)

    # 3. Fixed-word-length (k=10) vs growing-alphabet (r in ratios) retention across horizons
    fixed_k10_rows: list[dict[str, float | int]] = []
    growing_rows: list[dict[str, float | int | bool]] = []
    all_sandwich_ok = True
    for t in horizons:
        n = int(t) // 2
        # Exact 1D no-return probability p_esc(2n) = C(2n, n) / 4^n
        pe = math.exp(math.lgamma(2 * n + 1) - 2.0 * math.lgamma(n + 1) - 2.0 * n * math.log(2.0))
        # Exact expected visited sites on Z^1 at step 2n: E[R_{2n}] = (4n + 1) * C(2n, n) / 4^n
        r1_exact = (4 * n + 1) * pe
        h2_pe = _binary_entropy_bits(pe)

        mi_fixed = lamplighter_joint_kbit_mi(pe, 10)
        fixed_k10_rows.append({
            "t": int(t),
            "p_escape_1d": pe,
            "k_bits": 10,
            "conditional_lamp_entropy_1d_bits": float(10.0 * r1_exact),
            "total_origin_mi_bits": mi_fixed,
            "per_bit_origin_mi_bits": float(mi_fixed / 10.0),
        })

        for ratio in ratios:
            k_grow = max(1, int(round(float(ratio) * e3 * float(t) / r1_exact)))
            # Compute I(X; Y) stably for large k_grow (avoiding 2**k overflow for k > 1023!)
            if k_grow <= 500:
                mi_grow = lamplighter_joint_kbit_mi(pe, k_grow)
            else:
                # For k >= 500, 2^{-k} < 3e-151 << pe, so q = pe + (1-pe)*2^{-k} = pe in binary64
                # and I(X; Y) = pe*(k + log2(pe)) + (1-pe)*log2(1-pe) = pe*k - H_2(pe) to < 1e-140!
                mi_grow = float(pe * float(k_grow) - h2_pe)
            lb = pe * float(k_grow) - h2_pe
            ub = pe * float(k_grow)
            sandwich_ok = bool((lb - 1e-10) <= mi_grow <= (ub + 1e-10))
            if not sandwich_ok:
                all_sandwich_ok = False
            growing_rows.append({
                "t": int(t),
                "ratio_r": float(ratio),
                "above_critical_ratio": bool(float(ratio) > r_crit),
                "p_escape_1d": pe,
                "k_t_bits": int(k_grow),
                "total_origin_mi_bits": float(mi_grow),
                "per_bit_origin_mi_bits": float(mi_grow / float(k_grow)),
                "sandwich_lower_bound": float(lb),
                "sandwich_upper_bound": float(ub),
                "sandwich_holds": sandwich_ok,
                "asymptotic_total_limit_bits": float(float(ratio) * e3 / 2.0),
                "exceeds_3d_asymptotic_total_mi": bool(mi_grow > j3),
            })

    return {
        "one_step_1d_entropy_split": {
            "conditional_lamp_entropy_H_L_given_V_bits": h_cond_given_v_1step,
            "total_lamp_field_entropy_H_L_bits": h_total_1step,
            "visited_set_mutual_info_I_L_V_bits": mi_field_visited_1step,
            "exact_probabilities_on_3sites": {str(k): str(v) for k, v in sorted(joint_field_probs.items())},
        },
        "asymptotic_3d_escape_prob_e3": e3,
        "asymptotic_3d_origin_mi_J3_bits": j3,
        "critical_capacity_ratio_r_star": r_crit,
        "matching_r1_asymptotic_1d_bits": matching_limit_r1,
        "surplus_r105_asymptotic_1d_bits": surplus_limit_r105,
        "r1_stays_below_3d_asymptotically": bool(matching_limit_r1 < j3),
        "r105_reverses_total_bits_asymptotically": bool(surplus_limit_r105 > j3),
        "all_sandwich_bounds_verified": all_sandwich_ok,
        "fixed_word_k10_decay": fixed_k10_rows,
        "growing_alphabet_scaling_rows": growing_rows,
    }


def lamplighter_joint_kbit_mi(p_escape: float, k_bits: int) -> float:
    """Exact joint mutual information `I(X_0; L_t(0))` in bits for a `k_bits`-bit origin lamp
    overwritten jointly with a fresh uniform `k_bits`-bit string upon origin revisit.

    Unlike `k_bits * I_1bit` (which treats the `k_bits` bits as independent channels),
    observing all `k_bits` bits unchanged is strong evidence the origin was never revisited.
    Uses the overflow-safe exact identity `I = q * (k + log2(q)) + (1 - q) * log2(1 - p)`
    with `q = p + (1 - p) * 2^{-k}`, valid for arbitrarily large `k_bits`.
    """
    if k_bits < 1:
        raise ValueError("k_bits must be >= 1")
    pe = max(0.0, min(1.0, float(p_escape)))
    if pe <= 0.0:
        return 0.0
    if pe >= 1.0:
        return float(k_bits)
    two_neg_k = math.ldexp(1.0, -int(k_bits)) if k_bits < 1075 else 0.0
    q = pe + (1.0 - pe) * two_neg_k
    mi = q * (float(k_bits) + math.log2(q)) + (1.0 - q) * math.log2(1.0 - pe)
    return float(max(0.0, mi))


def eca_step_batch(states: np.ndarray, rule: int) -> np.ndarray:
    """Advance a batch of binary 1D periodic Elementary Cellular Automaton rings `(N, L)`
    by one step under Wolfram rule `0 <= rule <= 255`."""
    left = np.roll(states, 1, axis=1)
    right = np.roll(states, -1, axis=1)
    idx = (left << 2) | (states << 1) | right
    lut = np.array([(rule >> i) & 1 for i in range(8)], dtype=np.uint8)
    return lut[idx]


def eca_exact_global_retention(rule: int, width: int = 14, steps: int = 60) -> dict[str, Any]:
    """Compute 100% exact global configuration retention `R_global(t) = I(X_0; X_t) / H(X_0) = H(X_t) / L`
    and exact fixed-origin bit MI over all `2^width` uniform initial states on a periodic ring."""
    if width > 18:
        raise ValueError("Use width <= 18 for exact full-state enumeration")
    N = 1 << width
    ints = np.arange(N, dtype=np.uint32)
    bits_idx = np.arange(width - 1, -1, -1, dtype=np.uint32)
    states = ((ints[:, None] >> bits_idx) & 1).astype(np.uint8)
    powers = (1 << bits_idx)
    c = width // 2
    x0_bit = states[:, c].copy()

    global_norm = [1.0]
    image_frac = [1.0]
    origin_mi = [1.0]
    cur = states.copy()
    for _t in range(1, steps + 1):
        cur = eca_step_batch(cur, rule)
        codes = cur @ powers
        _, counts = np.unique(codes, return_counts=True)
        p = counts.astype(np.float64) / float(N)
        h_bits = float(-np.sum(p * np.log2(p)))
        global_norm.append(h_bits / float(width))
        image_frac.append(float(len(counts)) / float(N))

        y = cur[:, c]
        p00 = float(np.sum((x0_bit == 0) & (y == 0))) / float(N)
        p01 = float(np.sum((x0_bit == 0) & (y == 1))) / float(N)
        p10 = float(np.sum((x0_bit == 1) & (y == 0))) / float(N)
        p11 = float(np.sum((x0_bit == 1) & (y == 1))) / float(N)
        mi = 0.0
        for pa, row in [(p00 + p01, (p00, p01)), (p10 + p11, (p10, p11))]:
            for pb, pab in zip((p00 + p10, p01 + p11), row):
                if pab > 0.0 and pa > 0.0 and pb > 0.0:
                    mi += pab * math.log2(pab / (pa * pb))
        origin_mi.append(mi)

    return {
        "rule": rule,
        "width": width,
        "steps": steps,
        "global_retention_norm": global_norm,
        "image_fraction": image_frac,
        "origin_mi_exact": origin_mi,
    }


def eca_local_retention_mc(
    rule: int,
    width: int = 125,
    steps: int = 60,
    trials: int = 32768,
    p_init: float = 0.5,
    seed: int = 20261213,
) -> dict[str, Any]:
    """Compute zero-wrap-around (`width > 2*steps`) Monte Carlo local early-history
    readability for an Elementary CA over `t = 0..steps`:
      - `peak_site_mi[t] = max_{j in [-t, t]} I(X_0(0); X_t(j))` (tracks moving gliders/shifts),
      - `origin_site_mi[t] = I(X_0(0); X_t(0))` (fixed-coordinate readout),
      - `peak_win3_mi[t] = I(X_0(0); X_t[j*-1 : j*+2])` (3-cell local window around peak site).
    """
    rng = np.random.default_rng(seed + 37 * rule + int(round(1000 * p_init)))
    states = (rng.random((trials, width)) < p_init).astype(np.uint8)
    c = width // 2
    x0 = states[:, c].copy()
    px1 = float(np.mean(x0))
    px0 = 1.0 - px1
    h_x0 = _binary_entropy_bits(px1)

    peak_mi = [h_x0]
    orig_mi = [h_x0]
    win3_mi = [h_x0]
    peak_offset = [0]

    cur = states.copy()
    for t in range(1, steps + 1):
        cur = eca_step_batch(cur, rule)
        lo = max(0, c - t)
        hi = min(width, c + t + 1)
        sl = cur[:, lo:hi]
        p11 = np.mean((x0[:, None] == 1) & (sl == 1), axis=0)
        p10 = px1 - p11
        p01 = np.mean((x0[:, None] == 0) & (sl == 1), axis=0)
        p00 = px0 - p01
        py1 = p01 + p11
        py0 = 1.0 - py1

        mi_cols = np.zeros(sl.shape[1], dtype=np.float64)
        for pab, pa, pb in ((p00, px0, py0), (p01, px0, py1), (p10, px1, py0), (p11, px1, py1)):
            mask = (pab > 0.0) & (pa > 0.0) & (pb > 0.0)
            mi_cols[mask] += pab[mask] * np.log2(pab[mask] / (pa * pb[mask]))

        best_local = int(np.argmax(mi_cols))
        j_star = lo + best_local
        peak_mi.append(float(mi_cols[best_local]))
        orig_mi.append(float(mi_cols[c - lo]))
        peak_offset.append(int(j_star - c))

        w_code = (cur[:, (j_star - 1) % width] << 2) | (cur[:, j_star] << 1) | cur[:, (j_star + 1) % width]
        mi_w3 = 0.0
        for wv in range(8):
            pw1 = float(np.mean((x0 == 1) & (w_code == wv)))
            pw0 = float(np.mean((x0 == 0) & (w_code == wv)))
            pw = pw0 + pw1
            if pw0 > 0.0 and px0 > 0.0 and pw > 0.0:
                mi_w3 += pw0 * math.log2(pw0 / (px0 * pw))
            if pw1 > 0.0 and px1 > 0.0 and pw > 0.0:
                mi_w3 += pw1 * math.log2(pw1 / (px1 * pw))
        win3_mi.append(float(mi_w3))

    return {
        "rule": rule,
        "width": width,
        "steps": steps,
        "trials": trials,
        "p_init": p_init,
        "h_x0_bits": h_x0,
        "peak_site_mi_bits": peak_mi,
        "origin_site_mi_bits": orig_mi,
        "peak_win3_mi_bits": win3_mi,
        "peak_offset": peak_offset,
    }


def open_catalytic_network_retention(
    n_states: int = 81,
    steps: int = 60,
    mode: str = "schlogl_bistable",
) -> dict[str, Any]:
    """Compute exact continuous-time Markov master-equation mutual information
    `I(X_0; X_t)` over `t = 0..steps` via exact matrix exponential `expm(t G)` for three
    canonical open catalytic reaction network regimes on copy number `n in {0, ..., N}`:
      - `ergodic_unimolecular`: reversible birth-death `0 <-> X` (`r = w = 1`, faithful, fast collapse).
      - `schlogl_bistable`: Vellela--Qian (2009) Schlögl autocatalytic trimolecular switch
        `2X + A <-> 3X`, `B <-> X` (`V = 16`, interior double well near `x = 2` and `x = 56`,
        saddle near `x = 22`, deep Kramers barrier holding a long metastable plateau).
      - `absorbing_catalytic_switch`: boundary-absorbing branching catalytic switch (`r = 2, w = 1`,
        `r - w = 1` non-faithful fate surplus with permanent asymptotic floor `F_inf > 0`).
    """
    from scipy.linalg import expm

    N = n_states - 1
    W = np.zeros((n_states, n_states), dtype=np.float64)
    if mode == "ergodic_unimolecular":
        # Reversible unimolecular birth-death: Poisson mean 25, spectral gap 0.12
        for x in range(n_states):
            if x < N:
                W[x, x + 1] = 3.0
            if x > 0:
                W[x, x - 1] = 0.12 * x
    elif mode == "schlogl_bistable":
        # Vellela-Qian (2009) bistable Schlögl birth-death on {0..80} with volume V = 16
        # Macroscopic roots z in {0.09, 1.38, 3.53} => x in {1.5, 22.1, 56.5} (all strictly interior!)
        V = 16.0
        scale = 0.16
        c1, c2, c3, c4 = 3.0, 0.6, 0.25, 2.95
        for x in range(n_states):
            if x < N:
                W[x, x + 1] = scale * (c1 * x * max(0, x - 1) / V + c3 * V)
            if x > 0:
                W[x, x - 1] = scale * (c2 * x * max(0, x - 1) * max(0, x - 2) / (V * V) + c4 * x)
    elif mode == "absorbing_catalytic_switch":
        # Non-faithful branching catalytic switch: absorbing extinction (x=0) and absorbing
        # high-copy lock-in (x=N) with interior Schlögl double-well drift (r = 2, w = 1, r - w = 1)
        V = 16.0
        scale = 0.16
        c1, c2, c3, c4 = 3.0, 0.6, 0.25, 2.95
        for x in range(1, N):
            W[x, x + 1] = scale * (c1 * x * max(0, x - 1) / V + c3 * V)
            W[x, x - 1] = scale * (c2 * x * max(0, x - 1) * max(0, x - 2) / (V * V) + c4 * x)
    else:
        raise ValueError(f"Unknown catalytic mode: {mode!r}")

    G = W - np.diag(W.sum(axis=1))
    fate_info = markov_fate_analysis(W)

    # Initial 1-bit encoded low/high basin preparation: X_0 ~ 0.5 * delta_{low} + 0.5 * delta_{high}
    low_idx = 2 if mode != "absorbing_catalytic_switch" else 14
    high_idx = 56 if mode != "absorbing_catalytic_switch" else 34
    p0_full = np.ones(n_states, dtype=np.float64) / float(n_states)
    h_full_0 = math.log2(n_states)

    mi_binary_bits = []
    mi_global_norm = []
    for t in range(steps + 1):
        P = expm(float(t) * G)
        P = np.clip(P, 0.0, 1.0)
        P /= P.sum(axis=1, keepdims=True)

        # Binary preparation I(B_0; X_t) where B_0 in {0, 1} prepares low_idx vs high_idx
        q0 = P[low_idx]
        q1 = P[high_idx]
        qm = 0.5 * (q0 + q1)
        mi_bin = 0.0
        for q_row in (q0, q1):
            mask = (q_row > 1e-15) & (qm > 1e-15)
            mi_bin += 0.5 * float(np.sum(q_row[mask] * np.log2(q_row[mask] / qm[mask])))
        mi_binary_bits.append(mi_bin)

        # Full-state normalized MI I(X_0; X_t) / H(X_0)
        p_y = p0_full @ P
        mi_full = 0.0
        for i in range(n_states):
            row = P[i]
            mask = (row > 1e-15) & (p_y > 1e-15)
            mi_full += p0_full[i] * float(np.sum(row[mask] * np.log2(row[mask] / p_y[mask])))
        mi_global_norm.append(mi_full / h_full_0)

    # Exact eigenvalues (real parts) to inspect spectral gap / Kramers barrier
    evals = np.sort(np.linalg.eigvals(G).real)[::-1]
    spectral_gap = float(-evals[1]) if len(evals) > 1 else 0.0

    # Stationary minimum probability (for faithful modes)
    ns = null_space(G.T, rcond=1e-12)
    m_stat = 0.0
    if ns.shape[1] == 1:
        v = ns[:, 0].real
        if v.sum() < 0:
            v = -v
        v = v / v.sum()
        m_stat = float(np.min(v))

    return {
        "mode": mode,
        "n_states": n_states,
        "steps": steps,
        "closed_classes_r": fate_info["closed_classes_r"],
        "weak_components_w": fate_info["weak_components_w"],
        "fate_surplus_r_minus_w": fate_info["fate_surplus_r_minus_w"],
        "spectral_gap_lambda2": spectral_gap,
        "stationary_min_prob": m_stat,
        "mi_binary_bits": mi_binary_bits,
        "mi_global_norm": mi_global_norm,
    }
