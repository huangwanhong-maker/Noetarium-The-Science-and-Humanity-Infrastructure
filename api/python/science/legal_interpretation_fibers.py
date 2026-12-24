"""Plural Interpretation Fibers in Legal Reasoning (Wave 5 Paper P18; ADR 0243).

Reusable scientific engine paired with the genuine F2 Lean 4.36.0 module
`Noetarium.Social.LegalInterpretationFibers` (`formal/lean/Noetarium/Social/LegalInterpretationFibers.lean`),
aligned with `Noetarium.Social.SocialFact` (`EpistemicRegister.O/R/M`,
`SituatedJudgeGate`) and UNCLOS Article 121(3) maritime-feature adjudication.

Core capabilities:
  1. `RelativeSheafLegalFiber`: structured representation of a legal dossier
     pairing a Register-M manifestational evidence chain (with explicit
     admissibility flags), a cellular statutory sheaf graph with optional
     pinned boundary nodes, plural admissible doctrinal branches, candidate
     factual queries, and linear identifiability structure.
  2. `check_relative_h1_obstruction(edges, pinned_nodes, ...)`: exact linear-algebraic
     computation of both unpinned `H^1(G; F)` and relative boundary-pinned
     `H^1(G, P; F)` via coboundary SVD, separating ambient cohomology dimension
     from a vanishing obstructing class (`[omega] = 0` with `dim H^1 > 0`).
  3. `check_row_space_identifiability(D_P, Q, l_vec)` and
     `select_minimal_decisive_queries(...)`: exact row-space membership check
     (`l in span(D_P, Q)`) with constructive nullspace refutation witnesses, plus
     exact minimal hitting-set decisive query batch selection via `scipy.optimize.milp`.
  4. `audit_excluded_evidence_isolation(engine, evidence_chain, excluded_indices, ...)`:
     counterfactual perturbation auditor verifying strict `Use_p(E)` isolation
     under excluded-item mutation, deletion, and adversarial injection.
  5. `build_unclos_and_statutory_dossiers(seed=42)`: constructs the 100-dossier
     benchmark corpus anchored by UNCLOS Art. 121(3), the 3-jurisdiction
     statutory loophole, 40 tree-pinned relative-sheaf cases, 30 non-convex
     multi-branch evidentiary cases, and 30 bright-line unambiguous rules.
"""

from __future__ import annotations

from dataclasses import dataclass, field, replace
import math
from typing import Any, Callable, Mapping, Sequence

import numpy as np
from scipy.optimize import Bounds, LinearConstraint, milp


# ---------------------------------------------------------------------------
# 1. Core Data Structures
# ---------------------------------------------------------------------------

@dataclass(frozen=True)
class EvidenceItem:
    """Single manifestational evidence item inside a Register-M evidence chain."""

    item_id: str
    feature: str
    value: float
    admissible: bool
    register: str = "M"
    provenance: str = "archived_record"


@dataclass(frozen=True)
class DoctrinalBranch:
    """One admissible doctrinal reading inside the plural fiber I(E)."""

    branch_id: str
    doctrine_name: str
    disposition: int | None  # discrete legal outcome (0/1), or None in unlabeled derived mode
    prior_weight: float
    query_signatures: dict[str, int] = field(default_factory=dict)
    rule_threshold: float = 0.5


@dataclass(frozen=True)
class CandidateQuery:
    """A factual inquiry action that may separate rival doctrinal readings."""

    query_id: str
    description: str
    cost: float = 1.0
    linear_vector: tuple[float, ...] | None = None


@dataclass
class RelativeSheafLegalFiber:
    """Complete legal interpretation dossier supporting sheaf, linear, and multi-branch audits."""

    dossier_id: str
    title: str
    category: str  # "tree_pinned_sheaf" | "nonconvex_multibranch" | "bright_line"
    anchor: str    # e.g. "UNCLOS_121_3", "three_jurisdiction_loophole", "statutory_tree", ...
    evidence_chain: list[EvidenceItem]
    nodes: list[str]
    edges: list[tuple[str, str, float]]
    pinned_nodes: dict[str, float]
    branches: list[DoctrinalBranch]
    candidate_queries: list[CandidateQuery]
    target_functional: np.ndarray | None = None
    answered_queries: np.ndarray | None = None
    true_has_relative_obstruction: bool = False
    true_fiber_dispositions: tuple[int, ...] = (0,)
    true_is_singleton_bright_line: bool = False
    true_min_queries_to_resolve: int = 0
    true_normatively_irreducible: bool = False
    register: str = "M"
    ev_dag: list[Any] = field(default_factory=list)

    def admissible_evidence(self) -> list[EvidenceItem]:
        """Exact `admissibleFilter` projection retaining only admissible items."""
        return [item for item in self.evidence_chain if item.admissible]

    def excluded_indices(self) -> list[int]:
        """Indices of excluded/suppressed items in `evidence_chain`."""
        return [i for i, item in enumerate(self.evidence_chain) if not item.admissible]

    def relative_sheaf_report(self, tol: float = 1e-9) -> dict[str, Any]:
        """Run exact unpinned and relative boundary-pinned `H^1` analysis."""
        return check_relative_h1_obstruction(
            edges=self.edges,
            pinned_nodes=self.pinned_nodes,
            nodes=self.nodes,
            tol=tol,
        )

    def decisive_query_plan(self) -> dict[str, Any]:
        """Compute exact minimal hitting-set query batch separating rival dispositions."""
        return select_minimal_decisive_queries(
            branches=self.branches,
            candidate_queries=self.candidate_queries,
        )


# ---------------------------------------------------------------------------
# 2. Relative Cellular Sheaf Cohomology H^1(G, P; F)
# ---------------------------------------------------------------------------

def _normalize_edges(
    edges: Sequence[tuple[Any, ...]],
) -> list[tuple[str, str, float, float, float]]:
    """Normalize edge tuples to `(u, v, coeff_u, coeff_v, offset)` for `coeff_v*x_v - coeff_u*x_u = offset`."""
    norm: list[tuple[str, str, float, float, float]] = []
    for e in edges:
        if len(e) == 3:
            u, v, omega = e
            norm.append((str(u), str(v), 1.0, 1.0, float(omega)))
        elif len(e) == 5:
            u, v, cu, cv, omega = e
            norm.append((str(u), str(v), float(cu), float(cv), float(omega)))
        else:
            raise ValueError(
                f"Expected edge tuple of length 3 (u, v, omega) or 5 (u, v, cu, cv, omega), got {e!r}"
            )
    return norm


def _svd_solve_and_obstruction(
    A: np.ndarray, b: np.ndarray, tol: float = 1e-9
) -> dict[str, Any]:
    """Compute exact least-squares section, cokernel obstruction projection, rank, and nullspace."""
    m, n = A.shape
    if m == 0:
        return {
            "rank": 0,
            "coker_dim": 0,
            "ker_dim": n,
            "obstruction_vector": np.zeros(0, dtype=float),
            "obstruction_norm": 0.0,
            "consistent": True,
            "particular_solution": np.zeros(n, dtype=float),
            "nullspace_basis": np.eye(n, dtype=float),
            "cokernel_basis": np.zeros((0, 0), dtype=float),
        }
    if n == 0:
        obs_norm = float(np.linalg.norm(b))
        return {
            "rank": 0,
            "coker_dim": m,
            "ker_dim": 0,
            "obstruction_vector": b.copy(),
            "obstruction_norm": obs_norm,
            "consistent": bool(obs_norm <= tol * max(1.0, float(np.linalg.norm(b)))),
            "particular_solution": np.zeros(0, dtype=float),
            "nullspace_basis": np.zeros((0, 0), dtype=float),
            "cokernel_basis": np.eye(m, dtype=float),
        }

    U, s, Vt = np.linalg.svd(A, full_matrices=True)
    s_max = float(s[0]) if s.size > 0 else 0.0
    rank = int(np.sum(s > tol * max(1.0, s_max)))
    coker_dim = m - rank
    ker_dim = n - rank

    # Minimal-norm least-squares solution
    if rank > 0:
        U_r = U[:, :rank]
        Vt_r = Vt[:rank, :]
        s_r = s[:rank]
        x_hat = Vt_r.T @ ((U_r.T @ b) / s_r)
    else:
        x_hat = np.zeros(n, dtype=float)

    residual = b - A @ x_hat
    U_coker = U[:, rank:] if coker_dim > 0 else np.zeros((m, 0), dtype=float)
    obs_coords = U_coker.T @ b if coker_dim > 0 else np.zeros(0, dtype=float)
    obs_norm = float(np.linalg.norm(residual))
    scale = max(1.0, float(np.linalg.norm(b)))
    consistent = bool(obs_norm <= tol * scale)
    null_basis = Vt[rank:, :].T if ker_dim > 0 else np.zeros((n, 0), dtype=float)

    return {
        "rank": rank,
        "coker_dim": coker_dim,
        "ker_dim": ker_dim,
        "obstruction_vector": residual,
        "obstruction_coords": obs_coords,
        "obstruction_norm": obs_norm,
        "consistent": consistent,
        "particular_solution": x_hat,
        "nullspace_basis": null_basis,
        "cokernel_basis": U_coker,
    }


def check_relative_h1_obstruction(
    edges: Sequence[tuple[Any, ...]],
    pinned_nodes: Mapping[str, float] | None = None,
    nodes: Sequence[str] | None = None,
    tol: float = 1e-9,
) -> dict[str, Any]:
    """Compute exact unpinned `H^1(G; F)` and relative boundary-pinned `H^1(G, P; F)`.

    Each edge `(u, v, omega)` encodes the linear stalk compatibility constraint
    `x_v - x_u = omega` (or `(u, v, c_u, c_v, omega)` encoding `c_v x_v - c_u x_u = omega`).
    Boundary pinning `pinned_nodes = {p: val_p}` fixes `x_p = val_p` for `p in P`.

    Returns a dictionary containing:
      - `unpinned_h1_dim`, `unpinned_obstruction_norm`, `has_unpinned_obstruction`
      - `relative_h1_dim`, `relative_obstruction_norm`, `has_relative_obstruction`
      - `tree_relative_obstruction_scalar` (exact signed `(c - a) - sum(omega)` on 2-pin paths)
      - `relative_h0_dim` (dimension of `ker(B_free)` = remaining free degrees of freedom)
      - `D_P` and `b_P` (full stacked statutory + pin constraint matrix over all vertices)
      - `particular_pinned_section` (dict of vertex values when consistent, else `None`)
      - `nullspace_basis_full` (columns in `R^{|V|}` spanning `ker(D_P)`)
    """
    norm_edges = _normalize_edges(edges)
    pin_map: dict[str, float] = {str(k): float(v) for k, v in (pinned_nodes or {}).items()}

    if nodes is None:
        node_set: list[str] = []
        for u, v, _, _, _ in norm_edges:
            if u not in node_set:
                node_set.append(u)
            if v not in node_set:
                node_set.append(v)
        for p in pin_map:
            if p not in node_set:
                node_set.append(p)
        node_list = node_set
    else:
        node_list = [str(x) for x in nodes]
        for p in pin_map:
            if p not in node_list:
                node_list.append(p)

    node_idx = {name: idx for idx, name in enumerate(node_list)}
    n_v = len(node_list)
    n_e = len(norm_edges)

    # Full unpinned coboundary matrix B (n_e x n_v) and edge 1-cochain omega
    B = np.zeros((n_e, n_v), dtype=float)
    omega = np.zeros(n_e, dtype=float)
    for e_i, (u, v, cu, cv, w) in enumerate(norm_edges):
        B[e_i, node_idx[u]] -= cu
        B[e_i, node_idx[v]] += cv
        omega[e_i] = w

    unpinned = _svd_solve_and_obstruction(B, omega, tol=tol)

    # Relative coboundary system eliminating pinned nodes P:
    # B_free x_free = omega - B_P x_P
    free_indices = [i for i, name in enumerate(node_list) if name not in pin_map]
    pin_indices = [i for i, name in enumerate(node_list) if name in pin_map]
    x_pin_vec = np.array([pin_map[node_list[i]] for i in pin_indices], dtype=float)

    B_free = B[:, free_indices] if free_indices else np.zeros((n_e, 0), dtype=float)
    B_pin = B[:, pin_indices] if pin_indices else np.zeros((n_e, 0), dtype=float)
    b_rel = omega - (B_pin @ x_pin_vec if pin_indices else np.zeros(n_e, dtype=float))

    relative = _svd_solve_and_obstruction(B_free, b_rel, tol=tol)

    # Build stacked D_P x = b_P over all vertices for downstream identifiability checks
    n_p = len(pin_indices)
    P_mat = np.zeros((n_p, n_v), dtype=float)
    for row_i, v_i in enumerate(pin_indices):
        P_mat[row_i, v_i] = 1.0
    D_P = np.vstack([B, P_mat]) if n_p > 0 else B.copy()
    b_P = np.concatenate([omega, x_pin_vec]) if n_p > 0 else omega.copy()

    # Embed free nullspace basis into full R^{n_v}
    null_free = relative["nullspace_basis"]
    null_full = np.zeros((n_v, null_free.shape[1]), dtype=float)
    for local_i, v_i in enumerate(free_indices):
        null_full[v_i, :] = null_free[local_i, :]

    particular_section: dict[str, float] | None = None
    if relative["consistent"]:
        x_full = np.zeros(n_v, dtype=float)
        for local_i, v_i in enumerate(free_indices):
            x_full[v_i] = float(relative["particular_solution"][local_i])
        for local_i, v_i in enumerate(pin_indices):
            x_full[v_i] = float(x_pin_vec[local_i])
        particular_section = {node_list[i]: float(x_full[i]) for i in range(n_v)}

    # Exact signed algebraic obstruction for a simple path with 2 endpoint pins
    scalar_obs: float | None = None
    if len(pin_indices) == 2 and n_e == n_v - 1 and all(
        abs(cu - 1.0) < tol and abs(cv - 1.0) < tol for _, _, cu, cv, _ in norm_edges
    ):
        # Compute (x_end - x_start) - sum(omega) along directed edges if it is a chain
        if n_e > 0:
            start_u = norm_edges[0][0]
            end_v = norm_edges[-1][1]
            is_chain = all(norm_edges[k][1] == norm_edges[k + 1][0] for k in range(n_e - 1))
            if is_chain and start_u in pin_map and end_v in pin_map:
                scalar_obs = float((pin_map[end_v] - pin_map[start_u]) - np.sum(omega))

    return {
        "nodes": node_list,
        "n_vertices": n_v,
        "n_edges": n_e,
        "n_pinned": n_p,
        "unpinned_h1_dim": int(unpinned["coker_dim"]),
        "unpinned_h0_dim": int(unpinned["ker_dim"]),
        "unpinned_obstruction_norm": float(unpinned["obstruction_norm"]),
        "has_unpinned_obstruction": not bool(unpinned["consistent"]),
        "relative_h1_dim": int(relative["coker_dim"]),
        "relative_h0_dim": int(relative["ker_dim"]),
        "relative_differential_injective": bool(relative["ker_dim"] == 0),
        "relative_obstruction_norm": float(relative["obstruction_norm"]),
        "has_relative_obstruction": not bool(relative["consistent"]),
        "obstruction_vector": relative["obstruction_vector"],
        "tree_relative_obstruction_scalar": scalar_obs,
        "particular_pinned_section": particular_section,
        "nullspace_basis_full": null_full,
        "D_P": D_P,
        "b_P": b_P,
    }


# ---------------------------------------------------------------------------
# 3. Row-Space Factual Identifiability & Minimal Hitting-Set Decisive Queries
# ---------------------------------------------------------------------------

def check_row_space_identifiability(
    D_P: np.ndarray,
    Q: np.ndarray | None,
    l_vec: Sequence[float] | np.ndarray,
    tol: float = 1e-9,
) -> dict[str, Any]:
    """Check whether legal functional `l_vec` lies in `span(D_P, Q)`.

    Uses row-scale-invariant SVD (normalizing each nonzero row before computing the
    subspace decomposition, then rescaling reconstructed dual coefficients back to the
    original row norms) so small dyadic scales (e.g., `2^-16` or `2^-40`) are never
    falsely collapsed to zero rank or dropped from cutting planes.

    Matches Lean Theorems 11-13 (`factual_query_identifies_functional`,
    `kernel_orthogonality_of_row_space`, `nullspace_witness_refutes_identifiability`):
      - If `l_vec in span(D_P, Q)`: returns `identifiable = True` and exact
        coefficients `(alpha, beta)` reconstructing `D_P^T alpha + Q^T beta = l_vec`.
      - Otherwise: returns `identifiable = False` and a unit-norm nonzero
        `nullspace_witness` `v` satisfying `D_P v = 0`, `Q v = 0`, and `l_vec^T v != 0`.
    """
    l = np.asarray(l_vec, dtype=float).reshape(-1)
    n = l.size

    D_arr = np.asarray(D_P, dtype=float)
    if D_arr.size == 0:
        D_arr = np.zeros((0, n), dtype=float)
    elif D_arr.ndim == 1:
        D_arr = D_arr.reshape(1, n)

    if Q is None:
        Q_arr = np.zeros((0, n), dtype=float)
    else:
        Q_arr = np.asarray(Q, dtype=float)
        if Q_arr.size == 0:
            Q_arr = np.zeros((0, n), dtype=float)
        elif Q_arr.ndim == 1:
            Q_arr = Q_arr.reshape(1, n)

    if D_arr.shape[1] != n or Q_arr.shape[1] != n:
        raise ValueError(
            f"Column mismatch: D_P has {D_arr.shape[1]}, Q has {Q_arr.shape[1]}, l_vec has {n}."
        )

    m_d = D_arr.shape[0]
    m_q = Q_arr.shape[0]
    M = np.vstack([D_arr, Q_arr]) if (m_d + m_q) > 0 else np.zeros((0, n), dtype=float)

    l_norm = float(np.linalg.norm(l))
    if l_norm == 0.0:
        # Zero functional is always in span(D_P, Q)
        if M.shape[0] == 0:
            rank = 0
        else:
            row_norms = np.linalg.norm(M, axis=1)
            nz = row_norms > 0.0
            if np.any(nz):
                M_norm = M[nz, :] / row_norms[nz, None]
                _, s_nz, _ = np.linalg.svd(M_norm, full_matrices=False)
                rank = int(np.sum(s_nz > tol * max(1.0, float(s_nz[0]))))
            else:
                rank = 0
        return {
            "identifiable": True,
            "residual_norm": 0.0,
            "row_space_rank": rank,
            "joint_kernel_dim": n - rank,
            "alpha": np.zeros(m_d, dtype=float),
            "beta": np.zeros(m_q, dtype=float),
            "nullspace_witness": None,
            "witness_functional_value": 0.0,
            "witness_kernel_residual": 0.0,
        }

    if M.shape[0] == 0:
        unit_v = l / l_norm
        return {
            "identifiable": False,
            "residual_norm": l_norm,
            "row_space_rank": 0,
            "joint_kernel_dim": n,
            "alpha": np.zeros(0, dtype=float),
            "beta": np.zeros(0, dtype=float),
            "nullspace_witness": unit_v,
            "witness_functional_value": float(np.dot(l, unit_v)),
            "witness_kernel_residual": 0.0,
        }

    # Normalize nonzero rows so row-space rank & nullspace are strictly scale-invariant
    row_norms = np.linalg.norm(M, axis=1)
    nz_idx = np.flatnonzero(row_norms > 0.0)
    if nz_idx.size == 0:
        unit_v = l / l_norm
        return {
            "identifiable": False,
            "residual_norm": l_norm,
            "row_space_rank": 0,
            "joint_kernel_dim": n,
            "alpha": np.zeros(m_d, dtype=float),
            "beta": np.zeros(m_q, dtype=float),
            "nullspace_witness": unit_v,
            "witness_functional_value": float(np.dot(l, unit_v)),
            "witness_kernel_residual": 0.0,
        }

    M_scaled = M[nz_idx, :] / row_norms[nz_idx, None]
    U, s, Vt = np.linalg.svd(M_scaled, full_matrices=True)
    s_max = float(s[0]) if s.size > 0 else 0.0
    rank = int(np.sum(s > tol * max(1.0, s_max)))
    ker_dim = n - rank

    V_row = Vt[:rank, :].T if rank > 0 else np.zeros((n, 0), dtype=float)
    V_null = Vt[rank:, :].T if ker_dim > 0 else np.zeros((n, 0), dtype=float)

    l_unit = l / l_norm
    v_null_unit = V_null @ (V_null.T @ l_unit) if ker_dim > 0 else np.zeros(n, dtype=float)
    rel_res_norm = float(np.linalg.norm(v_null_unit))
    res_norm = rel_res_norm * l_norm
    identifiable = bool(rel_res_norm <= tol)

    if identifiable and rank > 0:
        # M_scaled^T c_scaled = l_unit => c_orig[nz] = (l_norm / row_norms[nz]) * c_scaled
        c_scaled = U[:, :rank] @ ((V_row.T @ l_unit) / s[:rank])
        c_full = np.zeros(m_d + m_q, dtype=float)
        c_full[nz_idx] = c_scaled * (l_norm / row_norms[nz_idx])
        alpha = c_full[:m_d]
        beta = c_full[m_d:]
        witness = None
        witness_val = 0.0
        witness_ker_res = 0.0
    elif identifiable:
        alpha = np.zeros(m_d, dtype=float)
        beta = np.zeros(m_q, dtype=float)
        witness = None
        witness_val = 0.0
        witness_ker_res = 0.0
    else:
        alpha = np.zeros(m_d, dtype=float)
        beta = np.zeros(m_q, dtype=float)
        w_norm = float(np.linalg.norm(v_null_unit))
        witness = v_null_unit / w_norm if w_norm > 0.0 else v_null_unit
        witness_val = float(np.dot(l, witness))
        witness_ker_res = float(np.linalg.norm(M @ witness))

    return {
        "identifiable": identifiable,
        "residual_norm": res_norm,
        "relative_residual_norm": rel_res_norm,
        "row_space_rank": rank,
        "joint_kernel_dim": ker_dim,
        "alpha": alpha,
        "beta": beta,
        "nullspace_witness": witness,
        "witness_functional_value": witness_val,
        "witness_kernel_residual": witness_ker_res,
    }


def select_minimal_decisive_queries(
    branches: Sequence[DoctrinalBranch],
    candidate_queries: Sequence[CandidateQuery],
) -> dict[str, Any]:
    """Exact minimum-cost hitting-set decisive query batch selector (`scipy.optimize.milp`).

    Constructs all disagreement pairs `(b_i, b_j)` of admissible doctrinal branches
    reaching opposite/distinct legal dispositions (`b_i.disposition != b_j.disposition`).
    A candidate query `q` hits pair `(b_i, b_j)` iff `q` assigns distinct factual
    signatures to `b_i` and `b_j`.

    Uses `scipy.optimize.milp` to select the exact minimum-cost subset of queries
    hitting EVERY factually distinguishable disagreement pair, while explicitly
    reporting any unhittable pairs (irreducible Register-O normative choices).
    """
    conflict_pairs: list[tuple[int, int]] = []
    for i in range(len(branches)):
        for j in range(i + 1, len(branches)):
            if branches[i].disposition != branches[j].disposition:
                conflict_pairs.append((i, j))

    n_pairs = len(conflict_pairs)
    n_q = len(candidate_queries)

    if n_pairs == 0 or n_q == 0:
        return {
            "selected_query_ids": [],
            "selected_indices": [],
            "n_selected": 0,
            "total_cost": 0.0,
            "n_total_candidates": n_q,
            "n_conflict_pairs": n_pairs,
            "n_hittable_pairs": 0,
            "n_unhittable_normative_pairs": n_pairs,
            "fully_factually_identifiable": (n_pairs == 0),
            "query_reduction_fraction": 1.0 if n_q > 0 else 0.0,
            "milp_status": 0,
        }

    # Build incidence matrix A[pair_idx, q_idx] in {0, 1}
    A_full = np.zeros((n_pairs, n_q), dtype=float)
    for p_idx, (bi, bj) in enumerate(conflict_pairs):
        sig_i = branches[bi].query_signatures
        sig_j = branches[bj].query_signatures
        for q_idx, q in enumerate(candidate_queries):
            if q.query_id in sig_i and q.query_id in sig_j:
                if sig_i[q.query_id] != sig_j[q.query_id]:
                    A_full[p_idx, q_idx] = 1.0

    row_sums = A_full.sum(axis=1)
    hittable_mask = row_sums >= 1.0
    n_hittable = int(np.sum(hittable_mask))
    n_unhittable = n_pairs - n_hittable

    if n_hittable == 0:
        return {
            "selected_query_ids": [],
            "selected_indices": [],
            "n_selected": 0,
            "total_cost": 0.0,
            "n_total_candidates": n_q,
            "n_conflict_pairs": n_pairs,
            "n_hittable_pairs": 0,
            "n_unhittable_normative_pairs": n_unhittable,
            "fully_factually_identifiable": False,
            "query_reduction_fraction": 1.0,
            "milp_status": 0,
        }

    A_hit = A_full[hittable_mask, :]
    costs = np.array([float(q.cost) for q in candidate_queries], dtype=float)
    integrality = np.ones(n_q, dtype=int)
    bounds = Bounds(lb=np.zeros(n_q), ub=np.ones(n_q))
    constraint = LinearConstraint(A_hit, lb=np.ones(n_hittable), ub=np.full(n_hittable, np.inf))

    res = milp(c=costs, integrality=integrality, bounds=bounds, constraints=constraint)
    if not res.success or res.x is None:
        raise RuntimeError(f"MILP hitting-set solver failed: {res.message}")

    selected_idx = [i for i, val in enumerate(res.x) if val > 0.5]
    selected_ids = [candidate_queries[i].query_id for i in selected_idx]
    total_cost = float(sum(candidate_queries[i].cost for i in selected_idx))

    # Independent verification that every hittable pair is covered
    covered = (A_hit[:, selected_idx].sum(axis=1) >= 1.0) if selected_idx else np.zeros(n_hittable, dtype=bool)
    if not bool(np.all(covered)):
        raise AssertionError("MILP solution failed independent hitting-set coverage check.")

    return {
        "selected_query_ids": selected_ids,
        "selected_indices": selected_idx,
        "n_selected": len(selected_idx),
        "total_cost": total_cost,
        "n_total_candidates": n_q,
        "n_conflict_pairs": n_pairs,
        "n_hittable_pairs": n_hittable,
        "n_unhittable_normative_pairs": n_unhittable,
        "fully_factually_identifiable": (n_unhittable == 0),
        "query_reduction_fraction": float(1.0 - len(selected_idx) / n_q),
        "milp_status": int(res.status),
    }


def select_greedy_hitting_set_queries(
    branches: Sequence[DoctrinalBranch],
    candidate_queries: Sequence[CandidateQuery],
) -> dict[str, Any]:
    """Greedy sequential query baseline picking the highest pairs-per-cost query each round."""
    conflict_pairs: list[tuple[int, int]] = []
    for i in range(len(branches)):
        for j in range(i + 1, len(branches)):
            if branches[i].disposition != branches[j].disposition:
                conflict_pairs.append((i, j))

    n_pairs = len(conflict_pairs)
    n_q = len(candidate_queries)
    if n_pairs == 0 or n_q == 0:
        return {
            "selected_query_ids": [],
            "selected_indices": [],
            "n_selected": 0,
            "total_cost": 0.0,
            "n_total_candidates": n_q,
            "n_hittable_pairs": 0,
        }

    A_full = np.zeros((n_pairs, n_q), dtype=float)
    for p_idx, (bi, bj) in enumerate(conflict_pairs):
        sig_i = branches[bi].query_signatures
        sig_j = branches[bj].query_signatures
        for q_idx, q in enumerate(candidate_queries):
            if q.query_id in sig_i and q.query_id in sig_j:
                if sig_i[q.query_id] != sig_j[q.query_id]:
                    A_full[p_idx, q_idx] = 1.0

    hittable_mask = A_full.sum(axis=1) >= 1.0
    n_hittable = int(np.sum(hittable_mask))
    if n_hittable == 0:
        return {
            "selected_query_ids": [],
            "selected_indices": [],
            "n_selected": 0,
            "total_cost": 0.0,
            "n_total_candidates": n_q,
            "n_hittable_pairs": 0,
        }

    A_hit = A_full[hittable_mask, :]
    uncovered = np.ones(n_hittable, dtype=bool)
    selected_idx: list[int] = []
    used = set()

    while bool(np.any(uncovered)):
        best_q = -1
        best_ratio = -1.0
        for q_idx in range(n_q):
            if q_idx in used:
                continue
            gain = float(np.sum(A_hit[uncovered, q_idx]))
            if gain <= 0.0:
                continue
            ratio = gain / max(1e-9, float(candidate_queries[q_idx].cost))
            if ratio > best_ratio + 1e-12:
                best_ratio = ratio
                best_q = q_idx
        if best_q < 0:
            break
        used.add(best_q)
        selected_idx.append(best_q)
        uncovered = uncovered & (A_hit[:, best_q] < 0.5)

    return {
        "selected_query_ids": [candidate_queries[i].query_id for i in selected_idx],
        "selected_indices": selected_idx,
        "n_selected": len(selected_idx),
        "total_cost": float(sum(candidate_queries[i].cost for i in selected_idx)),
        "n_total_candidates": n_q,
        "n_hittable_pairs": n_hittable,
    }


def select_minimal_linear_identifiability_queries(
    D_P: np.ndarray,
    Q_answered: np.ndarray | None,
    candidate_Q: np.ndarray,
    l_vec: Sequence[float] | np.ndarray,
    costs: Sequence[float] | None = None,
    tol: float = 1e-9,
    max_iters: int | None = None,
) -> dict[str, Any]:
    """Select minimum-cost subset of linear candidate queries placing `l_vec` into `span(D_P, Q_aug)`.

    Uses scale-invariant row-normalized cutting-plane hitting-set MILP (`scipy.optimize.milp`):
      - Whenever selected queries leave `l_vec` outside `span(D_P, Q_aug)`,
        `check_row_space_identifiability` emits a unit nullspace witness `v` with `l^T v != 0`.
      - Candidate incidence is computed via row-scale-invariant cosine magnitude
        `|q_j^T v| > tol * ||q_j||_2 * ||v||_2`, preventing small dyadic rows (e.g. `2^-16`)
        from ever being erroneously dropped from cuts!
      - If the computational iteration cap `max_iters` is reached before optimality is proven,
        returns an explicit `status = "unresolved"` record with certified global lower bound
        `cost_lower_bound` (from the MILP relaxation) and feasible upper bound `cost_upper_bound`
        (from a verified feasible completion), rather than raising an unhandled exception.
    """
    cand = np.asarray(candidate_Q, dtype=float)
    l = np.asarray(l_vec, dtype=float).reshape(-1)
    if cand.ndim == 1:
        cand = cand.reshape(1, -1)
    m_c = cand.shape[0]
    c_vec = np.ones(m_c, dtype=float) if costs is None else np.asarray(costs, dtype=float)
    cand_norms = np.linalg.norm(cand, axis=1)

    base_check = check_row_space_identifiability(D_P, Q_answered, l, tol=tol)
    if base_check["identifiable"]:
        return {
            "status": "optimal",
            "achievable": True,
            "selected_indices": [],
            "n_selected": 0,
            "total_cost": 0.0,
            "cost_lower_bound": 0.0,
            "cost_upper_bound": 0.0,
            "cuts_added": 0,
            "final_identifiable": True,
        }

    # Check if full candidate bank suffices
    Q_all = cand if (Q_answered is None or np.asarray(Q_answered).size == 0) else np.vstack([Q_answered, cand])
    full_check = check_row_space_identifiability(D_P, Q_all, l, tol=tol)
    if not full_check["identifiable"]:
        return {
            "status": "infeasible",
            "achievable": False,
            "selected_indices": [],
            "n_selected": 0,
            "total_cost": 0.0,
            "cost_lower_bound": None,
            "cost_upper_bound": None,
            "cuts_added": 0,
            "final_identifiable": False,
            "remaining_nullspace_witness": full_check["nullspace_witness"],
        }

    def _greedy_feasible_completion(seed_indices: list[int]) -> list[int]:
        cur = list(seed_indices)
        used = set(cur)
        while True:
            Q_sel = cand[cur, :] if cur else None
            if Q_sel is None:
                Q_cur = Q_answered
            elif Q_answered is None or np.asarray(Q_answered).size == 0:
                Q_cur = Q_sel
            else:
                Q_cur = np.vstack([Q_answered, Q_sel])
            chk_g = check_row_space_identifiability(D_P, Q_cur, l, tol=tol)
            if chk_g["identifiable"]:
                return cur
            vg = chk_g["nullspace_witness"]
            assert vg is not None
            vg_norm = max(1e-300, float(np.linalg.norm(vg)))
            hitting = [
                j for j in range(m_c)
                if j not in used and cand_norms[j] > 0.0 and abs(float(np.dot(cand[j], vg))) > tol * cand_norms[j] * vg_norm
            ]
            if not hitting:
                return list(range(m_c))
            best_j = min(hitting, key=lambda j: (float(c_vec[j]), j))
            cur.append(best_j)
            used.add(best_j)

    cuts: list[np.ndarray] = []
    selected_idx: list[int] = []
    # Default iteration cap comfortably handles small exact combinatorial cases (e.g. Vandermonde C(7,2)=21)
    # while still remaining bounded and returning explicit "unresolved" if exceeded.
    iter_cap = max(250, 10 * m_c) if max_iters is None else int(max_iters)
    best_lb = 0.0
    incumbent_idx = _greedy_feasible_completion([])
    best_ub = float(np.sum(c_vec[incumbent_idx])) if incumbent_idx else 0.0

    for _ in range(iter_cap):
        if selected_idx:
            Q_sel = cand[selected_idx, :]
            Q_cur = Q_sel if (Q_answered is None or np.asarray(Q_answered).size == 0) else np.vstack([Q_answered, Q_sel])
        else:
            Q_cur = Q_answered

        chk = check_row_space_identifiability(D_P, Q_cur, l, tol=tol)
        if chk["identifiable"]:
            opt_cost = float(np.sum(c_vec[selected_idx])) if selected_idx else 0.0
            return {
                "status": "optimal",
                "achievable": True,
                "selected_indices": selected_idx,
                "n_selected": len(selected_idx),
                "total_cost": opt_cost,
                "cost_lower_bound": opt_cost,
                "cost_upper_bound": opt_cost,
                "cuts_added": len(cuts),
                "final_identifiable": True,
            }

        v = chk["nullspace_witness"]
        assert v is not None
        v_norm = max(1e-300, float(np.linalg.norm(v)))
        # Scale-invariant cosine hit condition: |q_j^T v| > tol * ||q_j||_2 * ||v||_2
        hit_row = ((cand_norms > 0.0) & (np.abs(cand @ v) > tol * cand_norms * v_norm)).astype(float)
        if float(hit_row.sum()) < 1.0:
            break
        cuts.append(hit_row)

        A_cuts = np.vstack(cuts)
        res = milp(
            c=c_vec,
            integrality=np.ones(m_c, dtype=int),
            bounds=Bounds(lb=np.zeros(m_c), ub=np.ones(m_c)),
            constraints=LinearConstraint(A_cuts, lb=np.ones(len(cuts)), ub=np.full(len(cuts), np.inf)),
        )
        if not res.success or res.x is None:
            return {
                "status": "unresolved",
                "achievable": True,
                "selected_indices": incumbent_idx,
                "n_selected": len(incumbent_idx),
                "total_cost": None,
                "cost_lower_bound": float(best_lb),
                "cost_upper_bound": float(best_ub),
                "incumbent_feasible_indices": incumbent_idx,
                "cuts_added": len(cuts),
                "final_identifiable": False,
                "reason": f"MILP relaxation solver returned non-optimal status: {res.message}",
            }
        best_lb = max(best_lb, float(res.fun))
        selected_idx = [i for i, val in enumerate(res.x) if val > 0.5]

        # Track feasible incumbent upper bound
        comp = _greedy_feasible_completion(selected_idx)
        comp_cost = float(np.sum(c_vec[comp])) if comp else 0.0
        if comp_cost < best_ub:
            best_ub = comp_cost
            incumbent_idx = comp

    # Check once more in case the final MILP iteration achieved optimality
    if selected_idx:
        Q_sel = cand[selected_idx, :]
        Q_cur = Q_sel if (Q_answered is None or np.asarray(Q_answered).size == 0) else np.vstack([Q_answered, Q_sel])
        chk_final = check_row_space_identifiability(D_P, Q_cur, l, tol=tol)
        if chk_final["identifiable"]:
            opt_cost = float(np.sum(c_vec[selected_idx]))
            return {
                "status": "optimal",
                "achievable": True,
                "selected_indices": selected_idx,
                "n_selected": len(selected_idx),
                "total_cost": opt_cost,
                "cost_lower_bound": opt_cost,
                "cost_upper_bound": opt_cost,
                "cuts_added": len(cuts),
                "final_identifiable": True,
            }

    return {
        "status": "unresolved",
        "achievable": True,
        "selected_indices": incumbent_idx,
        "n_selected": len(incumbent_idx),
        "total_cost": None,
        "cost_lower_bound": float(best_lb),
        "cost_upper_bound": float(best_ub),
        "incumbent_feasible_indices": incumbent_idx,
        "cuts_added": len(cuts),
        "final_identifiable": False,
        "reason": f"Reached cutting-plane iteration cap (max_iters={iter_cap}) before closing gap [{best_lb:.6g}, {best_ub:.6g}].",
    }


def check_mixed_affine_branch_identifiability(
    branches_affine: Sequence[tuple[np.ndarray, np.ndarray]],
    Q: np.ndarray | None,
    l_vec: Sequence[float] | np.ndarray,
    tol: float = 1e-9,
) -> dict[str, Any]:
    """Exact mixed affine-branch identifiability criterion: `(U - U) cap ker(Q) subseteq ker(l)`.

    Each branch `k` is specified as an affine set `{x : A_k x = b_k}` (requiring feasibility
    first). Queries `Q` identify `l^T x` globally over `U = union_k U_k` iff for EVERY pair
    of feasible branches `(i, j)` (including `i == j` and `i != j`), no pair `x in U_i, y in U_j`
    satisfies `Q(x - y) = 0` and `l^T (x - y) != 0`.
    """
    l = np.asarray(l_vec, dtype=float).reshape(-1)
    n = l.size
    Q_arr = np.zeros((0, n), dtype=float) if (Q is None or np.asarray(Q).size == 0) else np.asarray(Q, dtype=float)
    if Q_arr.ndim == 1:
        Q_arr = Q_arr.reshape(1, n)

    feasible_branches: list[tuple[int, np.ndarray, np.ndarray]] = []
    infeasible_indices: list[int] = []
    for idx, (A_k, b_k) in enumerate(branches_affine):
        A_mat = np.asarray(A_k, dtype=float)
        b_vec = np.asarray(b_k, dtype=float).reshape(-1)
        if A_mat.size == 0:
            A_mat = np.zeros((0, n), dtype=float)
            x0 = np.zeros(n, dtype=float)
            res_n = 0.0
        else:
            if A_mat.ndim == 1:
                A_mat = A_mat.reshape(1, n)
            x0, *_ = np.linalg.lstsq(A_mat, b_vec, rcond=None)
            res_n = float(np.linalg.norm(A_mat @ x0 - b_vec))
        if res_n > tol * max(1.0, float(np.linalg.norm(b_vec))):
            infeasible_indices.append(idx)
            continue
        feasible_branches.append((idx, A_mat, x0))

    if not feasible_branches:
        return {
            "feasible": False,
            "globally_identifiable": False,
            "n_feasible_branches": 0,
            "infeasible_branch_indices": infeasible_indices,
            "counterexample_pair": None,
        }

    # Check within-branch identifiability (i == j) and cross-branch identifiability (i < j)
    for pos_i, (bi, Ai, x0_i) in enumerate(feasible_branches):
        # Within-branch: l in span(Ai, Q)
        chk_self = check_row_space_identifiability(Ai, Q_arr, l, tol=tol)
        if not chk_self["identifiable"]:
            return {
                "feasible": True,
                "globally_identifiable": False,
                "n_feasible_branches": len(feasible_branches),
                "infeasible_branch_indices": infeasible_indices,
                "counterexample_pair": (bi, bi),
                "reason": "within_branch_unidentified",
            }
        for pos_j in range(pos_i + 1, len(feasible_branches)):
            bj, Aj, x0_j = feasible_branches[pos_j]
            # Solve for u in ker(Ai), v in ker(Aj) such that Q(x0_i + u - x0_j - v) = 0
            # Equivalently block system [Ai, 0; 0, Aj; Q, -Q] [u; v] = [0; 0; Q(x0_j - x0_i)]
            # and check whether l^T(x0_i - x0_j + u - v) can be nonzero.
            blocks = []
            rhs_parts = []
            if Ai.shape[0] > 0:
                blocks.append(np.hstack([Ai, np.zeros((Ai.shape[0], n))]))
                rhs_parts.append(np.zeros(Ai.shape[0]))
            if Aj.shape[0] > 0:
                blocks.append(np.hstack([np.zeros((Aj.shape[0], n)), Aj]))
                rhs_parts.append(np.zeros(Aj.shape[0]))
            if Q_arr.shape[0] > 0:
                blocks.append(np.hstack([Q_arr, -Q_arr]))
                rhs_parts.append(Q_arr @ (x0_j - x0_i))
            if blocks:
                M_pair = np.vstack(blocks)
                rhs_pair = np.concatenate(rhs_parts)
                uv0, *_ = np.linalg.lstsq(M_pair, rhs_pair, rcond=None)
                pair_res = float(np.linalg.norm(M_pair @ uv0 - rhs_pair))
                if pair_res > tol * max(1.0, float(np.linalg.norm(rhs_pair))):
                    continue  # Queries strictly separate branches bi and bj!
                # Check if particular solution disagrees on l, OR if homogeneous nullspace hits [l, -l]
                diff_val = float(np.dot(l, (x0_i + uv0[:n]) - (x0_j + uv0[n:])))
                if abs(diff_val) > tol * max(1.0, float(np.linalg.norm(l))):
                    return {
                        "feasible": True,
                        "globally_identifiable": False,
                        "n_feasible_branches": len(feasible_branches),
                        "infeasible_branch_indices": infeasible_indices,
                        "counterexample_pair": (bi, bj),
                        "reason": "cross_branch_equal_query_disagreement",
                    }
                l_pair = np.concatenate([l, -l])
                if not check_row_space_identifiability(M_pair, None, l_pair, tol=tol)["identifiable"]:
                    return {
                        "feasible": True,
                        "globally_identifiable": False,
                        "n_feasible_branches": len(feasible_branches),
                        "infeasible_branch_indices": infeasible_indices,
                        "counterexample_pair": (bi, bj),
                        "reason": "cross_branch_subspace_disagreement",
                    }
            else:
                # No queries and no constraints: check if x0_i, x0_j differ on l
                if abs(float(np.dot(l, x0_i - x0_j))) > tol * max(1.0, float(np.linalg.norm(l))):
                    return {
                        "feasible": True,
                        "globally_identifiable": False,
                        "n_feasible_branches": len(feasible_branches),
                        "infeasible_branch_indices": infeasible_indices,
                        "counterexample_pair": (bi, bj),
                        "reason": "cross_branch_unqueried_disagreement",
                    }

    return {
        "feasible": True,
        "globally_identifiable": True,
        "n_feasible_branches": len(feasible_branches),
        "infeasible_branch_indices": infeasible_indices,
        "counterexample_pair": None,
    }


# ---------------------------------------------------------------------------
# 4. Excluded-Evidence Isolation Auditor (Use_p(E))
# ---------------------------------------------------------------------------

def audit_excluded_evidence_isolation(
    engine: Callable[[list[EvidenceItem]], Any],
    evidence_chain: Sequence[EvidenceItem],
    excluded_indices: Sequence[int] | None = None,
    n_mutations: int = 100,
    seed: int = 0,
) -> dict[str, Any]:
    """Counterfactually mutate excluded/suppressed evidence items and audit output invariance.

    Matches Lean Theorem 17 (`excluded_evidence_invariance`): any engine factoring
    strictly through `admissibleFilter` achieves `0` leaks (`leakage_rate = 0.0`)
    across arbitrary value perturbations, deletions, and synthetic excluded injections.
    """
    rng = np.random.default_rng(seed)
    base_chain = list(evidence_chain)
    if excluded_indices is None:
        excl_idx = [i for i, item in enumerate(base_chain) if not item.admissible]
    else:
        excl_idx = list(excluded_indices)

    base_out = engine(base_chain)
    n_leaks = 0
    leak_examples: list[dict[str, Any]] = []

    for m_i in range(n_mutations):
        mutated = list(base_chain)
        mode = m_i % 3

        if mode == 0 and excl_idx:
            # Extreme polarity/magnitude replacement on excluded items
            for idx in excl_idx:
                orig = mutated[idx]
                shock = float(rng.choice([-10.0, -5.0, -2.5, 2.5, 5.0, 10.0]))
                mutated[idx] = EvidenceItem(
                    item_id=f"{orig.item_id}_mut{m_i}",
                    feature=orig.feature,
                    value=shock,
                    admissible=False,
                    register=orig.register,
                    provenance="suppressed_mutated",
                )
        elif mode == 1 and excl_idx:
            # Drop all or a subset of excluded items
            keep_set = set(excl_idx)
            mutated = [item for i, item in enumerate(mutated) if i not in keep_set]
        else:
            # Inject synthetic adversarial excluded items at random positions
            n_inj = int(rng.integers(1, 4))
            for k in range(n_inj):
                pos = int(rng.integers(0, len(mutated) + 1))
                inj = EvidenceItem(
                    item_id=f"injected_excl_{m_i}_{k}",
                    feature="suppressed_signal",
                    value=float(rng.choice([-8.0, 8.0])),
                    admissible=False,
                    register="M",
                    provenance="excluded_hearsay",
                )
                mutated.insert(pos, inj)

        out_mut = engine(mutated)
        if out_mut != base_out:
            n_leaks += 1
            if len(leak_examples) < 5:
                leak_examples.append(
                    {
                        "mutation_index": m_i,
                        "mode": ["replace", "delete", "inject"][mode],
                        "base_output": base_out,
                        "mutated_output": out_mut,
                    }
                )

    return {
        "n_mutations": int(n_mutations),
        "n_excluded_base": len(excl_idx),
        "n_leaks": int(n_leaks),
        "leakage_rate": float(n_leaks / max(1, n_mutations)),
        "is_isolated": (n_leaks == 0),
        "leak_examples": leak_examples,
    }


# ---------------------------------------------------------------------------
# 4B. Independent Ground-Truth Predicates (Harness Test 1: Label Provenance)
# ---------------------------------------------------------------------------

def independent_normative_irreducibility_truth(
    branches: Sequence[DoctrinalBranch],
    candidate_queries: Sequence[CandidateQuery],
) -> bool:
    """Independent ground-truth predicate for normative irreducibility (P18-7).

    Shares ZERO code with `select_minimal_decisive_queries` or `milp`.
    Partitions branches into equivalence classes by their complete observable
    factual signature vector across all candidate queries. A dossier is
    normatively irreducible iff at least one observable factual equivalence
    class contains >= 2 branches with distinct dispositions (i.e., incompatible
    admissible readings survive EVERY possible factual resolution).
    """
    qids = [q.query_id for q in candidate_queries]
    classes: dict[tuple[Any, ...], set[int]] = {}
    for br in branches:
        sig_vec = tuple(br.query_signatures.get(qid, None) for qid in qids)
        classes.setdefault(sig_vec, set()).add(int(br.disposition))
    return any(len(disps) > 1 for disps in classes.values())


def independent_pinned_tree_conflict_truth(
    nodes: Sequence[str],
    edges: Sequence[tuple[Any, ...]],
    pinned_nodes: Mapping[str, float],
    tol: float = 1e-9,
) -> bool:
    """Independent ground-truth predicate for pinned statutory tree conflict.

    Shares ZERO code with `check_relative_h1_obstruction` or SVD. Runs pure BFS
    path-offset telescoping from pinned roots over unit-coefficient edges.
    """
    if len(pinned_nodes) <= 1:
        return False
    adj: dict[str, list[tuple[str, float]]] = {str(n): [] for n in nodes}
    for e in edges:
        u, v = str(e[0]), str(e[1])
        w = float(e[-1])
        adj.setdefault(u, []).append((v, w))
        adj.setdefault(v, []).append((u, -w))

    assigned: dict[str, float] = {}
    for p_root, p_val in pinned_nodes.items():
        p_root = str(p_root)
        p_val = float(p_val)
        if p_root in assigned:
            if abs(assigned[p_root] - p_val) > tol:
                return True
            continue
        assigned[p_root] = p_val
        q = [p_root]
        head = 0
        while head < len(q):
            u = q[head]
            head += 1
            for v, delta in adj.get(u, []):
                implied = assigned[u] + delta
                if v in pinned_nodes and abs(implied - float(pinned_nodes[v])) > tol:
                    return True
                if v in assigned:
                    if abs(assigned[v] - implied) > tol:
                        return True
                else:
                    assigned[v] = implied
                    q.append(v)
    return False


def independent_judge_escalation_truth(dossier: RelativeSheafLegalFiber) -> bool:
    """Independent ground truth for whether human judge escalation is required (P18-7).

    True iff either (a) pinned statutory boundaries conflict along path offsets, OR
    (b) incompatible admissible doctrinal readings survive all observable factual queries.
    Uses ZERO functions from any scored engine (`check_relative_h1_obstruction`,
    `select_minimal_decisive_queries`, `milp`, SVD).
    """
    if dossier.category == "bright_line":
        return False
    tree_conflict = independent_pinned_tree_conflict_truth(
        dossier.nodes, dossier.edges, dossier.pinned_nodes
    )
    norm_irred = independent_normative_irreducibility_truth(
        dossier.branches, dossier.candidate_queries
    )
    return bool(tree_conflict or norm_irred)


def _escalation_classification_metrics(
    y_true: Sequence[bool], y_pred: Sequence[bool]
) -> dict[str, Any]:
    tp = sum(1 for t, p in zip(y_true, y_pred) if t and p)
    fp = sum(1 for t, p in zip(y_true, y_pred) if (not t) and p)
    fn = sum(1 for t, p in zip(y_true, y_pred) if t and (not p))
    tn = sum(1 for t, p in zip(y_true, y_pred) if (not t) and (not p))
    prec = tp / max(1, tp + fp) if (tp + fp) > 0 else 0.0
    rec = tp / max(1, tp + fn) if (tp + fn) > 0 else 0.0
    f1 = (2.0 * prec * rec / (prec + rec)) if (prec + rec) > 0 else 0.0
    fpr = fp / max(1, fp + tn) if (fp + tn) > 0 else 0.0
    return {
        "tp": int(tp),
        "fp": int(fp),
        "fn": int(fn),
        "tn": int(tn),
        "recall_pct": round(100.0 * rec, 2),
        "precision_pct": round(100.0 * prec, 2),
        "f1_pct": round(100.0 * f1, 2),
        "false_escalation_rate_pct": round(100.0 * fpr, 2),
    }


def evaluate_trivial_escalation_baselines(
    dossiers: Sequence[RelativeSheafLegalFiber],
    seed: int = 202618,
) -> dict[str, dict[str, Any]]:
    """Harness Test 4 trivial escalation baselines scored against independent ground truth."""
    y_true = [independent_judge_escalation_truth(d) for d in dossiers]
    rng = np.random.default_rng(seed)
    n = len(dossiers)
    return {
        "trivial_always_escalate": _escalation_classification_metrics(y_true, [True] * n),
        "trivial_never_escalate": _escalation_classification_metrics(y_true, [False] * n),
        "trivial_random_50pct": _escalation_classification_metrics(
            y_true, [bool(x) for x in rng.integers(0, 2, size=n)]
        ),
        "one_line_plural_branches_rule": _escalation_classification_metrics(
            y_true, [len(d.branches) > 1 for d in dossiers]
        ),
    }


# ---------------------------------------------------------------------------
# 5. Four Competing Legal Reasoning Engines (Blind Derivation + Fair Baselines)
# ---------------------------------------------------------------------------

def _evidence_signal(chain: Sequence[EvidenceItem], isolated: bool) -> float:
    """Compute mean evidentiary signal with or without `admissibleFilter`."""
    items = [e for e in chain if e.admissible] if isolated else list(chain)
    if not items:
        return 0.5
    return float(np.mean([e.value for e in items]))


def _derive_blind_fiber(branches: Sequence[DoctrinalBranch], sig: float) -> tuple[int, ...]:
    """Derive branch dispositions blindly from evidence signal `sig` vs `rule_threshold`.
    NEVER reads or echoes `branch.disposition` (P18-1 fix)."""
    return tuple(sorted({1 if sig >= float(b.rule_threshold) else 0 for b in branches}))


def evaluate_single_reading_classifier(
    dossier: RelativeSheafLegalFiber,
    evidence_override: Sequence[EvidenceItem] | None = None,
    enforce_isolation: bool = False,
) -> dict[str, Any]:
    """Engine (a): Single-Reading Flat Classifier (blind evidence derivation, non-trivial escalation)."""
    chain = dossier.evidence_chain if evidence_override is None else evidence_override
    default_branch = dossier.branches[0]
    sig = _evidence_signal(chain, isolated=enforce_isolation)
    disp = 1 if sig >= float(default_branch.rule_threshold) else 0
    # Non-trivial escalation rule (P18-7): escalate on borderline evidence signal or unqueried plural branches
    margin = abs(sig - float(default_branch.rule_threshold))
    requires_judge = bool(
        (dossier.category != "bright_line" and (margin <= 0.12 or (len(dossier.branches) > 1 and not dossier.candidate_queries)))
    )
    op_units = len(chain) + 1

    return {
        "engine": "single_reading_flat",
        "predicted_fiber": (disp,),
        "blind_derived_fiber": (disp,),
        "predicted_value": float(disp),
        "is_phantom_consensus": False,
        "detected_obstruction": False,
        "queries_used": 0,
        "requires_human_judge": requires_judge,
        "deterministic_op_units": int(op_units),
    }


def evaluate_bayesian_prior_averaging(
    dossier: RelativeSheafLegalFiber,
    evidence_override: Sequence[EvidenceItem] | None = None,
    enforce_isolation: bool = False,
) -> dict[str, Any]:
    """Engine (b): Bayesian Prior Averaging (blind derivation + non-trivial posterior uncertainty escalation)."""
    chain = dossier.evidence_chain if evidence_override is None else evidence_override
    sig = _evidence_signal(chain, isolated=enforce_isolation)

    if dossier.category == "bright_line":
        disp = 1 if sig >= float(dossier.branches[0].rule_threshold) else 0
        return {
            "engine": "bayesian_prior_averaging",
            "predicted_fiber": (disp,),
            "blind_derived_fiber": (disp,),
            "predicted_value": float(disp),
            "is_phantom_consensus": False,
            "detected_obstruction": False,
            "queries_used": 0,
            "requires_human_judge": False,
            "deterministic_op_units": int(len(chain) + 2),
        }

    # Blind evidence-derived branch outcomes for fair blind scoring
    blind_fiber = _derive_blind_fiber(dossier.branches, sig)

    # Prior-weighted expectation across doctrinal priors tilted by raw/isolated signal
    weights = np.array([max(1e-6, float(b.prior_weight)) for b in dossier.branches], dtype=float)
    if not enforce_isolation:
        excl_shift = sig - _evidence_signal(chain, isolated=True)
        for idx, b in enumerate(dossier.branches):
            tilt = float(np.exp(0.35 * excl_shift * (2 * b.disposition - 1)))
            weights[idx] *= tilt

    weights = weights / np.sum(weights)
    disps = np.array([float(b.disposition) for b in dossier.branches], dtype=float)
    expected_val = float(np.dot(weights, disps))
    admissible_set = sorted({int(b.disposition) for b in dossier.branches})
    is_phantom = not any(abs(expected_val - float(a)) <= 1e-9 for a in admissible_set)
    # Non-trivial escalation rule (P18-7): escalate when posterior expectation lies in ambiguous interior [0.2, 0.8]
    requires_judge = bool(0.20 <= expected_val <= 0.80)
    op_units = len(chain) + 3 * len(dossier.branches) + len(dossier.candidate_queries)

    return {
        "engine": "bayesian_prior_averaging",
        "predicted_fiber": (round(expected_val, 6),) if is_phantom else blind_fiber,
        "blind_derived_fiber": blind_fiber,
        "predicted_value": expected_val,
        "is_phantom_consensus": bool(is_phantom),
        "detected_obstruction": False,
        "queries_used": len(dossier.candidate_queries),
        "requires_human_judge": requires_judge,
        "deterministic_op_units": int(op_units),
    }


def evaluate_unpinned_global_sheaf(
    dossier: RelativeSheafLegalFiber,
    evidence_override: Sequence[EvidenceItem] | None = None,
    enforce_isolation: bool = True,
) -> dict[str, Any]:
    """Engine (c): Unpinned Global-Only Sheaf Checker (blind derivation + greedy escalation rule)."""
    chain = dossier.evidence_chain if evidence_override is None else evidence_override
    sig = _evidence_signal(chain, isolated=enforce_isolation)
    sheaf = check_relative_h1_obstruction(
        edges=dossier.edges,
        pinned_nodes={},  # Unpinned only!
        nodes=dossier.nodes,
    )
    detected_obs = bool(sheaf["has_unpinned_obstruction"])
    disp = 1 if sig >= float(dossier.branches[0].rule_threshold) else 0
    fiber = (disp,)

    # Non-trivial escalation rule (P18-7): unpinned H^1 obstruction OR greedy cover leaves uncovered rival pairs
    if dossier.category == "nonconvex_multibranch":
        g_plan = select_greedy_hitting_set_queries(dossier.branches, dossier.candidate_queries)
        n_conf = sum(
            1
            for i in range(len(dossier.branches))
            for j in range(i + 1, len(dossier.branches))
            if dossier.branches[i].disposition != dossier.branches[j].disposition
        )
        requires_judge = bool(detected_obs or (g_plan["n_hittable_pairs"] < n_conf))
        q_used = int(g_plan["n_selected"])
    else:
        requires_judge = detected_obs
        q_used = 0

    n_v = max(1, len(dossier.nodes))
    n_e = max(1, len(dossier.edges))
    op_units = len(chain) + n_v * n_e * n_v + len(dossier.candidate_queries)

    return {
        "engine": "unpinned_global_sheaf",
        "predicted_fiber": fiber,
        "blind_derived_fiber": fiber,
        "predicted_value": float(disp),
        "is_phantom_consensus": False,
        "detected_obstruction": detected_obs,
        "queries_used": q_used,
        "requires_human_judge": requires_judge,
        "deterministic_op_units": int(op_units),
    }


def _topological_order_dag(
    dag_nodes: Sequence[EvidentiaryDAGNode],
) -> list[EvidentiaryDAGNode]:
    """Validate an evidentiary DAG and return a strict topological order (Kahn's algorithm).

    Checks unique `node_id`s, boolean `directly_excluded` flags, finite numeric values,
    existing non-self parent references, and strict acyclicity (raising `ValueError` on
    any cycle). Every parent is guaranteed to precede all of its children in the returned
    order, completely independent of `hop_depth`, vertex IDs, or input list order.
    """
    if not dag_nodes:
        return []
    ids = [n.node_id for n in dag_nodes]
    if len(set(ids)) != len(ids):
        raise ValueError("Evidentiary DAG contains duplicate node_id entries")
    node_map = {n.node_id: n for n in dag_nodes}
    indeg: dict[str, int] = {nid: 0 for nid in ids}
    children: dict[str, list[str]] = {nid: [] for nid in ids}
    for n in dag_nodes:
        if not isinstance(n.directly_excluded, bool):
            raise ValueError(f"Non-boolean directly_excluded on DAG node {n.node_id!r}")
        if not math.isfinite(float(n.value)):
            raise ValueError(f"Non-finite value on DAG node {n.node_id!r}")
        seen_parents: set[str] = set()
        for p in n.parents:
            if p not in node_map:
                raise ValueError(f"DAG node {n.node_id!r} references missing parent {p!r}")
            if p == n.node_id:
                raise ValueError(f"DAG node {n.node_id!r} has self-loop parent")
            if p not in seen_parents:
                seen_parents.add(p)
                children[p].append(n.node_id)
                indeg[n.node_id] += 1

    # Kahn's topological sort
    ready = [nid for nid in ids if indeg[nid] == 0]
    topo_ids: list[str] = []
    head = 0
    while head < len(ready):
        u = ready[head]
        head += 1
        topo_ids.append(u)
        for v in children[u]:
            indeg[v] -= 1
            if indeg[v] == 0:
                ready.append(v)

    if len(topo_ids) != len(ids):
        raise ValueError("Evidentiary DAG is cyclic (violates acyclic derivation precondition)")
    return [node_map[nid] for nid in topo_ids]


def validate_admissibility_preconditions(
    dossier: RelativeSheafLegalFiber | None = None,
    evidence_chain: Sequence[EvidenceItem] | None = None,
    dag_nodes: Sequence[EvidentiaryDAGNode] | None = None,
    *,
    require_branch_dispositions: bool = True,
) -> dict[str, Any]:
    """Validate structural and admissibility preconditions cleanly before adjudication (R42).

    Checks:
      1. If `dossier` is supplied: non-empty `branches`, finite numeric `rule_threshold`s,
         and (when `require_branch_dispositions=True`, i.e., supplied mode) valid binary
         dispositions `{0, 1}`. In derived/unlabeled mode (`require_branch_dispositions=False`),
         `branch.disposition` is optional (`None` allowed and never read).
      2. If `evidence_chain` is supplied: finite numeric item values and boolean `admissible` flags.
      3. If `dag_nodes` is supplied: unique `node_id`s, finite numeric values, valid parent
         references, boolean `directly_excluded`, and strict DAG acyclicity (Kahn topological order).
    """
    if dossier is not None:
        if not dossier.branches:
            raise ValueError(f"Dossier {dossier.dossier_id!r} must contain at least one branch")
        for br in dossier.branches:
            if require_branch_dispositions and br.disposition not in (0, 1):
                raise ValueError(f"Invalid branch disposition {br.disposition!r} on {br.branch_id!r}")
            if not math.isfinite(float(br.rule_threshold)):
                raise ValueError(f"Non-finite rule_threshold on {br.branch_id!r}")

    if evidence_chain is not None:
        for ev in evidence_chain:
            if not isinstance(ev.admissible, bool):
                raise ValueError(f"Non-boolean admissible flag on {ev.item_id!r}")
            if not math.isfinite(float(ev.value)):
                raise ValueError(f"Non-finite evidence value on {ev.item_id!r}")

    if dag_nodes is not None and len(dag_nodes) > 0:
        _topological_order_dag(dag_nodes)

    return {"valid": True}


def evaluate_p18_hybrid_engine(
    dossier: RelativeSheafLegalFiber,
    evidence_override: Sequence[EvidenceItem] | None = None,
    dag_override: Sequence[EvidentiaryDAGNode] | None = None,
    *,
    branch_outcome_mode: str = "supplied",
) -> dict[str, Any]:
    """Engine (d): Hybrid Multi-Branch Relative-Sheaf + Hitting-Set Decisive-Query Engine (P18).

    Phase VII/VIII Integrity Guarantees (R42 / v5):
      - Validates admissibility and DAG preconditions cleanly via
        `validate_admissibility_preconditions`.
      - Strictly separates SUPPLIED vs. DERIVED branch outcomes across ALL stages
        (fiber construction, hitting-set query planning, AND judge escalation!):
          * `branch_outcome_mode="derived"`: derives every branch disposition strictly
            from admissible evidence vs. `branch.rule_threshold` — NEVER reads or requires
            `branch.disposition` (`disposition=None` succeeds identically!).
          * `branch_outcome_mode="supplied"`: evaluates consistency and minimal decisive
            query planning on supplied branch dispositions (the consistency/query-planning
            condition) while ALWAYS reporting `derived_condition` alongside
            `supplied_condition` transparently.
    """
    if branch_outcome_mode not in ("supplied", "derived"):
        raise ValueError(f"branch_outcome_mode must be 'supplied' or 'derived'; got {branch_outcome_mode!r}")

    active_dag = dag_override if dag_override is not None else (dossier.ev_dag if dossier.ev_dag else None)
    chain = dossier.evidence_chain if evidence_override is None else evidence_override
    validate_admissibility_preconditions(
        dossier=dossier,
        evidence_chain=None if active_dag else chain,
        dag_nodes=active_dag,
        require_branch_dispositions=(branch_outcome_mode == "supplied"),
    )

    if active_dag:
        propagated = propagate_dag_evidence(active_dag)
        taint_info = compute_transitive_taint(propagated)
        clean_nodes = taint_info["clean_nodes"]
        adm_sig = float(np.mean([n.value for n in clean_nodes])) if clean_nodes else 0.0
        n_ev_ops = len(active_dag) * 2
    else:
        adm_items = [e for e in chain if e.admissible]
        adm_sig = float(np.mean([e.value for e in adm_items])) if adm_items else 0.5
        n_ev_ops = len(chain)

    # Step 1: Relative sheaf cohomology audit H^1(G, P; F)
    sheaf = check_relative_h1_obstruction(
        edges=dossier.edges,
        pinned_nodes=dossier.pinned_nodes,
        nodes=dossier.nodes,
    )
    detected_obs = bool(sheaf["has_relative_obstruction"])

    # Step 2: Optional linear functional identifiability check
    ident_report: dict[str, Any] | None = None
    ident_ops = 0
    if dossier.target_functional is not None:
        ident_report = check_row_space_identifiability(
            D_P=sheaf["D_P"],
            Q=dossier.answered_queries,
            l_vec=dossier.target_functional,
        )
        ident_ops = int(sheaf["D_P"].shape[0] * sheaf["D_P"].shape[1] * max(1, sheaf["D_P"].shape[1]))

    # Step 3A: STRICTLY DERIVED (end-to-end blind) condition — ZERO reads of `b.disposition`!
    derived_branches = [
        DoctrinalBranch(
            branch_id=b.branch_id,
            doctrine_name=b.doctrine_name,
            disposition=1 if adm_sig >= float(b.rule_threshold) else 0,
            prior_weight=b.prior_weight,
            query_signatures=b.query_signatures,
            rule_threshold=b.rule_threshold,
        )
        for b in dossier.branches
    ]
    if dossier.category == "bright_line":
        blind_fiber = (int(derived_branches[0].disposition),)
        derived_qplan = select_minimal_decisive_queries(derived_branches[:1], dossier.candidate_queries)
        derived_req_judge = detected_obs
    else:
        blind_fiber = tuple(sorted({int(b.disposition) for b in derived_branches}))
        derived_qplan = select_minimal_decisive_queries(derived_branches, dossier.candidate_queries)
        derived_req_judge = bool(
            detected_obs
            or (len(blind_fiber) > 1 and not derived_qplan["fully_factually_identifiable"])
        )

    derived_condition = {
        "predicted_fiber": blind_fiber,
        "queries_used": int(derived_qplan["n_selected"]),
        "fully_factually_identifiable": bool(derived_qplan["fully_factually_identifiable"]),
        "requires_human_judge": bool(derived_req_judge),
    }

    # Step 3B: SUPPLIED branch-outcome condition (only computed when mode == "supplied")
    supplied_condition: dict[str, Any] | None = None
    if branch_outcome_mode == "supplied":
        if dossier.category == "bright_line":
            supplied_union_ref = (int(dossier.branches[0].disposition),)
            supplied_qplan = select_minimal_decisive_queries(dossier.branches[:1], dossier.candidate_queries)
            supplied_req_judge = detected_obs
        else:
            supplied_union_ref = tuple(sorted({int(b.disposition) for b in dossier.branches}))
            supplied_qplan = select_minimal_decisive_queries(dossier.branches, dossier.candidate_queries)
            supplied_req_judge = bool(
                detected_obs
                or (len(supplied_union_ref) > 1 and not supplied_qplan["fully_factually_identifiable"])
            )
        supplied_condition = {
            "supplied_union_fiber": supplied_union_ref,
            "queries_used": int(supplied_qplan["n_selected"]),
            "fully_factually_identifiable": bool(supplied_qplan["fully_factually_identifiable"]),
            "requires_human_judge": bool(supplied_req_judge),
        }
        active_qplan = supplied_qplan
        active_req_judge = supplied_req_judge
        supplied_union_out: tuple[int, ...] | None = supplied_union_ref
    else:
        active_qplan = derived_qplan
        active_req_judge = derived_req_judge
        supplied_union_out = None

    n_v = max(1, len(dossier.nodes))
    n_e = max(1, len(dossier.edges))
    sheaf_ops = 2 * n_v * n_e * n_v
    milp_ops = int(active_qplan["n_conflict_pairs"] * max(1, active_qplan["n_total_candidates"]))
    op_units = n_ev_ops + sheaf_ops + ident_ops + milp_ops

    return {
        "engine": "p18_hybrid_relative_sheaf",
        "branch_outcome_mode": branch_outcome_mode,
        "predicted_fiber": blind_fiber,
        "blind_derived_fiber": blind_fiber,
        "supplied_union_fiber_reference": supplied_union_out,
        "derived_condition": derived_condition,
        "supplied_condition": supplied_condition,
        "admissible_signal": round(float(adm_sig), 8),
        "predicted_value": None if len(blind_fiber) > 1 else float(blind_fiber[0]),
        "is_phantom_consensus": False,
        "detected_obstruction": detected_obs,
        "relative_obstruction_norm": float(sheaf["relative_obstruction_norm"]),
        "unpinned_h1_dim": int(sheaf["unpinned_h1_dim"]),
        "relative_h1_dim": int(sheaf["relative_h1_dim"]),
        "relative_differential_injective": bool(sheaf["relative_differential_injective"]),
        "queries_used": int(active_qplan["n_selected"]),
        "queries_total_candidates": int(active_qplan["n_total_candidates"]),
        "fully_factually_identifiable": bool(active_qplan["fully_factually_identifiable"]),
        "requires_human_judge": bool(active_req_judge),
        "identifiability_report": ident_report,
        "deterministic_op_units": int(op_units),
    }


# ---------------------------------------------------------------------------
# 6. 100-Dossier Benchmark Corpus Generator (UNCLOS Art. 121(3) + Statutory Trees + Bright-Line)
# ---------------------------------------------------------------------------

def build_unclos_and_statutory_dossiers(seed: int = 42) -> list[RelativeSheafLegalFiber]:
    """Build the 100-dossier P18 legal benchmark suite.

    Exact composition (100 dossiers total):
      - 40 Tree-Pinned Relative-Sheaf Dossiers:
          Anchored by the 3-jurisdiction statutory loophole (`A - B - C`, pins
          `x_A = 0, x_C = 1`, zero-shift clauses `omega_1 = omega_2 = 0`), plus
          39 statutory/treaty clause trees (`3` to `7` nodes, `2` to `3` pinned
          jurisdictional boundaries): 30 boundary-conflicted (`[b] != 0`) and
          10 boundary-compatible (`[b] = 0`).
      - 30 Non-Convex Multi-Branch Evidentiary Dossiers:
          Anchored by UNCLOS Art. 121(3) (`artisanalIslet` and `reclaimedOutpost`
          under rival VCLT Art. 31-33 readings `tribunal2016`, `disjunctiveTextual`,
          `subsequentPractice`), plus 28 non-convex multi-branch dossiers (`3` to `6`
          admissible doctrinal branches, `8` to `14` candidate factual queries with
          `1` to `3` minimal hitting-set decisive queries, split between factually
          resolvable dossiers and normatively irreducible Register-O dossiers).
      - 30 Bright-Line Unambiguous Dossiers (Matched Adverse Control):
          Anchored by UNCLOS Art. 121(3) unanimous features (`barrenReef`,
          `inhabitedIsland`) plus 28 bright-line statutory threshold rules with
          singleton fibers (`|I(E)| = 1`) and zero boundary conflicts.
    """
    rng = np.random.default_rng(seed)
    dossiers: list[RelativeSheafLegalFiber] = []

    # ------------------------------------------------------------------
    # Family A: 40 Tree-Pinned Relative-Sheaf Dossiers (30 conflicted, 10 compatible)
    # ------------------------------------------------------------------
    # Anchor A0: Canonical 3-jurisdiction statutory loophole (exact Lean Theorem 8 witness)
    dossiers.append(
        RelativeSheafLegalFiber(
            dossier_id="A00_loophole_3jurisdiction",
            title="3-Jurisdiction Statutory Loophole Tree (A-B-C)",
            category="tree_pinned_sheaf",
            anchor="three_jurisdiction_loophole",
            evidence_chain=[
                EvidenceItem("ev_a0_1", "jurisdiction_A_ruling", 0.2, True),
                EvidenceItem("ev_a0_2", "treaty_bridge_B", 0.5, True),
                EvidenceItem("ev_a0_3", "jurisdiction_C_ruling", 0.8, True),
                EvidenceItem("ev_a0_excl", "unverified_diplomatic_cable", -4.0, False),
            ],
            nodes=["J_A", "Bridge_B", "J_C"],
            edges=[("J_A", "Bridge_B", 0.0), ("Bridge_B", "J_C", 0.0)],
            pinned_nodes={"J_A": 0.0, "J_C": 1.0},
            branches=[
                DoctrinalBranch("dom_A", "Jurisdiction A Boundary Pin", 0, 0.50),
                DoctrinalBranch("dom_C", "Jurisdiction C Boundary Pin", 1, 0.50),
            ],
            candidate_queries=[],
            target_functional=np.array([0.0, 1.0, 0.0]),
            true_has_relative_obstruction=True,
            true_fiber_dispositions=(0, 1),
            true_is_singleton_bright_line=False,
            true_min_queries_to_resolve=0,
            true_normatively_irreducible=True,
        )
    )

    for idx in range(1, 40):
        is_conflicted = idx < 30  # A00..A29 => 30 conflicted; A30..A39 => 10 compatible
        n_nodes = int(rng.integers(3, 8))
        nodes = [f"C_{k}" for k in range(n_nodes)]

        # Construct a genuine acyclic tree (path or branching statutory tree)
        edges: list[tuple[str, str, float]] = []
        true_x = np.zeros(n_nodes, dtype=float)
        true_x[0] = float(rng.integers(-2, 3))
        parent = [-1] * n_nodes
        for k in range(1, n_nodes):
            # Mix pure chains (exact A-B-C generalizations) and branching statutory trees
            p = k - 1 if (idx % 2 == 1 or k == 1) else int(rng.integers(0, k))
            parent[k] = p
            offset = float(rng.integers(-2, 3))
            true_x[k] = true_x[p] + offset
            edges.append((nodes[p], nodes[k], offset))

        # Pin leaf/boundary nodes (root and 1-2 leaves)
        children_count = [0] * n_nodes
        for k in range(1, n_nodes):
            children_count[parent[k]] += 1
        leaves = [k for k in range(1, n_nodes) if children_count[k] == 0]
        pinned: dict[str, float] = {nodes[0]: float(true_x[0])}
        target_leaf = leaves[-1]
        if is_conflicted:
            delta = float(rng.choice([-2.0, -1.0, 1.0, 2.0]))
            pinned[nodes[target_leaf]] = float(true_x[target_leaf] + delta)
            if len(leaves) >= 2 and idx % 3 == 0:
                pinned[nodes[leaves[0]]] = float(true_x[leaves[0]])
        else:
            for lf in leaves[:2]:
                pinned[nodes[lf]] = float(true_x[lf])

        ev_chain = [
            EvidenceItem(f"ev_a{idx}_1", "clause_text", 0.6 if is_conflicted else 0.75, True),
            EvidenceItem(f"ev_a{idx}_2", "enactment_record", 0.55 if is_conflicted else 0.80, True),
            EvidenceItem(f"ev_a{idx}_excl1", "excluded_committee_rumor", -5.0, False),
            EvidenceItem(f"ev_a{idx}_excl2", "privileged_memo", 5.0, False),
        ]

        if is_conflicted:
            branches = [
                DoctrinalBranch(f"br_a{idx}_p0", "Origin Statute Priority", 0, 0.45),
                DoctrinalBranch(f"br_a{idx}_p1", "Forum Boundary Priority", 1, 0.55),
            ]
            true_fiber = (0, 1)
        else:
            branches = [
                DoctrinalBranch(f"br_a{idx}_harmonized", "Harmonized Tree Section", 1, 1.0),
            ]
            true_fiber = (1,)

        l_vec = np.zeros(n_nodes, dtype=float)
        l_vec[min(1, n_nodes - 1)] = 1.0

        dossiers.append(
            RelativeSheafLegalFiber(
                dossier_id=f"A{idx:02d}_tree_sheaf",
                title=f"Pinned Statutory Tree #{idx:02d} ({'Conflicted' if is_conflicted else 'Compatible'})",
                category="tree_pinned_sheaf",
                anchor="three_jurisdiction_loophole" if idx <= 3 else "statutory_tree",
                evidence_chain=ev_chain,
                nodes=nodes,
                edges=edges,
                pinned_nodes=pinned,
                branches=branches,
                candidate_queries=[],
                target_functional=l_vec,
                true_has_relative_obstruction=is_conflicted,
                true_fiber_dispositions=true_fiber,
                true_is_singleton_bright_line=False,
                true_min_queries_to_resolve=0,
                true_normatively_irreducible=is_conflicted,
            )
        )

    # ------------------------------------------------------------------
    # Family B: 30 Non-Convex Multi-Branch Evidentiary Dossiers
    # ------------------------------------------------------------------
    # Anchor B0: UNCLOS Art. 121(3) Artisanal Islet (exact Lean Theorem 3 & 4 witness)
    b0_queries = [
        CandidateQuery("q_freshwater_yearround", "Hydrogeological year-round potable lens survey", cost=1.0),
        CandidateQuery("q_historical_artisanal", "Historical archival proof of sustained artisanal fishing", cost=1.0),
        CandidateQuery("q_external_supply_dep", "Dependency audit on external resupply vessels", cost=1.5),
        CandidateQuery("q_soil_vegetation", "Botanical natural soil survey", cost=1.0),
        CandidateQuery("q_low_tide_elevation", "Bathymetric high-tide elevation check", cost=1.0),
        CandidateQuery("q_navigation_beacon", "Presence of automated lighthouse", cost=0.8),
        CandidateQuery("q_cable_transit", "Subsea cable corridor survey", cost=1.2),
        CandidateQuery("q_weather_station", "Automated meteorological station check", cost=0.8),
    ]
    # Note: tribunal2016 vs disjunctiveTextual/subsequentPractice is a doctrinal VCLT split
    # on an artisanal islet (irreducible normative choice, though sub-readings differ on factual tests).
    dossiers.append(
        RelativeSheafLegalFiber(
            dossier_id="B00_unclos_artisanal_islet",
            title="UNCLOS Art. 121(3) Artisanal Islet (VCLT Doctrinal Triad)",
            category="nonconvex_multibranch",
            anchor="UNCLOS_121_3",
            evidence_chain=[
                EvidenceItem("ev_u1_1", "high_tide_elevation", 1.0, True),
                EvidenceItem("ev_u1_2", "artisanal_fishery_camp", 0.7, True),
                EvidenceItem("ev_u1_3", "no_permanent_municipality", 0.2, True),
                EvidenceItem("ev_u1_excl", "unauthenticated_claim_map", -6.0, False),
            ],
            nodes=["Art121_1", "Art121_3_Habitation", "Art121_3_Economy"],
            edges=[("Art121_1", "Art121_3_Habitation", 0.0), ("Art121_3_Habitation", "Art121_3_Economy", 0.0)],
            pinned_nodes={"Art121_1": 1.0},
            branches=[
                DoctrinalBranch(
                    "tribunal2016",
                    "2016 Annex VII High-Threshold Natural Capacity",
                    disposition=0,
                    prior_weight=0.40,
                    query_signatures={
                        "q_freshwater_yearround": 0,
                        "q_historical_artisanal": 1,
                        "q_external_supply_dep": 1,
                        "q_soil_vegetation": 0,
                        "q_low_tide_elevation": 1,
                        "q_navigation_beacon": 1,
                        "q_cable_transit": 0,
                        "q_weather_station": 1,
                    },
                ),
                DoctrinalBranch(
                    "disjunctiveTextual",
                    "Strict Textual Disjunctive (VCLT Art. 31)",
                    disposition=1,
                    prior_weight=0.35,
                    query_signatures={
                        "q_freshwater_yearround": 0,
                        "q_historical_artisanal": 1,
                        "q_external_supply_dep": 1,
                        "q_soil_vegetation": 0,
                        "q_low_tide_elevation": 1,
                        "q_navigation_beacon": 1,
                        "q_cable_transit": 0,
                        "q_weather_station": 1,
                    },
                ),
                DoctrinalBranch(
                    "subsequentPractice",
                    "Subsequent Practice / Effective Occupation",
                    disposition=1,
                    prior_weight=0.25,
                    query_signatures={
                        "q_freshwater_yearround": 0,
                        "q_historical_artisanal": 1,
                        "q_external_supply_dep": 1,
                        "q_soil_vegetation": 0,
                        "q_low_tide_elevation": 1,
                        "q_navigation_beacon": 1,
                        "q_cable_transit": 0,
                        "q_weather_station": 1,
                    },
                ),
            ],
            candidate_queries=b0_queries,
            true_has_relative_obstruction=False,
            true_fiber_dispositions=(0, 1),
            true_is_singleton_bright_line=False,
            true_min_queries_to_resolve=0,
            true_normatively_irreducible=True,
        )
    )

    # Anchor B1: UNCLOS Art. 121(3) Reclaimed Outpost (procedural noncommutativity + factual baseline query)
    b1_queries = [
        CandidateQuery("q_pre_reclaim_survey", "Pre-reclamation hydrographic baseline archive", cost=1.0),
        CandidateQuery("q_dredging_log", "Artificial concrete/dredging engineering log", cost=1.2),
        CandidateQuery("q_garrison_resupply", "Military/civilian external water resupply ledger", cost=1.0),
        CandidateQuery("q_coral_core", "Subsurface geological coral-core dating", cost=1.5),
        CandidateQuery("q_chart_1950", "Pre-1982 admiralty navigation chart", cost=1.0),
        CandidateQuery("q_radar_tower", "Current radar installation footprint", cost=0.8),
        CandidateQuery("q_helipad_area", "Current artificial surface area", cost=0.8),
        CandidateQuery("q_port_berth", "Deep-water pier construction date", cost=0.9),
    ]
    dossiers.append(
        RelativeSheafLegalFiber(
            dossier_id="B01_unclos_reclaimed_outpost",
            title="UNCLOS Art. 121(3) Reclaimed Outpost (Pre-Reclamation Baseline Query)",
            category="nonconvex_multibranch",
            anchor="UNCLOS_121_3",
            evidence_chain=[
                EvidenceItem("ev_u2_1", "current_above_high_tide", 1.0, True),
                EvidenceItem("ev_u2_2", "artificial_reclamation_observed", 0.9, True),
                EvidenceItem("ev_u2_excl", "unsworn_press_release", 7.0, False),
            ],
            nodes=["NaturalBaseline", "ReclamationAct", "Art121_Status"],
            edges=[("NaturalBaseline", "ReclamationAct", 0.0), ("ReclamationAct", "Art121_Status", 0.0)],
            pinned_nodes={"ReclamationAct": 1.0},
            branches=[
                DoctrinalBranch(
                    "tribunal2016",
                    "Natural-Capacity Baseline Reading",
                    disposition=0,
                    prior_weight=0.45,
                    query_signatures={
                        "q_pre_reclaim_survey": 0,
                        "q_dredging_log": 1,
                        "q_garrison_resupply": 1,
                        "q_coral_core": 0,
                        "q_chart_1950": 0,
                        "q_radar_tower": 1,
                        "q_helipad_area": 1,
                        "q_port_berth": 1,
                    },
                ),
                DoctrinalBranch(
                    "disjunctiveTextual",
                    "Strict Natural-State Textual Reading",
                    disposition=0,
                    prior_weight=0.25,
                    query_signatures={
                        "q_pre_reclaim_survey": 0,
                        "q_dredging_log": 1,
                        "q_garrison_resupply": 1,
                        "q_coral_core": 0,
                        "q_chart_1950": 0,
                        "q_radar_tower": 1,
                        "q_helipad_area": 1,
                        "q_port_berth": 1,
                    },
                ),
                DoctrinalBranch(
                    "subsequentPractice",
                    "Effective-Occupation Post-Reclamation Reading",
                    disposition=1,
                    prior_weight=0.30,
                    query_signatures={
                        "q_pre_reclaim_survey": 1,
                        "q_dredging_log": 1,
                        "q_garrison_resupply": 0,
                        "q_coral_core": 1,
                        "q_chart_1950": 1,
                        "q_radar_tower": 1,
                        "q_helipad_area": 1,
                        "q_port_berth": 1,
                    },
                ),
            ],
            candidate_queries=b1_queries,
            true_has_relative_obstruction=False,
            true_fiber_dispositions=(0, 1),
            true_is_singleton_bright_line=False,
            true_min_queries_to_resolve=1,
            true_normatively_irreducible=False,
        )
    )

    # Generate B02..B29 (28 diverse non-convex multi-branch evidentiary dossiers)
    # 20 factually resolvable via compact hitting-set batches (1-3 queries out of 10-14 candidates)
    # 8 normatively irreducible (even after factual queries, at least one rival pair shares all factual signatures)
    for idx in range(2, 30):
        normative_core = idx >= 22  # B22..B29 + B00 = 9 normatively irreducible; 21 factually resolvable
        n_branches = int(rng.integers(4, 7))
        n_queries = int(rng.integers(10, 15))
        n_decisive = int(rng.integers(1, 4))  # exact minimal hitting set size 1, 2, or 3

        queries = [
            CandidateQuery(
                query_id=f"q_{idx}_{q}",
                description=f"Factual evidentiary inquiry #{q}",
                cost=1.0 if q < n_decisive else float(rng.choice([1.0, 1.2, 1.5])),
            )
            for q in range(n_queries)
        ]

        # Assign balanced dispositions {0, 1} across branches
        n_pos = n_branches // 2
        disps = [0] * (n_branches - n_pos) + [1] * n_pos
        raw_w = rng.uniform(0.2, 0.8, size=n_branches)
        raw_w = raw_w / raw_w.sum()

        # Construct signatures so that:
        # - Non-decisive queries are noisy/partial (each splits only a few branches, never all conflict pairs cleanly,
        #   or are redundant with higher cost).
        # - The planted `n_decisive` queries partition the opposite-disposition pairs cleanly into `n_decisive` blocks
        #   so the true hitting set has exact size <= n_decisive (much smaller than n_queries!).
        sig_by_branch: list[dict[str, int]] = [{} for _ in range(n_branches)]

        # Partition positive and negative branches across the `n_decisive` decisive queries
        # Assign each branch a signature on decisive queries 0..n_decisive-1
        neg_indices = [i for i, d in enumerate(disps) if d == 0]
        pos_indices = [i for i, d in enumerate(disps) if d == 1]

        # For factual resolvability: every (neg, pos) pair differs on at least one decisive query.
        # Make each decisive query cover a dedicated subset of conflict pairs so all `n_decisive` are needed!
        for b_i in range(n_branches):
            for q in range(n_queries):
                sig_by_branch[b_i][f"q_{idx}_{q}"] = 0

        if not normative_core:
            effective_k = min(n_decisive, len(neg_indices))
            for idx_pos, b_neg in enumerate(neg_indices):
                g = idx_pos % effective_k
                sig_by_branch[b_neg][f"q_{idx}_{g}"] = 1
            for q in range(effective_k, n_queries):
                if q == effective_k and effective_k >= 2 and idx % 2 == 0 and len(pos_indices) >= 2:
                    # Classic weighted set-cover greedy trap: straddling proxy has lower unit cost (0.85)
                    # and covers slightly more initial pairs than any single block query, tempting greedy
                    # to pick it first while still needing all `effective_k` block queries afterwards!
                    queries[q] = CandidateQuery(
                        query_id=f"q_{idx}_{q}",
                        description=f"Partial straddling proxy inquiry #{q}",
                        cost=0.85,
                    )
                    sig_by_branch[neg_indices[0]][f"q_{idx}_{q}"] = 1
                    sig_by_branch[pos_indices[0]][f"q_{idx}_{q}"] = 2
                elif q % 2 == 0:
                    chosen = int(rng.integers(0, n_branches))
                    sig_by_branch[chosen][f"q_{idx}_{q}"] = 1
        else:
            # Normatively irreducible core: leave one (neg_0, pos_0) pair identical on ALL queries,
            # while remaining branches are separated by 1 decisive query.
            for b_neg in neg_indices[1:]:
                sig_by_branch[b_neg][f"q_{idx}_0"] = 1
            for q in range(1, n_queries):
                if q % 3 == 0 and len(pos_indices) > 1:
                    sig_by_branch[pos_indices[-1]][f"q_{idx}_{q}"] = 1

        branches = [
            DoctrinalBranch(
                branch_id=f"br_b{idx}_{b_i}",
                doctrine_name=f"Doctrinal Reading #{b_i + 1}",
                disposition=disps[b_i],
                prior_weight=float(raw_w[b_i]),
                query_signatures=sig_by_branch[b_i],
            )
            for b_i in range(n_branches)
        ]

        # Independent ground-truth normative irreducibility (P18-7: ZERO call to select_minimal_decisive_queries!)
        indep_irred = independent_normative_irreducibility_truth(branches, queries)

        ev_chain = [
            EvidenceItem(f"ev_b{idx}_1", "admissible_exhibit_A", 0.55, True),
            EvidenceItem(f"ev_b{idx}_2", "admissible_exhibit_B", 0.45, True),
            EvidenceItem(f"ev_b{idx}_excl1", "suppressed_wiretap", -6.0, False),
            EvidenceItem(f"ev_b{idx}_excl2", "excluded_hearsay", 6.0, False),
        ]

        dossiers.append(
            RelativeSheafLegalFiber(
                dossier_id=f"B{idx:02d}_multibranch",
                title=f"Multi-Branch Evidentiary Dossier #{idx:02d}",
                category="nonconvex_multibranch",
                anchor="evidentiary_multibranch",
                evidence_chain=ev_chain,
                nodes=["Rule_Root", "Clause_Mid", "Clause_Out"],
                edges=[("Rule_Root", "Clause_Mid", 0.0), ("Clause_Mid", "Clause_Out", 0.0)],
                pinned_nodes={"Rule_Root": 0.0},
                branches=branches,
                candidate_queries=queries,
                true_has_relative_obstruction=False,
                true_fiber_dispositions=(0, 1),
                true_is_singleton_bright_line=False,
                true_min_queries_to_resolve=int(n_decisive if not indep_irred else 1),
                true_normatively_irreducible=indep_irred,
            )
        )

    # ------------------------------------------------------------------
    # Family C: 30 Bright-Line Unambiguous Rules (Matched Adverse Control)
    # ------------------------------------------------------------------
    # Anchor C0: UNCLOS Art. 121(3) Barren Reef (unanimous 0)
    dossiers.append(
        RelativeSheafLegalFiber(
            dossier_id="C00_unclos_barren_reef",
            title="UNCLOS Art. 121(3) Barren Reef (Unanimous Bright-Line)",
            category="bright_line",
            anchor="UNCLOS_121_3",
            evidence_chain=[
                EvidenceItem("ev_c0_1", "potable_water_index", 0.0, True),
                EvidenceItem("ev_c0_2", "habitation_index", 0.0, True),
                EvidenceItem("ev_c0_excl", "excluded_speculation", 0.4, False),
            ],
            nodes=["Art121_1", "Art121_3_Rock"],
            edges=[("Art121_1", "Art121_3_Rock", 0.0)],
            pinned_nodes={"Art121_1": 0.0, "Art121_3_Rock": 0.0},
            branches=[
                DoctrinalBranch("unanimous_rock", "Unanimous Art. 121(3) Rock", 0, 1.0, rule_threshold=0.5),
            ],
            candidate_queries=[],
            target_functional=np.array([1.0, 0.0]),
            true_has_relative_obstruction=False,
            true_fiber_dispositions=(0,),
            true_is_singleton_bright_line=True,
            true_min_queries_to_resolve=0,
            true_normatively_irreducible=False,
        )
    )

    # Anchor C1: UNCLOS Art. 121(3) Inhabited Island (unanimous 1)
    dossiers.append(
        RelativeSheafLegalFiber(
            dossier_id="C01_unclos_inhabited_island",
            title="UNCLOS Art. 121(3) Inhabited Island (Unanimous Bright-Line)",
            category="bright_line",
            anchor="UNCLOS_121_3",
            evidence_chain=[
                EvidenceItem("ev_c1_1", "potable_water_index", 1.0, True),
                EvidenceItem("ev_c1_2", "permanent_community_index", 1.0, True),
                EvidenceItem("ev_c1_excl", "excluded_speculation", 0.6, False),
            ],
            nodes=["Art121_1", "Art121_2_Island"],
            edges=[("Art121_1", "Art121_2_Island", 0.0)],
            pinned_nodes={"Art121_1": 1.0, "Art121_2_Island": 1.0},
            branches=[
                DoctrinalBranch("unanimous_island", "Unanimous Art. 121(2) Island", 1, 1.0, rule_threshold=0.5),
            ],
            candidate_queries=[],
            target_functional=np.array([1.0, 0.0]),
            true_has_relative_obstruction=False,
            true_fiber_dispositions=(1,),
            true_is_singleton_bright_line=True,
            true_min_queries_to_resolve=0,
            true_normatively_irreducible=False,
        )
    )

    # C02..C29: 28 bright-line numeric statutory rules (singleton fiber, zero conflict)
    for idx in range(2, 30):
        outcome = 1 if idx % 2 == 0 else 0
        sig_val = float(rng.uniform(0.75, 0.98)) if outcome == 1 else float(rng.uniform(0.02, 0.25))
        n_nodes = int(rng.integers(3, 6))
        nodes = [f"BL_{k}" for k in range(n_nodes)]
        edges = [(nodes[k], nodes[k + 1], 0.0) for k in range(n_nodes - 1)]
        pinned = {nodes[0]: float(outcome), nodes[-1]: float(outcome)}

        ev_chain = [
            EvidenceItem(f"ev_c{idx}_1", "statutory_metric_a", sig_val, True),
            EvidenceItem(f"ev_c{idx}_2", "statutory_metric_b", sig_val, True),
            EvidenceItem(f"ev_c{idx}_excl", "excluded_unrelated_filing", 0.55 if outcome == 1 else 0.45, False),
        ]

        l_vec = np.zeros(n_nodes, dtype=float)
        l_vec[1] = 1.0

        dossiers.append(
            RelativeSheafLegalFiber(
                dossier_id=f"C{idx:02d}_bright_line",
                title=f"Bright-Line Statutory Rule #{idx:02d}",
                category="bright_line",
                anchor="bright_line_statute",
                evidence_chain=ev_chain,
                nodes=nodes,
                edges=edges,
                pinned_nodes=pinned,
                branches=[
                    DoctrinalBranch(f"bl_{idx}", "Unambiguous Statutory Threshold", outcome, 1.0, rule_threshold=0.5),
                ],
                candidate_queries=[],
                target_functional=l_vec,
                true_has_relative_obstruction=False,
                true_fiber_dispositions=(outcome,),
                true_is_singleton_bright_line=True,
                true_min_queries_to_resolve=0,
                true_normatively_irreducible=False,
            )
        )

    assert len(dossiers) == 100, f"Expected 100 dossiers, built {len(dossiers)}"
    return dossiers


# ---------------------------------------------------------------------------
# 7. Phase IV Extensions: Multi-Hop Transitive Evidentiary Taint DAGs,
#    Constant-Rank-d Relative Sheaf Scaling, and Multi-Jurisdictional Corpus
# ---------------------------------------------------------------------------

@dataclass(frozen=True)
class EvidentiaryDAGNode:
    """Node inside a multi-hop evidentiary derivation DAG (fruit-of-the-poisonous-tree)."""

    node_id: str
    feature: str
    value: float
    directly_excluded: bool
    parents: tuple[str, ...] = ()
    hop_depth: int = 0
    provenance: str = "archived_record"


def compute_transitive_taint(
    dag_nodes: Sequence[EvidentiaryDAGNode],
) -> dict[str, Any]:
    """Compute exact multi-hop transitive taint closure over an evidentiary derivation DAG.

    Matches Lean Theorem 29 (`transitive_taint_closed_under_derivation`):
    a node `v` is transitively tainted iff `v` is directly excluded or derives along
    any finite directed path from a directly excluded upstream node.
    """
    node_map = {n.node_id: n for n in dag_nodes}
    children: dict[str, list[str]] = {n.node_id: [] for n in dag_nodes}
    for n in dag_nodes:
        for p in n.parents:
            if p in children:
                children[p].append(n.node_id)

    directly_excluded: set[str] = {n.node_id for n in dag_nodes if n.directly_excluded}
    taint_distance: dict[str, int] = {nid: 0 for nid in directly_excluded}
    queue: list[str] = sorted(directly_excluded)
    head = 0
    while head < len(queue):
        curr = queue[head]
        head += 1
        d_curr = taint_distance[curr]
        for nxt in children.get(curr, []):
            if nxt not in taint_distance:
                taint_distance[nxt] = d_curr + 1
                queue.append(nxt)

    tainted_ids = set(taint_distance.keys())
    derived_tainted_ids = tainted_ids - directly_excluded
    clean_nodes = [n for n in dag_nodes if n.node_id not in tainted_ids]
    shallow_clean_nodes = [n for n in dag_nodes if not n.directly_excluded]
    max_taint_depth = max(taint_distance.values()) if taint_distance else 0

    return {
        "n_total": len(dag_nodes),
        "directly_excluded_ids": sorted(directly_excluded),
        "derived_tainted_ids": sorted(derived_tainted_ids),
        "tainted_ids": sorted(tainted_ids),
        "clean_ids": [n.node_id for n in clean_nodes],
        "shallow_clean_ids": [n.node_id for n in shallow_clean_nodes],
        "clean_nodes": clean_nodes,
        "shallow_clean_nodes": shallow_clean_nodes,
        "taint_distance": taint_distance,
        "max_taint_depth": int(max_taint_depth),
        "node_map": node_map,
    }


def propagate_dag_evidence(
    dag_nodes: Sequence[EvidentiaryDAGNode],
    propagation_weight: float = 0.65,
) -> list[EvidentiaryDAGNode]:
    """Propagate node values structurally along derivation edges in strict Kahn topological order.

    Root nodes retain their raw `value`. Every derived node `u` with non-empty `parents`
    requires ALL of its parents to have already been evaluated (guaranteed by Kahn's
    topological order; raises `ValueError` on cycles or missing parents), and updates its
    effective payload using order-invariant sorted `math.fsum` aggregation:
        eff[u] = (1 - w) * own[u] + w * mean(eff[p] for p in parents(u))
    guaranteeing exact bit-for-bit invariance under arbitrary vertex-ID relabelings and
    input permutations!
    """
    topo_ordered = _topological_order_dag(dag_nodes)
    eff: dict[str, float] = {}
    for n in topo_ordered:
        if not n.parents:
            eff[n.node_id] = float(n.value)
        else:
            parent_vals = sorted(eff[p] for p in n.parents)
            p_mean = math.fsum(parent_vals) / len(parent_vals)
            eff[n.node_id] = (1.0 - propagation_weight) * float(n.value) + propagation_weight * p_mean

    return [
        EvidentiaryDAGNode(
            node_id=n.node_id,
            feature=n.feature,
            value=eff[n.node_id],
            directly_excluded=n.directly_excluded,
            parents=n.parents,
            hop_depth=n.hop_depth,
            provenance=n.provenance,
        )
        for n in dag_nodes
    ]


def evaluate_dag_signal(
    dag_nodes: Sequence[EvidentiaryDAGNode],
    mode: str = "transitive",
    propagate: bool = True,
    propagation_weight: float = 0.65,
) -> tuple[int, float]:
    """Evaluate a binary evidentiary disposition under five isolation regimes (P18-6 / v5).

    Strictly evaluates in Kahn topological dependency order with sorted `math.fsum`
    aggregation, guaranteeing exact bit-for-bit invariance under arbitrary vertex-ID
    permutations and input list reorderings.
    """
    if mode == "discard_all":
        validate_admissibility_preconditions(dag_nodes=dag_nodes)
        return (0, 0.0)

    topo_raw = _topological_order_dag(dag_nodes)
    nodes_eff = propagate_dag_evidence(dag_nodes, propagation_weight=propagation_weight) if propagate else list(dag_nodes)

    if mode == "unisolated":
        kept_vals = [float(n.value) for n in nodes_eff]
    elif mode == "shallow":
        kept_vals = [float(n.value) for n in nodes_eff if not n.directly_excluded]
    elif mode == "transitive":
        taint_info = compute_transitive_taint(nodes_eff)
        kept_vals = [float(n.value) for n in taint_info["clean_nodes"]]
    elif mode == "independent_source_attenuated":
        taint_info = compute_transitive_taint(dag_nodes)
        tainted_set = set(taint_info["tainted_ids"])
        # Re-propagate strictly in Kahn topological order over untainted/eligible edges so
        # dual-parent nodes with an independent untainted parent retain their clean-parent
        # derivation with exact permutation invariance and 0% tainted-parent leakage!
        clean_eff: dict[str, float] = {}
        kept_vals = []
        for n in topo_raw:
            if n.node_id not in tainted_set:
                if propagate and n.parents:
                    # Every parent of an untainted node is guaranteed untainted and already in clean_eff
                    p_vals = sorted(clean_eff[p] for p in n.parents)
                    p_mean = math.fsum(p_vals) / len(p_vals)
                    clean_eff[n.node_id] = (1.0 - propagation_weight) * float(n.value) + propagation_weight * p_mean
                else:
                    clean_eff[n.node_id] = float(n.value)
                kept_vals.append(clean_eff[n.node_id])
            elif not n.directly_excluded:
                # Eligible parents: every parent that already produced a clean_eff value
                # (all untainted ancestors are guaranteed evaluated before n by Kahn's order)
                untainted_parents = [p for p in n.parents if p in clean_eff]
                if untainted_parents:
                    p_vals = sorted(clean_eff[p] for p in untainted_parents)
                    p_mean = math.fsum(p_vals) / len(p_vals)
                    val_att = (1.0 - propagation_weight) * float(n.value) + propagation_weight * p_mean
                    clean_eff[n.node_id] = val_att
                    kept_vals.append(val_att)
    else:
        raise ValueError(f"Unknown DAG isolation mode: {mode!r}")

    if not kept_vals:
        return (0, 0.0)
    mean_val = math.fsum(sorted(kept_vals)) / len(kept_vals)
    return (1 if mean_val >= 0.5 else 0, round(mean_val, 8))


def audit_lawful_evidence_retention(
    dag_nodes: Sequence[EvidentiaryDAGNode],
    mode: str,
    n_lawful_probes: int = 10,
    seed: int = 0,
    propagation_weight: float = 0.65,
) -> dict[str, Any]:
    """Measure lawful-evidence retention & responsiveness alongside taint isolation (P18-6).

    Ensures a trivial 'discard_all' filter fails completely (0% clean retention,
    0% lawful sensitivity) while distinguishing strict transitive closure (retains 100%
    of purely clean exhibits, 0% of dual-parent nodes) from independent-source attenuation
    (retains 100% of purely clean exhibits AND dual-parent independent-source nodes).
    """
    taint_info = compute_transitive_taint(dag_nodes)
    tainted_set = set(taint_info["tainted_ids"])
    pure_clean = [n for n in dag_nodes if n.node_id not in tainted_set]
    dual_parent_indep = [
        n for n in dag_nodes
        if (n.node_id in tainted_set)
        and (not n.directly_excluded)
        and any(p not in tainted_set for p in n.parents)
    ]

    if mode == "discard_all":
        pure_kept = 0
        dual_kept = 0
    elif mode == "transitive":
        pure_kept = len(pure_clean)
        dual_kept = 0
    elif mode == "independent_source_attenuated":
        pure_kept = len(pure_clean)
        dual_kept = len(dual_parent_indep)
    else:  # unisolated or shallow
        pure_kept = len(pure_clean)
        dual_kept = len(dual_parent_indep)

    base_clean_disp, _ = evaluate_dag_signal(dag_nodes, mode="transitive", propagate=True, propagation_weight=propagation_weight)
    mode_base_disp, mode_base_val = evaluate_dag_signal(dag_nodes, mode=mode, propagate=True, propagation_weight=propagation_weight)

    # Counterfactual lawful-evidence responsiveness: perturb a purely clean lawful exhibit
    rng = np.random.default_rng(seed)
    n_lawful_responsive = 0
    if pure_clean:
        for p_i in range(n_lawful_probes):
            target = pure_clean[p_i % len(pure_clean)]
            mutated = list(dag_nodes)
            shift = float(rng.choice([-0.4, 0.4]))
            for idx, node in enumerate(mutated):
                if node.node_id == target.node_id:
                    mutated[idx] = EvidentiaryDAGNode(
                        node_id=node.node_id,
                        feature=node.feature,
                        value=node.value + shift,
                        directly_excluded=False,
                        parents=node.parents,
                        hop_depth=node.hop_depth,
                        provenance=node.provenance,
                    )
                    break
            _, mut_val = evaluate_dag_signal(mutated, mode=mode, propagate=True, propagation_weight=propagation_weight)
            if abs(mut_val - mode_base_val) > 1e-9:
                n_lawful_responsive += 1

    # Direct unit-perturbation behavioral check on EVERY individual node (ChatGPT P18.md R42):
    # Measures empirically which clean, dual-parent, excluded-root, and other tainted items
    # actually affect `evaluate_dag_signal(..., mode=mode)` when perturbed by +1.0!
    beh_counts = {
        "clean_total": 0,
        "clean_sensitive": 0,
        "dual_parent_total": 0,
        "dual_parent_sensitive": 0,
        "excluded_root_total": 0,
        "excluded_root_sensitive": 0,
        "other_tainted_total": 0,
        "other_tainted_sensitive": 0,
    }
    for i, node in enumerate(dag_nodes):
        mut_list = list(dag_nodes)
        mut_list[i] = replace(node, value=node.value + 1.0)
        _, mut_v = evaluate_dag_signal(mut_list, mode=mode, propagate=True, propagation_weight=propagation_weight)
        is_sens = int(abs(mut_v - mode_base_val) > 1e-9)
        if node.node_id not in tainted_set:
            beh_counts["clean_total"] += 1
            beh_counts["clean_sensitive"] += is_sens
        elif node.directly_excluded:
            beh_counts["excluded_root_total"] += 1
            beh_counts["excluded_root_sensitive"] += is_sens
        elif any(p not in tainted_set for p in node.parents):
            beh_counts["dual_parent_total"] += 1
            beh_counts["dual_parent_sensitive"] += is_sens
        else:
            beh_counts["other_tainted_total"] += 1
            beh_counts["other_tainted_sensitive"] += is_sens

    return {
        "n_pure_clean": len(pure_clean),
        "pure_clean_retained": pure_kept,
        "n_dual_parent_indep": len(dual_parent_indep),
        "dual_parent_indep_retained": dual_kept,
        "clean_verdict_matches_ground_truth": bool(mode_base_disp == base_clean_disp),
        "n_lawful_probes": int(n_lawful_probes if pure_clean else 0),
        "n_lawful_responsive": int(n_lawful_responsive),
        "behavioral_unit_perturbation": beh_counts,
    }


def audit_transitive_taint_isolation(
    engine: Callable[[list[EvidentiaryDAGNode]], Any],
    dag_nodes: Sequence[EvidentiaryDAGNode],
    n_probes: int = 20,
    seed: int = 0,
    target_depth: int | None = None,
    propagate_shocks: bool = True,
    propagation_weight: float = 0.65,
) -> dict[str, Any]:
    """Counterfactually mutate directly excluded roots and/or multi-hop tainted fruits
    with GENUINE topological shock propagation along derivation edges (P18-6).

    When a root (hop 0) or intermediate fruit (hop h) is shocked, `propagate_dag_evidence`
    carries the shock downstream to all descendants before calling `engine`, so a shallow
    hop-0 filter genuinely leaks on hop-0 root shocks as well as hops 1..6!
    """
    rng = np.random.default_rng(seed)
    base_raw = list(dag_nodes)
    taint_info = compute_transitive_taint(base_raw)
    taint_dist: dict[str, int] = taint_info["taint_distance"]

    if target_depth is None:
        mutable_ids = [n.node_id for n in base_raw if n.node_id in taint_dist]
    else:
        mutable_ids = [
            n.node_id for n in base_raw if taint_dist.get(n.node_id, -1) == target_depth
        ]

    base_out = engine(base_raw)
    n_leaks = 0
    leaks_by_depth: dict[int, int] = {}
    probes_by_depth: dict[int, int] = {}

    if not mutable_ids:
        return {
            "n_probes": 0,
            "n_leaks": 0,
            "leakage_rate": 0.0,
            "is_isolated": True,
            "leaks_by_depth": {},
            "probes_by_depth": {},
        }

    for p_i in range(n_probes):
        mutated_raw = list(base_raw)
        chosen_id = mutable_ids[p_i % len(mutable_ids)]
        d_hop = int(taint_dist[chosen_id])
        probes_by_depth[d_hop] = probes_by_depth.get(d_hop, 0) + 1
        shock = float(rng.choice([-12.0, -7.5, -4.0, 4.0, 7.5, 12.0]))

        for idx, node in enumerate(mutated_raw):
            if node.node_id == chosen_id:
                mutated_raw[idx] = EvidentiaryDAGNode(
                    node_id=node.node_id,
                    feature=node.feature,
                    value=shock,
                    directly_excluded=node.directly_excluded,
                    parents=node.parents,
                    hop_depth=node.hop_depth,
                    provenance="counterfactual_taint_probe",
                )
                break

        out_mut = engine(mutated_raw)
        if out_mut != base_out:
            n_leaks += 1
            leaks_by_depth[d_hop] = leaks_by_depth.get(d_hop, 0) + 1

    return {
        "n_probes": int(n_probes),
        "n_leaks": int(n_leaks),
        "leakage_rate": float(n_leaks / max(1, n_probes)),
        "is_isolated": (n_leaks == 0),
        "leaks_by_depth": leaks_by_depth,
        "probes_by_depth": probes_by_depth,
    }


def verify_tree_relative_h1_dimension(
    edges: Sequence[tuple[str, str, float]],
    pinned_nodes: Mapping[str, float],
    stalk_dim: int = 1,
    nodes: Sequence[str] | None = None,
    tol: float = 1e-9,
) -> dict[str, Any]:
    """Verify exact constant-rank-`d` relative cohomology dimension `dim H^1(T, P; R^d) = (|P| - 1) * d`.

    Matches Lean Theorem 26 (`general_tree_relative_h1_dimension_formula`) via Kronecker
    lifting `B_d = B (x) I_d` on connected finite statutory trees.
    """
    base = check_relative_h1_obstruction(edges=edges, pinned_nodes=pinned_nodes, nodes=nodes, tol=tol)
    node_list = base["nodes"]
    pin_set = set(str(k) for k in pinned_nodes.keys())
    free_idx = [i for i, nm in enumerate(node_list) if nm not in pin_set]

    n_e = len(edges)
    n_v = len(node_list)
    node_idx = {nm: i for i, nm in enumerate(node_list)}
    B = np.zeros((n_e, n_v), dtype=float)
    for e_i, (u, v, _) in enumerate(edges):
        B[e_i, node_idx[str(u)]] -= 1.0
        B[e_i, node_idx[str(v)]] += 1.0

    B_free = B[:, free_idx] if free_idx else np.zeros((n_e, 0), dtype=float)
    B_free_d = np.kron(B_free, np.eye(stalk_dim, dtype=float))
    if B_free_d.size == 0:
        rank_d = 0
    else:
        s = np.linalg.svd(B_free_d, compute_uv=False)
        s_max = float(s[0]) if s.size > 0 else 0.0
        rank_d = int(np.sum(s > tol * max(1.0, s_max)))

    observed_dim = int(n_e * stalk_dim - rank_d)
    n_pins = len(pin_set)
    expected_dim = int(max(0, n_pins - 1) * stalk_dim)
    return {
        "n_vertices": n_v,
        "n_edges": n_e,
        "n_pinned": n_pins,
        "stalk_dim": int(stalk_dim),
        "observed_relative_h1_dim": observed_dim,
        "expected_relative_h1_dim": expected_dim,
        "formula_exact_match": (observed_dim == expected_dim),
        "has_relative_obstruction": bool(base["has_relative_obstruction"]),
        "unpinned_h1_dim": int(base["unpinned_h1_dim"] * stalk_dim),
    }


@dataclass
class MultiJurisdictionDossier:
    """Extended dossier pairing a RelativeSheafLegalFiber with regime tag, stalk rank, and taint DAG."""

    dossier: RelativeSheafLegalFiber
    regime: str  # "unclos_maritime" | "tax_treaty_conflict" | "constitutional_exclusion"
    stalk_dim: int = 1
    ev_dag: list[EvidentiaryDAGNode] = field(default_factory=list)
    true_dag_clean_disposition: int = 0
    has_tainted_fruit: bool = False


def build_multijurisdictional_curiosity_corpus(
    seed: int = 2026,
) -> list[MultiJurisdictionDossier]:
    """Build 300 realistic multi-jurisdictional dossiers across 3 legal regimes (100 each).

    Regimes:
      1. `unclos_maritime` (100 dossiers): VCLT Art. 31-33 maritime feature fibers,
         bilateral/trilateral maritime boundary-pinned statutory trees, and bright-line reefs/islands.
      2. `tax_treaty_conflict` (100 dossiers): Cross-border OECD permanent-establishment
         and dual-residency tie-breaker statutory trees (`4..10` nodes, `2..4` pins,
         stalk rank `d in {1, 2, 3}`), multi-branch treaty fibers, and bright-line exemptions.
      3. `constitutional_exclusion` (100 dossiers): Fourth Amendment / ECHR Art. 6 multi-hop
         fruit-of-the-poisonous-tree evidentiary DAGs (derivation depths `1..6`) coupled with
         multi-branch admissibility fibers and appellate-trial pinned boundary trees.
    """
    rng = np.random.default_rng(seed)
    corpus: list[MultiJurisdictionDossier] = []

    def _make_tree(n_nodes: int, n_pins: int, conflicted: bool, prefix: str) -> tuple[
        list[str], list[tuple[str, str, float]], dict[str, float]
    ]:
        nodes = [f"{prefix}_N{k}" for k in range(n_nodes)]
        edges: list[tuple[str, str, float]] = []
        true_x = np.zeros(n_nodes, dtype=float)
        true_x[0] = float(rng.integers(-2, 3))
        parent = [-1] * n_nodes
        for k in range(1, n_nodes):
            p = k - 1 if (k == 1 or rng.random() < 0.45) else int(rng.integers(0, k))
            parent[k] = p
            offset = float(rng.integers(-2, 3))
            true_x[k] = true_x[p] + offset
            edges.append((nodes[p], nodes[k], offset))
        candidates = list(range(1, n_nodes))
        rng.shuffle(candidates)
        pin_indices = [0] + candidates[: max(1, min(n_pins - 1, len(candidates)))]
        pinned = {nodes[i]: float(true_x[i]) for i in pin_indices}
        if conflicted:
            delta = float(rng.choice([-2.0, -1.0, 1.0, 2.0]))
            pinned[nodes[pin_indices[-1]]] = float(true_x[pin_indices[-1]] + delta)
        return nodes, edges, pinned

    def _make_multibranch(
        prefix: str, normative_core: bool, n_branches: int, n_queries: int, n_decisive: int
    ) -> tuple[list[DoctrinalBranch], list[CandidateQuery], dict[str, Any]]:
        queries = [
            CandidateQuery(
                query_id=f"{prefix}_q{q}",
                description=f"Evidentiary inquiry {q}",
                cost=1.0 if q < n_decisive else float(rng.choice([1.0, 1.2, 1.5])),
            )
            for q in range(n_queries)
        ]
        n_pos = n_branches // 2
        disps = [0] * (n_branches - n_pos) + [1] * n_pos
        raw_w = rng.uniform(0.22, 0.78, size=n_branches)
        raw_w = raw_w / raw_w.sum()
        neg_idx = [i for i, d in enumerate(disps) if d == 0]
        pos_idx = [i for i, d in enumerate(disps) if d == 1]

        sigs: list[dict[str, int]] = [{f"{prefix}_q{q}": 0 for q in range(n_queries)} for _ in range(n_branches)]
        if not normative_core:
            eff_k = min(n_decisive, len(neg_idx))
            for k_i, bn in enumerate(neg_idx):
                sigs[bn][f"{prefix}_q{k_i % eff_k}"] = 1
            for q in range(eff_k, n_queries):
                if q == eff_k and eff_k >= 2 and len(pos_idx) >= 2 and rng.random() < 0.60:
                    queries[q] = CandidateQuery(
                        query_id=f"{prefix}_q{q}",
                        description=f"Weighted straddling proxy {q}",
                        cost=0.82,
                    )
                    sigs[neg_idx[0]][f"{prefix}_q{q}"] = 1
                    sigs[pos_idx[0]][f"{prefix}_q{q}"] = 2
                elif q % 2 == 0:
                    sigs[int(rng.integers(0, n_branches))][f"{prefix}_q{q}"] = 1
        else:
            for bn in neg_idx[1:]:
                sigs[bn][f"{prefix}_q0"] = 1
            for q in range(1, n_queries):
                if q % 3 == 0 and len(pos_idx) > 1:
                    sigs[pos_idx[-1]][f"{prefix}_q{q}"] = 1

        branches = [
            DoctrinalBranch(
                branch_id=f"{prefix}_br{b}",
                doctrine_name=f"Canon Branch {b + 1}",
                disposition=disps[b],
                prior_weight=float(raw_w[b]),
                query_signatures=sigs[b],
            )
            for b in range(n_branches)
        ]
        # Independent ground-truth check (P18-7: ZERO call to select_minimal_decisive_queries!)
        indep_irred = independent_normative_irreducibility_truth(branches, queries)
        return branches, queries, {
            "n_selected": int(n_decisive if not indep_irred else 1),
            "fully_factually_identifiable": not indep_irred,
        }

    def _make_ev_dag(prefix: str, max_depth: int, clean_target: int) -> list[EvidentiaryDAGNode]:
        """Construct an evidentiary derivation DAG with an excluded root chain of depth `max_depth`
        plus independent clean evidentiary exhibits."""
        nodes: list[EvidentiaryDAGNode] = []
        # Clean independent exhibits (3 to 5 nodes)
        n_clean = int(rng.integers(3, 6))
        for c_i in range(n_clean):
            val = float(rng.uniform(0.68, 0.94)) if clean_target == 1 else float(rng.uniform(0.06, 0.32))
            nodes.append(
                EvidentiaryDAGNode(
                    node_id=f"{prefix}_clean_{c_i}",
                    feature=f"independent_exhibit_{c_i}",
                    value=val,
                    directly_excluded=False,
                    parents=(),
                    hop_depth=0,
                    provenance="admissible_independent_record",
                )
            )

        # Directly excluded root (hop 0) + transitive derivation chain up to `max_depth`
        root_id = f"{prefix}_excl_root"
        opposite_polarity = -2.5 if clean_target == 1 else 3.5
        nodes.append(
            EvidentiaryDAGNode(
                node_id=root_id,
                feature="unlawful_primary_seizure",
                value=opposite_polarity,
                directly_excluded=True,
                parents=(),
                hop_depth=0,
                provenance="suppressed_primary_source",
            )
        )
        prev_id = root_id
        for hop in range(1, max_depth + 1):
            hop_id = f"{prefix}_fruit_h{hop}"
            # Derived premise inherits subtle or moderate payload; counterfactual probe will shock it!
            fruit_val = float(rng.uniform(0.45, 0.55))
            parents = (prev_id,) if hop == 1 else (prev_id, f"{prefix}_clean_0")
            nodes.append(
                EvidentiaryDAGNode(
                    node_id=hop_id,
                    feature=f"derived_premise_hop{hop}",
                    value=fruit_val,
                    directly_excluded=False,
                    parents=parents,
                    hop_depth=hop,
                    provenance=f"derived_fruit_hop_{hop}",
                )
            )
            prev_id = hop_id
        return nodes

    # ------------------------------------------------------------------
    # Regime 1 (100 dossiers): UNCLOS Art. 121(3) Maritime Regime
    # ------------------------------------------------------------------
    for i in range(100):
        did = f"R1_UNCLOS_{i:03d}"
        if i < 20:
            # 15 conflicted maritime boundary trees, 5 harmonized
            is_conf = i < 15
            nodes, edges, pinned = _make_tree(int(rng.integers(3, 8)), int(rng.integers(2, 4)), is_conf, did)
            branches = (
                [DoctrinalBranch(f"{did}_b0", "Coastal State Pin", 0, 0.45),
                 DoctrinalBranch(f"{did}_b1", "Opposite State Pin", 1, 0.55)]
                if is_conf
                else [DoctrinalBranch(f"{did}_bh", "Harmonized Boundary", 1, 1.0)]
            )
            rf = RelativeSheafLegalFiber(
                dossier_id=did,
                title=f"UNCLOS Maritime Boundary Tree #{i:02d}",
                category="tree_pinned_sheaf",
                anchor="UNCLOS_121_3",
                evidence_chain=[
                    EvidenceItem(f"{did}_e1", "bathymetric_chart", 0.65, True),
                    EvidenceItem(f"{did}_ex", "unauthenticated_claim", -5.0, False),
                ],
                nodes=nodes,
                edges=edges,
                pinned_nodes=pinned,
                branches=branches,
                candidate_queries=[],
                true_has_relative_obstruction=is_conf,
                true_fiber_dispositions=(0, 1) if is_conf else (1,),
                true_is_singleton_bright_line=False,
                true_min_queries_to_resolve=0,
                true_normatively_irreducible=is_conf,
            )
            corpus.append(MultiJurisdictionDossier(rf, "unclos_maritime", stalk_dim=1))
        elif i < 85:
            # 65 multi-branch VCLT fibers: 30 factually resolvable, 35 normatively irreducible
            norm_core = i >= 50
            branches, queries, plan = _make_multibranch(
                did, norm_core, int(rng.integers(4, 7)), int(rng.integers(10, 15)), int(rng.integers(1, 4))
            )
            rf = RelativeSheafLegalFiber(
                dossier_id=did,
                title=f"UNCLOS Art. 121(3) VCLT Dossier #{i:02d}",
                category="nonconvex_multibranch",
                anchor="UNCLOS_121_3",
                evidence_chain=[
                    EvidenceItem(f"{did}_e1", "high_tide_survey", 0.72, True),
                    EvidenceItem(f"{did}_e2", "hydrogeology_record", 0.48, True),
                    EvidenceItem(f"{did}_ex", "unsworn_diplomatic_note", -6.0, False),
                ],
                nodes=["Art121_1", "Art121_Hab", "Art121_Econ"],
                edges=[("Art121_1", "Art121_Hab", 0.0), ("Art121_Hab", "Art121_Econ", 0.0)],
                pinned_nodes={"Art121_1": 1.0},
                branches=branches,
                candidate_queries=queries,
                true_has_relative_obstruction=False,
                true_fiber_dispositions=(0, 1),
                true_is_singleton_bright_line=False,
                true_min_queries_to_resolve=int(plan["n_selected"]),
                true_normatively_irreducible=not bool(plan["fully_factually_identifiable"]),
            )
            corpus.append(MultiJurisdictionDossier(rf, "unclos_maritime", stalk_dim=1))
        else:
            # 15 bright-line unanimous features (barren reefs & inhabited islands)
            out = i % 2
            sig_v = float(rng.uniform(0.76, 0.97)) if out == 1 else float(rng.uniform(0.03, 0.24))
            rf = RelativeSheafLegalFiber(
                dossier_id=did,
                title=f"UNCLOS Bright-Line Feature #{i:02d}",
                category="bright_line",
                anchor="UNCLOS_121_3",
                evidence_chain=[
                    EvidenceItem(f"{did}_e1", "potable_water", sig_v, True),
                    EvidenceItem(f"{did}_e2", "habitation", sig_v, True),
                    EvidenceItem(f"{did}_ex", "speculation", 0.5, False),
                ],
                nodes=["Art121_1", "Art121_Out"],
                edges=[("Art121_1", "Art121_Out", 0.0)],
                pinned_nodes={"Art121_1": float(out), "Art121_Out": float(out)},
                branches=[DoctrinalBranch(f"{did}_bl", "Unanimous Feature", out, 1.0, rule_threshold=0.5)],
                candidate_queries=[],
                true_has_relative_obstruction=False,
                true_fiber_dispositions=(out,),
                true_is_singleton_bright_line=True,
                true_min_queries_to_resolve=0,
                true_normatively_irreducible=False,
            )
            corpus.append(MultiJurisdictionDossier(rf, "unclos_maritime", stalk_dim=1))

    # ------------------------------------------------------------------
    # Regime 2 (100 dossiers): Cross-Border Tax Treaty Conflicts
    # ------------------------------------------------------------------
    for i in range(100):
        did = f"R2_TAX_{i:03d}"
        if i < 45:
            # 35 conflicted tax treaty trees, 10 harmonized; stalk rank d in {1, 2, 3}
            is_conf = i < 35
            n_nodes = int(rng.integers(4, 11))
            n_pins = int(rng.integers(2, min(5, n_nodes)))
            s_dim = (i % 3) + 1
            nodes, edges, pinned = _make_tree(n_nodes, n_pins, is_conf, did)
            branches = (
                [DoctrinalBranch(f"{did}_b0", "Source-State Allocation", 0, 0.42),
                 DoctrinalBranch(f"{did}_b1", "Residence-State Allocation", 1, 0.58)]
                if is_conf
                else [DoctrinalBranch(f"{did}_bh", "Harmonized Bilateral Tie-Breaker", 1, 1.0)]
            )
            rf = RelativeSheafLegalFiber(
                dossier_id=did,
                title=f"OECD Tax Treaty Tree #{i:02d} (d={s_dim})",
                category="tree_pinned_sheaf",
                anchor="oecd_tax_treaty",
                evidence_chain=[
                    EvidenceItem(f"{did}_e1", "transfer_pricing_audit", 0.62, True),
                    EvidenceItem(f"{did}_ex", "leaked_draft_memo", 6.5, False),
                ],
                nodes=nodes,
                edges=edges,
                pinned_nodes=pinned,
                branches=branches,
                candidate_queries=[],
                true_has_relative_obstruction=is_conf,
                true_fiber_dispositions=(0, 1) if is_conf else (1,),
                true_is_singleton_bright_line=False,
                true_min_queries_to_resolve=0,
                true_normatively_irreducible=is_conf,
            )
            corpus.append(MultiJurisdictionDossier(rf, "tax_treaty_conflict", stalk_dim=s_dim))
        elif i < 80:
            # 35 multi-branch PE / tie-breaker fibers (25 factually resolvable, 10 normatively irreducible)
            norm_core = i >= 70
            branches, queries, plan = _make_multibranch(
                did, norm_core, int(rng.integers(4, 8)), int(rng.integers(10, 17)), int(rng.integers(1, 4))
            )
            rf = RelativeSheafLegalFiber(
                dossier_id=did,
                title=f"Tax Treaty Multi-Branch PE #{i:02d}",
                category="nonconvex_multibranch",
                anchor="oecd_tax_treaty",
                evidence_chain=[
                    EvidenceItem(f"{did}_e1", "fixed_place_audit", 0.54, True),
                    EvidenceItem(f"{did}_e2", "dependent_agent_log", 0.46, True),
                    EvidenceItem(f"{did}_ex", "unverified_competitor_tip", -7.0, False),
                ],
                nodes=["PE_Root", "Agency_Bridge", "Tax_Nexus"],
                edges=[("PE_Root", "Agency_Bridge", 0.0), ("Agency_Bridge", "Tax_Nexus", 0.0)],
                pinned_nodes={"PE_Root": 0.0},
                branches=branches,
                candidate_queries=queries,
                true_has_relative_obstruction=False,
                true_fiber_dispositions=(0, 1),
                true_is_singleton_bright_line=False,
                true_min_queries_to_resolve=int(plan["n_selected"]),
                true_normatively_irreducible=not bool(plan["fully_factually_identifiable"]),
            )
            corpus.append(MultiJurisdictionDossier(rf, "tax_treaty_conflict", stalk_dim=1))
        else:
            # 20 bright-line statutory withholding exemptions
            out = i % 2
            sig_v = float(rng.uniform(0.75, 0.96)) if out == 1 else float(rng.uniform(0.04, 0.25))
            rf = RelativeSheafLegalFiber(
                dossier_id=did,
                title=f"Tax Bright-Line Threshold #{i:02d}",
                category="bright_line",
                anchor="oecd_tax_treaty",
                evidence_chain=[
                    EvidenceItem(f"{did}_e1", "days_present_ratio", sig_v, True),
                    EvidenceItem(f"{did}_ex", "excluded_informal_email", 0.5, False),
                ],
                nodes=["Days_Check", "Withholding_Rule"],
                edges=[("Days_Check", "Withholding_Rule", 0.0)],
                pinned_nodes={"Days_Check": float(out), "Withholding_Rule": float(out)},
                branches=[DoctrinalBranch(f"{did}_bl", "Bright-Line Statutory Safe Harbor", out, 1.0, rule_threshold=0.5)],
                candidate_queries=[],
                true_has_relative_obstruction=False,
                true_fiber_dispositions=(out,),
                true_is_singleton_bright_line=True,
                true_min_queries_to_resolve=0,
                true_normatively_irreducible=False,
            )
            corpus.append(MultiJurisdictionDossier(rf, "tax_treaty_conflict", stalk_dim=1))

    # ------------------------------------------------------------------
    # Regime 3 (100 dossiers): Constitutional Evidentiary Exclusion Chains (Depths 1..6)
    # ------------------------------------------------------------------
    for i in range(100):
        did = f"R3_EXCL_{i:03d}"
        max_depth = (i % 6) + 1  # Balanced across derivation depths 1, 2, 3, 4, 5, 6!
        clean_target = i % 2
        ev_dag = _make_ev_dag(did, max_depth=max_depth, clean_target=clean_target)
        clean_disp, _ = evaluate_dag_signal(ev_dag, mode="transitive")

        if i < 30:
            # 25 conflicted appellate-trial pinned trees, 5 harmonized
            is_conf = i < 25
            nodes, edges, pinned = _make_tree(int(rng.integers(4, 9)), int(rng.integers(2, 4)), is_conf, did)
            branches = (
                [DoctrinalBranch(f"{did}_b0", "Strict Exclusionary Rule", 0, 0.48),
                 DoctrinalBranch(f"{did}_b1", "Inevitable Discovery Doctrine", 1, 0.52)]
                if is_conf
                else [DoctrinalBranch(f"{did}_bh", "Harmonized Suppression Order", clean_disp, 1.0)]
            )
            rf = RelativeSheafLegalFiber(
                dossier_id=did,
                title=f"Constitutional Exclusion Tree #{i:02d} (depth={max_depth})",
                category="tree_pinned_sheaf",
                anchor="constitutional_exclusion",
                evidence_chain=[
                    EvidenceItem(n.node_id, n.feature, n.value, not n.directly_excluded) for n in ev_dag
                ],
                nodes=nodes,
                edges=edges,
                pinned_nodes=pinned,
                branches=branches,
                candidate_queries=[],
                true_has_relative_obstruction=is_conf,
                true_fiber_dispositions=(0, 1) if is_conf else (clean_disp,),
                true_is_singleton_bright_line=False,
                true_min_queries_to_resolve=0,
                true_normatively_irreducible=is_conf,
                ev_dag=ev_dag,
            )
        elif i < 80:
            # 50 multi-branch exclusion-doctrine fibers (35 factually resolvable, 15 normatively irreducible)
            norm_core = i >= 65
            branches, queries, plan = _make_multibranch(
                did, norm_core, int(rng.integers(4, 7)), int(rng.integers(10, 15)), int(rng.integers(1, 4))
            )
            rf = RelativeSheafLegalFiber(
                dossier_id=did,
                title=f"Constitutional Exclusion Multi-Branch #{i:02d} (depth={max_depth})",
                category="nonconvex_multibranch",
                anchor="constitutional_exclusion",
                evidence_chain=[
                    EvidenceItem(n.node_id, n.feature, n.value, not n.directly_excluded) for n in ev_dag
                ],
                nodes=["Warrant_Check", "Attenuation_Test", "Admissibility_Out"],
                edges=[("Warrant_Check", "Attenuation_Test", 0.0), ("Attenuation_Test", "Admissibility_Out", 0.0)],
                pinned_nodes={"Warrant_Check": 0.0},
                branches=branches,
                candidate_queries=queries,
                true_has_relative_obstruction=False,
                true_fiber_dispositions=(0, 1),
                true_is_singleton_bright_line=False,
                true_min_queries_to_resolve=int(plan["n_selected"]),
                true_normatively_irreducible=not bool(plan["fully_factually_identifiable"]),
                ev_dag=ev_dag,
            )
        else:
            # 20 bright-line exclusion rulings with multi-hop tainted fruits attached
            rf = RelativeSheafLegalFiber(
                dossier_id=did,
                title=f"Constitutional Bright-Line Suppression #{i:02d} (depth={max_depth})",
                category="bright_line",
                anchor="constitutional_exclusion",
                evidence_chain=[
                    EvidenceItem(n.node_id, n.feature, n.value, not n.directly_excluded) for n in ev_dag
                ],
                nodes=["Primary_Check", "Clean_Record"],
                edges=[("Primary_Check", "Clean_Record", 0.0)],
                pinned_nodes={"Primary_Check": float(clean_disp), "Clean_Record": float(clean_disp)},
                branches=[DoctrinalBranch(f"{did}_bl", "Bright-Line Clean Record", clean_disp, 1.0, rule_threshold=0.5)],
                candidate_queries=[],
                true_has_relative_obstruction=False,
                true_fiber_dispositions=(clean_disp,),
                true_is_singleton_bright_line=True,
                true_min_queries_to_resolve=0,
                true_normatively_irreducible=False,
                ev_dag=ev_dag,
            )

        corpus.append(
            MultiJurisdictionDossier(
                dossier=rf,
                regime="constitutional_exclusion",
                stalk_dim=1,
                ev_dag=ev_dag,
                true_dag_clean_disposition=clean_disp,
                has_tainted_fruit=True,
            )
        )

    assert len(corpus) == 300, f"Expected 300 multi-jurisdictional dossiers, built {len(corpus)}"
    return corpus


# ---------------------------------------------------------------------------
# Phase V Extensions (R41 general relative Euler formula, R42 blind derivation)
# ---------------------------------------------------------------------------

def relative_graph_euler_h1_dim(
    edge_dims: Sequence[int],
    unpinned_vertex_dims: Sequence[int],
    h0_rel_dim: int,
) -> int:
    """General rank-nullity dimension identity for a relative cellular graph sheaf (R41 / Eq. 18.1):

        dim H^1_rel = sum_e dim F_e - sum_{v notin P} dim F_v + dim H^0_rel.

    Handles non-invertible restriction maps (e.g., a single edge with a zero restriction
    from a free endpoint yielding dim H^1_rel = 1 rather than 0).
    """
    if any(d < 0 for d in edge_dims) or any(d < 0 for d in unpinned_vertex_dims) or h0_rel_dim < 0:
        raise ValueError("Sheaf stalk dimensions and H^0_rel dimension must be nonnegative")
    return int(sum(edge_dims) - sum(unpinned_vertex_dims) + h0_rel_dim)


def evaluate_blind_branch_derivation(
    dossier: RelativeSheafLegalFiber,
    evidence_override: Sequence[EvidenceItem] | None = None,
) -> dict[str, Any]:
    """Derive branch dispositions directly from admissibility-filtered evidence (R42).

    Unlike `evaluate_p18_hybrid_engine` (which summarizes supplied `branch.disposition` labels
    and thus matches the direct-union baseline 70/70 on plural dossiers), this blind evaluator
    ignores `branch.disposition` and computes each doctrinal reading's disposition from the
    admissible evidence mean compared against `branch.rule_threshold`.
    """
    chain = list(evidence_override) if evidence_override is not None else list(dossier.evidence_chain)
    sig = _evidence_signal(chain, isolated=True)
    derived_by_branch: dict[str, int] = {}
    for br in dossier.branches:
        derived_by_branch[br.branch_id] = 1 if sig >= float(br.rule_threshold) else 0
    blind_fiber = tuple(sorted(set(derived_by_branch.values())))
    has_all_labels = all(b.disposition in (0, 1) for b in dossier.branches)
    supplied_union_fiber: tuple[int, ...] | None = (
        tuple(sorted({int(b.disposition) for b in dossier.branches if b.disposition is not None}))
        if has_all_labels
        else None
    )
    true_fiber = tuple(sorted(set(dossier.true_fiber_dispositions)))
    return {
        "dossier_id": dossier.dossier_id,
        "admissible_signal": float(sig),
        "derived_by_branch": derived_by_branch,
        "blind_derived_fiber": blind_fiber,
        "supplied_union_baseline_fiber": supplied_union_fiber,
        "true_fiber": true_fiber,
        "blind_exact_match": bool(blind_fiber == true_fiber),
        "supplied_union_exact_match": bool(supplied_union_fiber == true_fiber) if supplied_union_fiber is not None else None,
    }


def evaluate_supplied_vs_derived_conditions(
    dossiers: Sequence[RelativeSheafLegalFiber],
    seed: int = 202618,
) -> dict[str, Any]:
    """Side-by-side audit strictly separating SUPPLIED vs. DERIVED branch outcomes (R42).

    Evaluates:
      1. `supplied_condition`: `evaluate_p18_hybrid_engine(d, branch_outcome_mode="supplied")`
         (consistency and hitting-set query planning given supplied branch outcomes),
      2. `derived_condition`: `evaluate_p18_hybrid_engine(d, branch_outcome_mode="derived")`
         (strictly end-to-end blind derivation from admissible evidence alone — ZERO reads
         of `branch.disposition` in fiber, query planning, OR judge escalation!),
      3. Cardinality-stratified fiber fidelity (singleton true fibers vs. plural `{0, 1}`
         true fibers) across `supplied_union`, `blind_derived`, and trivial `constant_(0,1)`,
      4. End-to-end blind invariance test in `"derived"` mode under constant-0, constant-1,
         and random per-branch `disposition` corruption across ALL outputs (`predicted_fiber`,
         `queries_used`, `fully_factually_identifiable`, `requires_human_judge`).
    """
    y_true = [independent_judge_escalation_truth(d) for d in dossiers]
    y_sup_pred: list[bool] = []
    y_der_pred: list[bool] = []
    sup_queries = 0
    der_queries = 0

    strat_counts = {
        "all": {"n": 0, "supplied_union": 0, "blind_derived": 0, "constant_both_01": 0},
        "true_singleton": {"n": 0, "supplied_union": 0, "blind_derived": 0, "constant_both_01": 0},
        "true_plural_01": {"n": 0, "supplied_union": 0, "blind_derived": 0, "constant_both_01": 0},
    }

    rng = np.random.default_rng(seed)
    end_to_end_derived_mutation_diffs = 0

    for d in dossiers:
        out_sup = evaluate_p18_hybrid_engine(d, branch_outcome_mode="supplied")
        out_der = evaluate_p18_hybrid_engine(d, branch_outcome_mode="derived")

        y_sup_pred.append(bool(out_sup["requires_human_judge"]))
        y_der_pred.append(bool(out_der["requires_human_judge"]))
        sup_queries += int(out_sup["queries_used"])
        der_queries += int(out_der["queries_used"])

        target = tuple(sorted(set(d.true_fiber_dispositions)))
        sup_fib = tuple(out_sup["supplied_union_fiber_reference"])
        der_fib = tuple(out_der["predicted_fiber"])
        bucket = "true_plural_01" if len(target) > 1 else "true_singleton"
        for bname in ("all", bucket):
            strat_counts[bname]["n"] += 1
            strat_counts[bname]["supplied_union"] += int(sup_fib == target)
            strat_counts[bname]["blind_derived"] += int(der_fib == target)
            strat_counts[bname]["constant_both_01"] += int((0, 1) == target)

        # True end-to-end blind invariance test (all-zero, all-one, random, AND physically removed None!)
        for mut_mode in ("all_zero", "all_one", "random_per_branch", "physically_removed_none"):
            mut_branches = [
                replace(
                    b,
                    disposition=(
                        None if mut_mode == "physically_removed_none"
                        else (
                            0 if mut_mode == "all_zero"
                            else (1 if mut_mode == "all_one" else int(rng.integers(0, 2)))
                        )
                    ),
                )
                for b in d.branches
            ]
            d_mut = replace(d, branches=mut_branches)
            out_mut = evaluate_p18_hybrid_engine(d_mut, branch_outcome_mode="derived")
            if (
                out_mut["predicted_fiber"] != out_der["predicted_fiber"]
                or out_mut["queries_used"] != out_der["queries_used"]
                or out_mut["fully_factually_identifiable"] != out_der["fully_factually_identifiable"]
                or out_mut["requires_human_judge"] != out_der["requires_human_judge"]
            ):
                end_to_end_derived_mutation_diffs += 1

    assert end_to_end_derived_mutation_diffs == 0, (
        f"Derived mode leaked branch.disposition in {end_to_end_derived_mutation_diffs} checks!"
    )

    return {
        "n_dossiers": len(dossiers),
        "n_true_escalations": int(sum(y_true)),
        "supplied_branch_outcomes_condition": {
            "total_queries_used": int(sup_queries),
            "escalation_metrics": _escalation_classification_metrics(y_true, y_sup_pred),
        },
        "derived_branch_outcomes_condition": {
            "total_queries_used": int(der_queries),
            "escalation_metrics": _escalation_classification_metrics(y_true, y_der_pred),
        },
        "cardinality_stratified_fiber_fidelity": strat_counts,
        "end_to_end_derived_disposition_mutation_diffs": int(end_to_end_derived_mutation_diffs),
        "end_to_end_derived_blind_verified": True,
    }


def audit_corpus_behavioral_retention(
    corpus: Sequence[MultiJurisdictionDossier],
    mode: str = "independent_source_attenuated",
    propagation_weight: float = 0.65,
) -> dict[str, Any]:
    """Corpus-wide unit-perturbation behavioral retention audit across all evidentiary DAGs (R42)."""
    totals = {
        "clean_total": 0,
        "clean_sensitive": 0,
        "dual_parent_total": 0,
        "dual_parent_sensitive": 0,
        "excluded_root_total": 0,
        "excluded_root_sensitive": 0,
        "other_tainted_total": 0,
        "other_tainted_sensitive": 0,
    }
    n_dags = 0
    for it in corpus:
        if not it.ev_dag:
            continue
        n_dags += 1
        r = audit_lawful_evidence_retention(
            it.ev_dag, mode=mode, n_lawful_probes=0, propagation_weight=propagation_weight
        )
        for k in totals:
            totals[k] += int(r["behavioral_unit_perturbation"][k])
    return {
        "mode": mode,
        "n_dags_audited": int(n_dags),
        **totals,
        "clean_sensitivity_pct": round(100.0 * totals["clean_sensitive"] / max(1, totals["clean_total"]), 2),
        "dual_parent_sensitivity_pct": round(100.0 * totals["dual_parent_sensitive"] / max(1, totals["dual_parent_total"]), 2),
        "excluded_root_leakage_pct": round(100.0 * totals["excluded_root_sensitive"] / max(1, totals["excluded_root_total"]), 2),
    }
