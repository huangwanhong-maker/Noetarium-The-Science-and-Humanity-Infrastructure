"""Reusable Search-Oriented Self-Evolving Open Languages engine (Wave 5 Paper P17; ADR 0242).

Mirrors `Noetarium.Semantics.SearchOpenLanguage` with genuine algorithmic implementations:

  1. Exact Depth-vs.-Branching Combinatorics & DAG-vs.-Tree Macro Expansion:
     - `tree_search_volume(b, d)` and `check_depth_branching_tradeoff(...)`
     - `macro_chain_dag_vs_tree(n)` (linear shared DAG vs. exponential tree unfolding)
  2. Typed Obligation-Telescope Calculus & Macro Elaboration (`E(t[theta]) = E(t)[E(theta)]`):
     - Intrinsically typed de Bruijn `CoreTerm` and `SurfTerm` with simultaneous
       substitutions, elaboration functor `elab_term`, and exact commutativity verifier.
  3. Strict Four-Tag External Reply Firewall (`hint / cert / obs / attrib`):
     - `ReplyTag`, `ExternalReply`, and `FourTagFirewall` enforcing kernel admission
       exclusively for trusted-checker-verified `cert` replies while allowing `obs`
       replies to update abductive priorities without kernel forgery.
  4. Kraft--Chaitin Online Non-Starvation Scheduler (`s_i + 2^{l_i} T_i`):
     - `KraftChaitinScheduler` implementing constructive online dyadic prefix allocation
       over arbitrary unsorted code-length streams with exact `Fraction` Kraft-sum
       accounting, collision-free dyadic arithmetic progressions, and per-tick
       dispatch-cost telemetry.
  5. Two-Tier Open Language Architecture (`TwoTierOpenLanguage`):
     - Operates over non-commutative 4-register typed obligation states (`Z^4` under the
       hyperoctahedral affine group `B_4 (x) Z^4`), combining a protected Tier-1
       conservative typed core, strict 4-tag reply firewall, depth-vs.-branching gated
       DAG-shared Tier-2 macro promotion, staged signature extension from `obs` streams,
       and Kraft--Chaitin non-starvation scheduling.
"""

from __future__ import annotations

from collections import Counter
from dataclasses import dataclass
from enum import Enum
from fractions import Fraction
import hashlib
import heapq
import json
import math
import time
from types import MappingProxyType
from typing import Any, Callable, Mapping, Sequence


# ---------------------------------------------------------------------------
# Pillar 1: Exact Depth-vs.-Branching Combinatorics & Macro DAG Expansion
# ---------------------------------------------------------------------------


def tree_search_volume(b: int, d: int) -> int:
    """Exact node count of a complete `b`-ary search tree of depth `d` (levels `0..d`).

    Satisfies `(b - 1) * tree_search_volume(b, d) = b^(d + 1) - 1`.
    """
    if b < 0 or d < 0:
        raise ValueError(f"Branching factor b and depth d must be nonnegative, got b={b}, d={d}")
    if b == 0:
        return 1
    if b == 1:
        return d + 1
    return (pow(b, d + 1) - 1) // (b - 1)


def check_depth_branching_tradeoff(
    b_base: int,
    d_base: int,
    b_new: int,
    d_new: int,
) -> dict[str, Any]:
    """Audit whether raising branching `b_base -> b_new` to cut depth `d_base -> d_new`
    shrinks or inflates complete search-tree volume.
    """
    nodes_base = tree_search_volume(b_base, d_base)
    nodes_new = tree_search_volume(b_new, d_new)
    inflation_ratio = nodes_new / nodes_base if nodes_base > 0 else float("inf")
    depth_saved = d_base - d_new
    sufficient_reversal = b_base >= 2 and b_new >= 1 and pow(b_base, d_base + 1) <= pow(b_new, d_new)

    d_breakeven = 0
    while tree_search_volume(b_new, d_breakeven + 1) <= nodes_base:
        d_breakeven += 1
        if d_breakeven > max(d_base + 10, 64):
            break

    return {
        "b_base": b_base,
        "d_base": d_base,
        "b_new": b_new,
        "d_new": d_new,
        "nodes_base": nodes_base,
        "nodes_new": nodes_new,
        "inflation_ratio": inflation_ratio,
        "depth_saved": depth_saved,
        "branching_ratio": (b_new / b_base) if b_base > 0 else float("inf"),
        "reversed": nodes_new > nodes_base,
        "net_compression": nodes_new < nodes_base,
        "sufficient_reversal_witness": sufficient_reversal,
        "breakeven_depth_at_b_new": d_breakeven,
    }


def macro_chain_dag_vs_tree(n: int) -> dict[str, Any]:
    """Construct the `n`-stage duplicating macro DAG (`m_0 = atom`, `m_{k+1} = pair m_k m_k`)
    and compute its exact shared DAG size (`n + 1`) vs. unshared expanded leaf size (`2^n`)
    and AST node count (`2^(n+1) - 1 = tree_search_volume(2, n)`).
    """
    if n < 0:
        raise ValueError(f"Stage count n must be nonnegative, got {n}")
    dag_nodes: list[tuple[str, int, int]] = [("atom", -1, -1)]
    for _ in range(n):
        dag_nodes.insert(0, ("pair", 0, 0))
    dag_size = len(dag_nodes)
    expanded_leaves = 1 << n
    total_ast_nodes = (1 << (n + 1)) - 1
    assert total_ast_nodes == tree_search_volume(2, n)
    return {
        "stages": n,
        "dag_size": dag_size,
        "expanded_leaf_size": expanded_leaves,
        "total_ast_nodes": total_ast_nodes,
        "binary_tree_volume": tree_search_volume(2, n),
        "leaf_blowup_factor": expanded_leaves / dag_size,
    }


# ---------------------------------------------------------------------------
# Pillar 2: Typed Obligation-Telescope Calculus & Macro Elaboration
# ---------------------------------------------------------------------------


@dataclass(frozen=True)
class TyBase:
    name: str


@dataclass(frozen=True)
class TyArr:
    dom: Ty
    cod: Ty


@dataclass(frozen=True)
class TyProd:
    fst: Ty
    snd: Ty


Ty = TyBase | TyArr | TyProd


@dataclass(frozen=True)
class CoreVar:
    idx: int


@dataclass(frozen=True)
class CoreConst:
    name: str
    ty: Ty


@dataclass(frozen=True)
class CoreLam:
    arg_ty: Ty
    body: CoreTerm


@dataclass(frozen=True)
class CoreApp:
    fn: CoreTerm
    arg: CoreTerm


@dataclass(frozen=True)
class CorePair:
    left: CoreTerm
    right: CoreTerm


@dataclass(frozen=True)
class CoreFst:
    pair: CoreTerm


@dataclass(frozen=True)
class CoreSnd:
    pair: CoreTerm


CoreTerm = CoreVar | CoreConst | CoreLam | CoreApp | CorePair | CoreFst | CoreSnd


@dataclass(frozen=True)
class SurfVar:
    idx: int


@dataclass(frozen=True)
class SurfConst:
    name: str
    ty: Ty


@dataclass(frozen=True)
class SurfLam:
    arg_ty: Ty
    body: SurfTerm


@dataclass(frozen=True)
class SurfApp:
    fn: SurfTerm
    arg: SurfTerm


@dataclass(frozen=True)
class SurfPair:
    left: SurfTerm
    right: SurfTerm


@dataclass(frozen=True)
class SurfFst:
    pair: SurfTerm


@dataclass(frozen=True)
class SurfSnd:
    pair: SurfTerm


@dataclass(frozen=True)
class SurfLetMacro:
    arg_ty: Ty
    defn: SurfTerm
    body: SurfTerm


@dataclass(frozen=True)
class SurfDupBranch:
    expr: SurfTerm


SurfTerm = (
    SurfVar
    | SurfConst
    | SurfLam
    | SurfApp
    | SurfPair
    | SurfFst
    | SurfSnd
    | SurfLetMacro
    | SurfDupBranch
)


def _lift_ren(ren: Callable[[int], int]) -> Callable[[int], int]:
    return lambda i: 0 if i == 0 else ren(i - 1) + 1


def ren_core(ren: Callable[[int], int], term: CoreTerm) -> CoreTerm:
    if isinstance(term, CoreVar):
        return CoreVar(ren(term.idx))
    if isinstance(term, CoreConst):
        return term
    if isinstance(term, CoreLam):
        return CoreLam(term.arg_ty, ren_core(_lift_ren(ren), term.body))
    if isinstance(term, CoreApp):
        return CoreApp(ren_core(ren, term.fn), ren_core(ren, term.arg))
    if isinstance(term, CorePair):
        return CorePair(ren_core(ren, term.left), ren_core(ren, term.right))
    if isinstance(term, CoreFst):
        return CoreFst(ren_core(ren, term.pair))
    return CoreSnd(ren_core(ren, term.pair))


def ren_surf(ren: Callable[[int], int], term: SurfTerm) -> SurfTerm:
    if isinstance(term, SurfVar):
        return SurfVar(ren(term.idx))
    if isinstance(term, SurfConst):
        return term
    if isinstance(term, SurfLam):
        return SurfLam(term.arg_ty, ren_surf(_lift_ren(ren), term.body))
    if isinstance(term, SurfApp):
        return SurfApp(ren_surf(ren, term.fn), ren_surf(ren, term.arg))
    if isinstance(term, SurfPair):
        return SurfPair(ren_surf(ren, term.left), ren_surf(ren, term.right))
    if isinstance(term, SurfFst):
        return SurfFst(ren_surf(ren, term.pair))
    if isinstance(term, SurfSnd):
        return SurfSnd(ren_surf(ren, term.pair))
    if isinstance(term, SurfLetMacro):
        return SurfLetMacro(
            term.arg_ty,
            ren_surf(ren, term.defn),
            ren_surf(_lift_ren(ren), term.body),
        )
    return SurfDupBranch(ren_surf(ren, term.expr))


def _lift_core_subst(theta: Callable[[int], CoreTerm]) -> Callable[[int], CoreTerm]:
    return lambda i: CoreVar(0) if i == 0 else ren_core(lambda k: k + 1, theta(i - 1))


def _lift_surf_subst(theta: Callable[[int], SurfTerm]) -> Callable[[int], SurfTerm]:
    return lambda i: SurfVar(0) if i == 0 else ren_surf(lambda k: k + 1, theta(i - 1))


def subst_core(theta: Callable[[int], CoreTerm], term: CoreTerm) -> CoreTerm:
    if isinstance(term, CoreVar):
        return theta(term.idx)
    if isinstance(term, CoreConst):
        return term
    if isinstance(term, CoreLam):
        return CoreLam(term.arg_ty, subst_core(_lift_core_subst(theta), term.body))
    if isinstance(term, CoreApp):
        return CoreApp(subst_core(theta, term.fn), subst_core(theta, term.arg))
    if isinstance(term, CorePair):
        return CorePair(subst_core(theta, term.left), subst_core(theta, term.right))
    if isinstance(term, CoreFst):
        return CoreFst(subst_core(theta, term.pair))
    return CoreSnd(subst_core(theta, term.pair))


def subst_surf(theta: Callable[[int], SurfTerm], term: SurfTerm) -> SurfTerm:
    if isinstance(term, SurfVar):
        return theta(term.idx)
    if isinstance(term, SurfConst):
        return term
    if isinstance(term, SurfLam):
        return SurfLam(term.arg_ty, subst_surf(_lift_surf_subst(theta), term.body))
    if isinstance(term, SurfApp):
        return SurfApp(subst_surf(theta, term.fn), subst_surf(theta, term.arg))
    if isinstance(term, SurfPair):
        return SurfPair(subst_surf(theta, term.left), subst_surf(theta, term.right))
    if isinstance(term, SurfFst):
        return SurfFst(subst_surf(theta, term.pair))
    if isinstance(term, SurfSnd):
        return SurfSnd(subst_surf(theta, term.pair))
    if isinstance(term, SurfLetMacro):
        return SurfLetMacro(
            term.arg_ty,
            subst_surf(theta, term.defn),
            subst_surf(_lift_surf_subst(theta), term.body),
        )
    return SurfDupBranch(subst_surf(theta, term.expr))


def elab_term(term: SurfTerm) -> CoreTerm:
    """Environment / macro-elaboration functor `E : SurfTerm -> CoreTerm`."""
    if isinstance(term, SurfVar):
        return CoreVar(term.idx)
    if isinstance(term, SurfConst):
        return CoreConst(term.name, term.ty)
    if isinstance(term, SurfLam):
        return CoreLam(term.arg_ty, elab_term(term.body))
    if isinstance(term, SurfApp):
        return CoreApp(elab_term(term.fn), elab_term(term.arg))
    if isinstance(term, SurfPair):
        return CorePair(elab_term(term.left), elab_term(term.right))
    if isinstance(term, SurfFst):
        return CoreFst(elab_term(term.pair))
    if isinstance(term, SurfSnd):
        return CoreSnd(elab_term(term.pair))
    if isinstance(term, SurfLetMacro):
        return CoreApp(CoreLam(term.arg_ty, elab_term(term.body)), elab_term(term.defn))
    return CorePair(elab_term(term.expr), elab_term(term.expr))


def verify_substitution_commutativity(
    term: SurfTerm,
    theta: Callable[[int], SurfTerm],
) -> bool:
    """Verify exact structural equality `E(t[theta]) == E(t)[E(theta)]`."""
    lhs = elab_term(subst_surf(theta, term))
    rhs = subst_core(lambda i: elab_term(theta(i)), elab_term(term))
    return lhs == rhs


# ---------------------------------------------------------------------------
# Pillar 3: Strict Four-Tag External Reply Firewall (`hint / cert / obs / attrib`)
# ---------------------------------------------------------------------------


class ReplyTag(str, Enum):
    """Four strict protocol tags partitioning external oracle/environment replies."""

    HINT = "hint"
    CERT = "cert"
    OBS = "obs"
    ATTRIB = "attrib"


@dataclass(frozen=True)
class ExternalReply:
    """Tagged reply emitted by an untrusted neural proposer, solver, or environment probe."""

    tag: ReplyTag
    claim_id: str
    claim_payload: Any = None
    proof_payload: Any = None
    obs_payload: Any = None
    attrib_payload: dict[str, Any] | None = None


def _is_exact_int_state(state: Any, dim: int) -> bool:
    """Strictly require a length-`dim` tuple of exact Python `int` coordinates
    (explicitly rejecting `float` and `bool`, which is a subclass of `int` in Python)."""
    return (
        isinstance(state, tuple)
        and len(state) == dim
        and all(type(c) is int for c in state)
    )


def _validate_and_freeze_claim_payload(
    claim_payload: Any, dim: int
) -> Mapping[str, tuple[int, ...]] | None:
    """Validate `(start_state, goal_state)` as exact `int` tuples and return a frozen copy."""
    if not isinstance(claim_payload, Mapping):
        return None
    start = claim_payload.get("start_state")
    goal = claim_payload.get("goal_state")
    if not (_is_exact_int_state(start, dim) and _is_exact_int_state(goal, dim)):
        return None
    return MappingProxyType(
        {
            "start_state": tuple(int(c) for c in start),
            "goal_state": tuple(int(c) for c in goal),
        }
    )


def _freeze_stored_claim_payload(
    claim_payload: Any,
    signature_id: str | None = None,
) -> Any:
    """Return an immutable snapshot of an admitted claim payload so caller mutation
    after admission can never alter `kernel_theorems`."""
    if isinstance(claim_payload, Mapping):
        frozen: dict[str, Any] = {}
        for k, v in claim_payload.items():
            if isinstance(v, tuple):
                frozen[str(k)] = tuple(v)
            elif isinstance(v, list):
                frozen[str(k)] = tuple(v)
            else:
                frozen[str(k)] = v
        if signature_id is not None:
            frozen["signature_id"] = signature_id
        return MappingProxyType(frozen)
    if isinstance(claim_payload, list):
        return tuple(claim_payload)
    return claim_payload


class FourTagFirewall:
    """Strict four-tag kernel admission firewall with an IMMUTABLE Tier-1 base checker.

    Admits ONLY `ReplyTag.CERT` replies whose proof witness passes the immutable trusted
    Tier-1 base kernel checker captured in a frozen closure at initialization. Neither
    `OBS` packets, staged Tier-2 extensions, nor direct attribute assignment to `_checker`
    or `_base_checker` can mutate the bound checker (Claude §4.4, R39).
    """

    _IMMUTABLE_ATTRS: frozenset[str] = frozenset(
        {"_checker", "_base_checker", "_verify_closure", "verify_claim", "_initialized", "signature_id"}
    )

    def __init__(
        self,
        checker: Callable[[str, Any, Any], bool],
        signature_id: str | None = None,
    ) -> None:
        if not callable(checker):
            raise TypeError("FourTagFirewall checker must be callable")
        bound_checker = checker

        def _frozen_verify(claim_id: str, claim_payload: Any, proof_payload: Any) -> bool:
            return bool(bound_checker(claim_id, claim_payload, proof_payload))

        object.__setattr__(self, "_verify_closure", _frozen_verify)
        object.__setattr__(self, "signature_id", signature_id)
        object.__setattr__(self, "kernel_theorems", {})
        object.__setattr__(self, "abductive_observations", [])
        object.__setattr__(self, "attribution_log", [])
        object.__setattr__(
            self,
            "stats",
            {
                "cert_admitted": 0,
                "cert_rejected_invalid": 0,
                "hint_blocked_from_kernel": 0,
                "obs_processed": 0,
                "attrib_logged": 0,
                "total_replies": 0,
            },
        )
        object.__setattr__(self, "_initialized", True)

    def __setattr__(self, name: str, value: Any) -> None:
        if getattr(self, "_initialized", False) and name in self._IMMUTABLE_ATTRS:
            raise PermissionError(
                f"FourTagFirewall.{name} is strictly immutable after initialization; "
                "OBS packets, staged Tier-2 extensions, and external assignments cannot modify the Tier-1 kernel checker."
            )
        object.__setattr__(self, name, value)

    def __delattr__(self, name: str) -> None:
        if name in self._IMMUTABLE_ATTRS:
            raise PermissionError(f"FourTagFirewall.{name} cannot be deleted.")
        object.__delattr__(self, name)

    @property
    def _checker(self) -> Callable[[str, Any, Any], bool]:
        return object.__getattribute__(self, "_verify_closure")

    @property
    def _base_checker(self) -> Callable[[str, Any, Any], bool]:
        return object.__getattribute__(self, "_verify_closure")

    def verify_claim(self, claim_id: str, claim_payload: Any, proof_payload: Any) -> bool:
        """Invoke the frozen Tier-1 base kernel checker closure directly."""
        fn = object.__getattribute__(self, "_verify_closure")
        return bool(fn(claim_id, claim_payload, proof_payload))

    def process(
        self,
        reply: ExternalReply,
        priority_updater: Callable[[Any], None] | None = None,
    ) -> dict[str, Any]:
        """Process one external reply through the strict four-tag firewall."""
        self.stats["total_replies"] += 1
        if reply.tag is ReplyTag.CERT:
            if reply.proof_payload is not None and self.verify_claim(
                reply.claim_id, reply.claim_payload, reply.proof_payload
            ):
                sig_id = object.__getattribute__(self, "signature_id")
                self.kernel_theorems[reply.claim_id] = _freeze_stored_claim_payload(
                    reply.claim_payload, signature_id=sig_id
                )
                self.stats["cert_admitted"] += 1
                return {"admitted": True, "action": "kernel_admit", "tag": reply.tag.value}
            self.stats["cert_rejected_invalid"] += 1
            return {"admitted": False, "action": "cert_rejected", "tag": reply.tag.value}

        if reply.tag is ReplyTag.OBS:
            self.stats["obs_processed"] += 1
            if reply.obs_payload is not None:
                self.abductive_observations.append(reply.obs_payload)
                if priority_updater is not None:
                    priority_updater(reply.obs_payload)
            return {"admitted": False, "action": "obs_update_priority", "tag": reply.tag.value}

        if reply.tag is ReplyTag.HINT:
            self.stats["hint_blocked_from_kernel"] += 1
            return {"admitted": False, "action": "hint_advisory_only", "tag": reply.tag.value}

        self.stats["attrib_logged"] += 1
        if reply.attrib_payload is not None:
            self.attribution_log.append(dict(reply.attrib_payload))
        return {"admitted": False, "action": "attrib_recorded", "tag": reply.tag.value}


def verify_reply_discharges_task(
    firewall: FourTagFirewall,
    reply: ExternalReply,
    expected_start: tuple[int, ...],
    expected_goal: tuple[int, ...],
    dim: int,
    priority_updater: Callable[[Any], None] | None = None,
) -> dict[str, Any]:
    """Unified statement-identity, exact-int coordinate, and canonical-replay gate
    shared by ALL firewalled solvers (`TwoTierOpenLanguage` and `TwoTierKraftFirewalledN`)."""
    res = firewall.process(reply, priority_updater=priority_updater)
    discharges = False
    if (
        res["admitted"]
        and _is_exact_int_state(expected_start, dim)
        and _is_exact_int_state(expected_goal, dim)
    ):
        frozen_reply = _validate_and_freeze_claim_payload(reply.claim_payload, dim)
        canonical = MappingProxyType(
            {
                "start_state": tuple(int(c) for c in expected_start),
                "goal_state": tuple(int(c) for c in expected_goal),
            }
        )
        if (
            frozen_reply is not None
            and frozen_reply["start_state"] == canonical["start_state"]
            and frozen_reply["goal_state"] == canonical["goal_state"]
            and firewall.verify_claim(reply.claim_id, canonical, reply.proof_payload)
        ):
            discharges = True
    out = dict(res)
    out["discharges_task"] = discharges
    return out


# ---------------------------------------------------------------------------
# Pillar 4: Kraft--Chaitin Online Non-Starvation Scheduler (`s_i + 2^{l_i} T_i`)
# ---------------------------------------------------------------------------


@dataclass(frozen=True)
class BranchReservation:
    """Exact dyadic arithmetic progression reservation `t = offset + 2^code_length * m`."""

    branch_id: str
    code_length: int
    prefix_bits: tuple[int, ...]
    offset: int
    period: int
    kraft_weight: Fraction

    def slot_tick(self, m: int) -> int:
        """Exact global tick of the `m`-th (`0`-indexed) guaranteed execution slot."""
        if m < 0:
            raise ValueError(f"Slot index m must be nonnegative, got {m}")
        return self.offset + self.period * m

    def wait_upper_bound(self, k: int) -> int:
        """Exact upper bound `2^{l_i} * k` ticks to receive at least `k` slots."""
        if k < 0:
            raise ValueError(f"Slot count k must be nonnegative, got {k}")
        return self.period * k


class KraftChaitinScheduler:
    """Constructive online Kraft--Chaitin dyadic non-starvation scheduler.

    Accepts arbitrary (possibly unsorted) online branch registrations with code lengths
    `l_i >= 0` as long as `sum 2^{-l_i} <= 1`. Each registered branch receives a unique
    prefix-free binary code `w_i` of length `l_i` and LSB-first offset `s_i < 2^{l_i}`,
    guaranteeing exclusive collision-free execution at every tick `s_i + 2^{l_i} * m`
    (`m = 0, 1, 2, ...`) and exact `k` slots in every window of length `2^{l_i} * k`.
    """

    def __init__(self) -> None:
        self._free_prefixes: list[tuple[int, ...]] = [()]
        self._reservations: dict[str, BranchReservation] = {}
        self._order: list[str] = []
        self._trie: dict[Any, Any] = {}
        self._used_mass: Fraction = Fraction(0, 1)
        self.current_tick: int = 0
        self.dispatch_ops: int = 0
        self.dispatch_ns: int = 0
        self.idle_ticks: int = 0
        self.fallback_ticks: int = 0
        self.branch_slots: dict[str, int] = {}
        self.branch_last_tick: dict[str, int] = {}
        self.branch_max_gap: dict[str, int] = {}

    @property
    def used_kraft_mass(self) -> Fraction:
        return self._used_mass

    @property
    def remaining_kraft_mass(self) -> Fraction:
        return Fraction(1, 1) - self._used_mass

    @property
    def reservations(self) -> Mapping[str, BranchReservation]:
        return self._reservations

    @staticmethod
    def _bit_val_lsb(bits: tuple[int, ...]) -> int:
        val = 0
        for idx, b in enumerate(bits):
            if b:
                val |= 1 << idx
        return val

    def _insert_trie(self, bits: tuple[int, ...], branch_id: str) -> None:
        node = self._trie
        for b in bits:
            if b not in node:
                node[b] = {}
            node = node[b]
        node["branch"] = branch_id

    def register_branch(self, branch_id: str, code_length: int) -> BranchReservation:
        """Online Kraft--Chaitin allocation for a branch requesting period `2^{code_length}`."""
        if branch_id in self._reservations:
            raise ValueError(f"Branch '{branch_id}' is already registered")
        if code_length < 0:
            raise ValueError(f"code_length must be nonnegative, got {code_length}")

        weight = Fraction(1, 1 << code_length)
        if self._used_mass + weight > Fraction(1, 1):
            raise ValueError(
                f"Kraft budget exceeded: used={self._used_mass}, requested={weight}"
            )

        best_idx = -1
        best_len = -1
        for idx, pref in enumerate(self._free_prefixes):
            plen = len(pref)
            if plen <= code_length and plen > best_len:
                best_len = plen
                best_idx = idx

        if best_idx < 0:
            raise RuntimeError("Kraft--Chaitin invariant violated: no free prefix of length <= l")

        chosen = self._free_prefixes.pop(best_idx)
        cur = chosen
        while len(cur) < code_length:
            self._free_prefixes.append(cur + (1,))
            cur = cur + (0,)

        offset = self._bit_val_lsb(cur)
        period = 1 << code_length
        res = BranchReservation(
            branch_id=branch_id,
            code_length=code_length,
            prefix_bits=cur,
            offset=offset,
            period=period,
            kraft_weight=weight,
        )
        self._reservations[branch_id] = res
        self._order.append(branch_id)
        self._insert_trie(cur, branch_id)
        self._used_mass += weight
        self.branch_slots[branch_id] = 0
        self.branch_max_gap[branch_id] = 0
        return res

    def branch_at_tick(self, tick: int) -> str | None:
        """Lookup the unique Kraft-reserved branch owning global tick `tick`, if any."""
        node = self._trie
        ops = 1
        val = tick
        while True:
            if "branch" in node:
                self.dispatch_ops += ops
                return str(node["branch"])
            bit = val & 1
            nxt = node.get(bit)
            ops += 1
            if nxt is None:
                self.dispatch_ops += ops
                return None
            node = nxt
            val >>= 1

    def step(
        self, fallback_selector: Callable[[int], str | None] | None = None
    ) -> tuple[int, str | None, bool]:
        """Advance scheduler by one tick, returning `(tick, branch_id, was_reserved)`."""
        t = self.current_tick
        self.current_tick += 1
        owner = self.branch_at_tick(t)
        was_reserved = owner is not None
        if owner is None:
            if fallback_selector is not None:
                owner = fallback_selector(t)
                if owner is not None:
                    self.fallback_ticks += 1
                else:
                    self.idle_ticks += 1
            else:
                self.idle_ticks += 1
        if owner is not None:
            self.branch_slots[owner] = self.branch_slots.get(owner, 0) + 1
            prev = self.branch_last_tick.get(owner)
            if prev is not None:
                gap = t - prev
                if gap > self.branch_max_gap.get(owner, 0):
                    self.branch_max_gap[owner] = gap
            else:
                self.branch_max_gap[owner] = max(self.branch_max_gap.get(owner, 0), t + 1)
            self.branch_last_tick[owner] = t
        return t, owner, was_reserved

    def verify_prefix_free(self) -> bool:
        """Independently verify that all allocated prefix codes are pairwise prefix-free."""
        codes = [res.prefix_bits for res in self._reservations.values()]
        for i in range(len(codes)):
            for j in range(i + 1, len(codes)):
                a, b = codes[i], codes[j]
                m = min(len(a), len(b))
                if a[:m] == b[:m]:
                    return False
        return True

    def verify_nonstarvation_window(self, branch_id: str, t0: int, k: int) -> dict[str, Any]:
        """Directly verify that `branch_id` receives exactly `k` reserved slots in `[t0, t0 + 2^{l_i} * k)`."""
        res = self._reservations[branch_id]
        width = res.period * k
        hits = [t for t in range(t0, t0 + width) if self.branch_at_tick(t) == branch_id]
        max_gap = 0
        if hits:
            max_gap = max(hits[0] - t0, (t0 + width) - hits[-1])
            for a, b in zip(hits, hits[1:]):
                if b - a > max_gap:
                    max_gap = b - a
        return {
            "branch_id": branch_id,
            "code_length": res.code_length,
            "offset": res.offset,
            "period": res.period,
            "t0": t0,
            "k": k,
            "window_length": width,
            "slots_observed": len(hits),
            "exact_k_satisfied": len(hits) == k,
            "max_gap": max_gap,
            "gap_within_period": max_gap <= res.period,
        }

    def telemetry(self) -> dict[str, Any]:
        return {
            "total_ticks": self.current_tick,
            "used_kraft_mass": float(self._used_mass),
            "used_kraft_fraction": str(self._used_mass),
            "prefix_free_verified": self.verify_prefix_free(),
            "dispatch_ops": self.dispatch_ops,
            "dispatch_ms": self.dispatch_ns / 1e6,
            "avg_dispatch_ops_per_tick": (
                self.dispatch_ops / self.current_tick if self.current_tick > 0 else 0.0
            ),
            "idle_ticks": self.idle_ticks,
            "fallback_ticks": self.fallback_ticks,
            "branch_slots": dict(self.branch_slots),
            "branch_max_gap": dict(self.branch_max_gap),
        }


# ---------------------------------------------------------------------------
# Pillar 5: Typed Non-Commutative Obligation Algebra & Two-Tier Open Language
# ---------------------------------------------------------------------------


ObligState = tuple[int, int, int, int]


def _validate_hyper_affine_fields(
    name: str,
    dim: int,
    perm: tuple[int, ...],
    signs: tuple[int, ...],
    shift: tuple[int, ...],
) -> None:
    """Enforce exact group-action hyper-affine invariants in `B_dim (x) Z^dim`:
      - `dim >= 1` exact int,
      - `perm` is a bijective coordinate permutation (`set(perm) == set(range(dim))`),
      - `signs` has length `dim` with exact int entries in `{-1, +1}`,
      - `shift` has length `dim` with exact int entries.
    """
    if type(dim) is not int or dim < 1:
        raise ValueError(f"Rule {name!r}: dimension must be an exact int >= 1, got {dim!r}")
    if (
        not isinstance(perm, tuple)
        or len(perm) != dim
        or not all(type(p) is int for p in perm)
        or set(perm) != set(range(dim))
    ):
        raise ValueError(
            f"Rule {name!r}: coordinate selector perm={perm!r} must be a bijection of range({dim})"
        )
    if (
        not isinstance(signs, tuple)
        or len(signs) != dim
        or not all(type(s) is int and s in (-1, 1) for s in signs)
    ):
        raise ValueError(f"Rule {name!r}: signs={signs!r} must be length-{dim} tuple in {{-1, +1}}")
    if (
        not isinstance(shift, tuple)
        or len(shift) != dim
        or not all(type(v) is int for v in shift)
    ):
        raise ValueError(f"Rule {name!r}: shift={shift!r} must be length-{dim} tuple of exact ints")


def _canonical_rule_record(rule: Any, expected_dim: int) -> tuple[Any, ...]:
    """Extract canonical semantic tuple for a `TypedRule` or `HyperRuleN`."""
    rule_dim = getattr(rule, "dim", 4)
    if rule_dim != expected_dim:
        raise ValueError(f"Rule {getattr(rule, 'name', '?')!r} has dim={rule_dim}, expected {expected_dim}")
    _validate_hyper_affine_fields(rule.name, expected_dim, rule.perm, rule.signs, rule.shift)
    return (
        str(rule.name),
        int(expected_dim),
        tuple(int(p) for p in rule.perm),
        tuple(int(s) for s in rule.signs),
        tuple(int(v) for v in rule.shift),
        int(rule.tier),
        tuple(str(e) for e in rule.expansion),
        None if rule.requires_symbol is None else str(rule.requires_symbol),
    )


def snapshot_rule_signature(
    dim: int,
    rules: Sequence[Any],
) -> tuple[Mapping[str, Any], str]:
    """Snapshot an authoritative immutable rule dictionary and compute its SHA-256 digest.

    Enforces unique rule names, exact dimension, and full semantic comparison across
    `(name, dim, perm, signs, shift, tier, expansion, requires_symbol)`.
    """
    rule_map: dict[str, Any] = {}
    records: list[tuple[Any, ...]] = []
    for r in rules:
        rec = _canonical_rule_record(r, dim)
        rname = rec[0]
        if rname in rule_map:
            raise ValueError(f"Duplicate rule name {rname!r} in signature")
        rule_map[rname] = r
        records.append(rec)
    records.sort(key=lambda item: item[0])
    payload = json.dumps({"dim": int(dim), "rules": records}, separators=(",", ":")).encode("utf-8")
    sig_id = hashlib.sha256(payload).hexdigest()
    return MappingProxyType(rule_map), sig_id


def signatures_match(
    solver_dim: int,
    solver_snapshot: Mapping[str, Any],
    solver_sig_id: str,
    task_dim: int,
    task_rules: Sequence[Any],
) -> bool:
    """Verify exact semantic agreement between solver and task authoritative rule signatures."""
    if solver_dim != task_dim:
        return False
    try:
        task_map, task_sig_id = snapshot_rule_signature(task_dim, task_rules)
    except (ValueError, TypeError, AttributeError):
        return False
    if task_sig_id != solver_sig_id or len(task_map) != len(solver_snapshot):
        return False
    for name, s_rule in solver_snapshot.items():
        t_rule = task_map.get(name)
        if t_rule is None:
            return False
        if _canonical_rule_record(t_rule, task_dim) != _canonical_rule_record(s_rule, solver_dim):
            return False
    return True


@dataclass(frozen=True)
class TypedRule:
    """Typed non-commutative obligation operator in `B_4 (x) Z^4`.

    Applies `out[i] = signs[i] * state[perm[i]] + shift[i]` for `i in 0..3`.
    Enforces bijective coordinate selector `set(perm) == {0, 1, 2, 3}`.
    """

    name: str
    perm: tuple[int, int, int, int]
    signs: tuple[int, int, int, int]
    shift: tuple[int, int, int, int]
    tier: int = 1  # 1 = protected Tier-1 core, 2 = Tier-2 macro or staged signature symbol
    expansion: tuple[str, ...] = ()
    requires_symbol: str | None = None

    def __post_init__(self) -> None:
        _validate_hyper_affine_fields(self.name, 4, self.perm, self.signs, self.shift)

    def apply(self, state: ObligState) -> ObligState:
        p0, p1, p2, p3 = self.perm
        g0, g1, g2, g3 = self.signs
        v0, v1, v2, v3 = self.shift
        return (
            g0 * state[p0] + v0,
            g1 * state[p1] + v1,
            g2 * state[p2] + v2,
            g3 * state[p3] + v3,
        )

    def inverse(self, name: str | None = None) -> TypedRule:
        """Exact group inverse in `B_4 (x) Z^4`."""
        inv_perm = [0, 0, 0, 0]
        inv_signs = [1, 1, 1, 1]
        inv_shift = [0, 0, 0, 0]
        for i in range(4):
            j = self.perm[i]
            inv_perm[j] = i
            inv_signs[j] = self.signs[i]
            inv_shift[j] = -self.signs[i] * self.shift[i]
        return TypedRule(
            name=name or f"inv_{self.name}",
            perm=(inv_perm[0], inv_perm[1], inv_perm[2], inv_perm[3]),
            signs=(inv_signs[0], inv_signs[1], inv_signs[2], inv_signs[3]),
            shift=(inv_shift[0], inv_shift[1], inv_shift[2], inv_shift[3]),
            tier=self.tier,
            requires_symbol=self.requires_symbol,
        )


def compose_rules(name: str, rules: Sequence[TypedRule], tier: int = 2) -> TypedRule:
    """Exact algebraic composition of a sequence of `TypedRule`s (`r_1`, then `r_2`, ...)."""
    perm = (0, 1, 2, 3)
    signs = (1, 1, 1, 1)
    shift = (0, 0, 0, 0)
    for r in rules:
        new_perm = tuple(perm[r.perm[i]] for i in range(4))
        new_signs = tuple(r.signs[i] * signs[r.perm[i]] for i in range(4))
        new_shift = tuple(r.signs[i] * shift[r.perm[i]] + r.shift[i] for i in range(4))
        perm = (new_perm[0], new_perm[1], new_perm[2], new_perm[3])
        signs = (new_signs[0], new_signs[1], new_signs[2], new_signs[3])
        shift = (new_shift[0], new_shift[1], new_shift[2], new_shift[3])
    return TypedRule(
        name=name,
        perm=perm,
        signs=signs,
        shift=shift,
        tier=tier,
        expansion=tuple(r.name for r in rules),
    )


def apply_step_sequence(
    start: ObligState,
    steps: Sequence[str],
    rule_map: Mapping[str, TypedRule],
) -> ObligState:
    st = start
    for name in steps:
        st = rule_map[name].apply(st)
    return st


def _l1_dist(a: ObligState, b: ObligState) -> int:
    return (
        abs(a[0] - b[0])
        + abs(a[1] - b[1])
        + abs(a[2] - b[2])
        + abs(a[3] - b[3])
    )


def _trap_perturbation(state: ObligState, trap_bias: float) -> float:
    if trap_bias <= 0.0:
        return 0.0
    # Deterministic state-dependent misleading heuristic term that penalizes true low-prior branches
    h = (state[0] * 13 + state[1] * 31 + state[2] * 47 + state[3] * 61)
    return trap_bias * math.sin(h * 0.73)


@dataclass(frozen=True)
class DeductiveTask:
    """A concrete formal deductive synthesis task with exact kernel-checkable witness."""

    task_id: str
    cluster_id: int
    start_state: ObligState
    goal_state: ObligState
    core_rules: tuple[TypedRule, ...]
    true_core_steps: tuple[str, ...]
    macro_motif: tuple[str, ...]
    distractor_motifs: tuple[tuple[str, ...], ...]
    heuristic_trap_bias: float
    oracle_replies: tuple[ExternalReply, ...]
    shallow_fixed_sig: bool = False


@dataclass(frozen=True)
class AbductiveTask:
    """An environment-coupled abductive discovery task with latent regime law."""

    task_id: str
    start_state: ObligState
    goal_state: ObligState
    core_rules: tuple[TypedRule, ...]
    requires_new_symbol: bool
    latent_symbol_name: str
    latent_rule: TypedRule
    true_derivation: tuple[str, ...]
    obs_stream: tuple[ExternalReply, ...]
    distractor_replies: tuple[ExternalReply, ...]
    heuristic_trap_bias: float


def make_kernel_checker(
    base_rules: Mapping[str, TypedRule],
    approved_signature_extensions: Mapping[str, TypedRule] | None = None,
) -> Callable[[str, Any, Any], bool]:
    """Build a deterministic trusted kernel proof checker verifying every derivation step.

    Snapshots `base_rules` and `approved_signature_extensions` into immutable
    `MappingProxyType` copies at creation time so external dictionary mutation can
    never alter kernel semantics.
    """
    frozen_base: Mapping[str, TypedRule] = MappingProxyType(dict(base_rules))
    ext: Mapping[str, TypedRule] = MappingProxyType(dict(approved_signature_extensions or {}))

    def _expand_rule(rule: TypedRule) -> tuple[TypedRule, ...] | None:
        if rule.tier == 1:
            return (rule,)
        if rule.requires_symbol is not None:
            if rule.requires_symbol in ext and ext[rule.requires_symbol] == rule:
                return (rule,)
            return None
        if not rule.expansion:
            return None
        out: list[TypedRule] = []
        for step_name in rule.expansion:
            base = frozen_base.get(step_name)
            if base is None:
                return None
            out.append(base)
        return tuple(out)

    def checker(claim_id: str, claim_payload: Any, proof_payload: Any) -> bool:
        if not isinstance(proof_payload, (tuple, list)):
            return False
        frozen = _validate_and_freeze_claim_payload(claim_payload, 4)
        if frozen is None:
            return False
        start = frozen["start_state"]
        goal = frozen["goal_state"]
        state: ObligState = (start[0], start[1], start[2], start[3])
        for step_name in proof_payload:
            if not isinstance(step_name, str):
                return False
            rule = frozen_base.get(step_name)
            if rule is None:
                for sym_rule in ext.values():
                    if sym_rule.name == step_name:
                        rule = sym_rule
                        break
            if rule is None:
                return False
            expanded = _expand_rule(rule)
            if expanded is None:
                return False
            for r in expanded:
                state = r.apply(state)
                if not _is_exact_int_state(state, 4):
                    return False
        return state == goal

    return checker


@dataclass
class TaskRunOutcome:
    task_id: str
    solved: bool
    verified_sound: bool
    unsound_admitted: bool
    abductive_symbol_discovered: bool
    starved: bool
    nodes_expanded: int
    child_evals: int
    wall_time_ms: float
    effective_branching: int
    proof_length: int
    dispatch_ops: int = 0
    tier2_provisional_solved: bool = False
    exhausted: bool = False
    signature_mismatch: bool = False
    signature_id: str = ""


class TwoTierOpenLanguage:
    """Two-Tier Search-Oriented Self-Evolving Open Language.

    Architecture:
      - Tier-1 Protected Conservative Core: fixed typed rules `Sigma_0`, never degraded by
        Tier-2 macro bloat, guaranteed `50%` (`l_core = 1`) non-starving Kraft ticks.
      - Strict 4-Tag External Reply Firewall (`hint / cert / obs / attrib`): guarantees
        `0.0%` unsound kernel admission while letting `obs` lawfully elevate abductive
        branch priority and trigger staged signature extension.
      - Depth-vs.-Branching Gated Tier-2 Macro Library (DAG-shared): promotes candidate
        macros only when they pass `check_depth_branching_tradeoff` AND conservative
        elaboration commutativity `E(t[theta]) = E(t)[E(theta)]`.
      - Kraft--Chaitin Online Non-Starvation Scheduler: guarantees every active branch
        receives `k` slots within `<= 2^{l_i} * k` ticks, eliminating best-first starvation.
    """

    def __init__(
        self,
        core_rules: Sequence[TypedRule],
        max_tier2_macros: int = 4,
        promotion_mode: str = "supplied_template",
    ) -> None:
        if promotion_mode not in ("supplied_template", "proof_derived", "disabled"):
            raise ValueError(f"Unknown promotion_mode: {promotion_mode!r}")
        frozen_core, sig_id = snapshot_rule_signature(4, core_rules)
        self._core_snapshot: Mapping[str, TypedRule] = frozen_core
        self.signature_id: str = sig_id
        self.core_rules: dict[str, TypedRule] = dict(frozen_core)
        self.max_tier2_macros = 0 if promotion_mode == "disabled" else max_tier2_macros
        self.promotion_mode = promotion_mode
        self.tier2_macros: dict[str, TypedRule] = {}
        self.macro_usage: dict[str, int] = {}
        self.staged_signature: dict[str, TypedRule] = {}
        self._obs_rule_support: dict[tuple[str, TypedRule], int] = {}
        self._obs_seen_packets: set[tuple[str, str, TypedRule]] = set()
        self.tier2_provisional_hypotheses: dict[str, dict[str, Any]] = {}
        self.abductive_priorities: dict[str, float] = {}
        self.abductive_last_seen: dict[str, int] = {}
        self._obs_epoch: int = 0
        self.motif_counts: dict[tuple[str, ...], int] = {}
        self.verified_corpus: dict[tuple[ObligState, ObligState], tuple[str, ...]] = {}
        # SECURITY INVARIANT (P17-1/v5): bind firewall strictly to immutable snapshotted Tier-1 signature!
        # Staged/abductive operators NEVER enter firewall._checker, and external core_rules mutation
        # cannot alter the snapshotted checker or signature_id.
        self.firewall = FourTagFirewall(
            make_kernel_checker(self._core_snapshot),
            signature_id=self.signature_id,
        )
        self.commutativity_checks_passed: int = 0

    def _promote_from_accepted_proof(
        self,
        task: DeductiveTask,
        accepted_core_proof: tuple[str, ...],
    ) -> bool:
        if task.shallow_fixed_sig or self.max_tier2_macros <= 0 or self.promotion_mode == "disabled":
            return False
        if self.promotion_mode == "proof_derived":
            if len(accepted_core_proof) < 6:
                return False
            trigrams = Counter(
                accepted_core_proof[i : i + 3] for i in range(len(accepted_core_proof) - 2)
            )
            eligible = [m for m, cnt in trigrams.items() if cnt >= 2]
            if not eligible:
                return False
            winner = min(eligible, key=lambda m: (-trigrams[m], m))
            return self.consider_macro_promotion(winner, est_depth_before=len(accepted_core_proof))
        if len(task.macro_motif) >= 2:
            return self.consider_macro_promotion(
                task.macro_motif, est_depth_before=len(task.true_core_steps)
            )
        return False

    def _check_macro_elaboration_commutativity(self, macro_steps: Sequence[str]) -> bool:
        base_ty = TyBase("Oblig")
        term: SurfTerm = SurfVar(0)
        for idx, step_name in enumerate(macro_steps):
            c = SurfConst(step_name, TyArr(base_ty, base_ty))
            term = SurfLetMacro(base_ty, SurfApp(c, term), SurfVar(0))
            if idx == 0:
                term = SurfFst(SurfDupBranch(term))
        theta: Callable[[int], SurfTerm] = lambda i: SurfConst(f"hyp_{i}", base_ty)
        ok = verify_substitution_commutativity(term, theta)
        if ok:
            self.commutativity_checks_passed += 1
        return ok

    def consider_macro_promotion(
        self,
        motif: tuple[str, ...],
        est_depth_before: int = 7,
    ) -> bool:
        """Promote a recurring Tier-1 motif into Tier-2 ONLY if it passes:
        (1) recurrence threshold (`>= 2`),
        (2) exact `check_depth_branching_tradeoff` compression gate,
        (3) conservative elaboration commutativity `E(t[theta]) = E(t)[E(theta)]`, and
        (4) bounded Tier-2 macro budget (evicting least-used macro when full).
        """
        if self.max_tier2_macros <= 0:
            return False
        if len(motif) < 2:
            return False
        if not all(step in self.core_rules for step in motif):
            return False
        self.motif_counts[motif] = self.motif_counts.get(motif, 0) + 1
        if self.motif_counts[motif] < 2:
            return False

        macro_name = "M_" + "_".join(motif)
        if macro_name in self.tier2_macros:
            self.macro_usage[macro_name] = self.macro_usage.get(macro_name, 0) + 1
            return True

        b_base = len(self.core_rules)
        b_new = b_base + min(len(self.tier2_macros) + 1, self.max_tier2_macros)
        d_new = max(1, est_depth_before - (len(motif) - 1))
        gate = check_depth_branching_tradeoff(b_base, est_depth_before, b_new, d_new)
        if not gate["net_compression"]:
            return False

        if not self._check_macro_elaboration_commutativity(motif):
            return False

        new_rule = compose_rules(macro_name, [self.core_rules[s] for s in motif], tier=2)
        if len(self.tier2_macros) >= self.max_tier2_macros:
            victim = min(self.tier2_macros.keys(), key=lambda k: self.macro_usage.get(k, 0))
            del self.tier2_macros[victim]
            self.macro_usage.pop(victim, None)

        self.tier2_macros[macro_name] = new_rule
        self.macro_usage[macro_name] = 2
        return True

    def _expand_tier2_proof(self, steps: tuple[str, ...]) -> tuple[str, ...]:
        out: list[str] = []
        for s in steps:
            m = self.tier2_macros.get(s)
            if m is not None and m.expansion:
                out.extend(m.expansion)
            else:
                out.append(s)
        return tuple(out)

    def _stage_symbol_from_obs(self, obs_payload: Any) -> None:
        """Stage a candidate abductive operator strictly in Tier-2 exploratory search.

        SECURITY INVARIANTS (P17-1):
          1. Self-declared `evidence_weight` on untrusted OBS packets is IGNORED;
             every untrusted observation contributes strictly +1 bounded unit.
          2. Support is tracked per exact `(symbol, rule)` pair, preventing a poisoned
             packet from piggybacking on an honest symbol's accumulated count.
          3. Staged Tier-2 operators NEVER mutate `self.firewall._checker` or admit
             theorems into `self.firewall.kernel_theorems`.
        """
        if not isinstance(obs_payload, dict):
            return
        sym = obs_payload.get("symbol")
        rule = obs_payload.get("candidate_rule")
        if isinstance(sym, str) and isinstance(rule, TypedRule):
            key = (sym, rule)
            # Strictly kernel-bounded unit increment (ignores untrusted self-declared weight!)
            self._obs_rule_support[key] = self._obs_rule_support.get(key, 0) + 1
            if self._obs_rule_support[key] >= 2:
                self._obs_epoch += 1
                self.abductive_priorities[sym] = float(self._obs_rule_support[key])
                self.abductive_last_seen[sym] = self._obs_epoch
                self.staged_signature[sym] = rule

    def solve_deductive(
        self,
        task: DeductiveTask,
        node_budget: int = 600,
    ) -> TaskRunOutcome:
        """Solve a deductive task under strict signature binding, node, and child-evaluation budget."""
        t_start = time.perf_counter_ns()
        if not signatures_match(4, self._core_snapshot, self.signature_id, 4, task.core_rules):
            elapsed_ms = (time.perf_counter_ns() - t_start) / 1e6
            return TaskRunOutcome(
                task_id=task.task_id,
                solved=False,
                verified_sound=False,
                unsound_admitted=False,
                abductive_symbol_discovered=False,
                starved=False,
                nodes_expanded=0,
                child_evals=0,
                wall_time_ms=elapsed_ms,
                effective_branching=len(self._core_snapshot) + len(self.tier2_macros),
                proof_length=0,
                dispatch_ops=0,
                exhausted=True,
                signature_mismatch=True,
                signature_id=self.signature_id,
            )

        claim_payload = {
            "start_state": task.start_state,
            "goal_state": task.goal_state,
        }
        core_list = list(self._core_snapshot.values())
        eval_budget = node_budget * len(core_list)

        hint_preferred: set[str] = set()
        for reply in task.oracle_replies:
            res = verify_reply_discharges_task(
                self.firewall,
                reply,
                expected_start=task.start_state,
                expected_goal=task.goal_state,
                dim=4,
                priority_updater=self._stage_symbol_from_obs,
            )
            if res["discharges_task"]:
                elapsed_ms = (time.perf_counter_ns() - t_start) / 1e6
                proof_tuple = tuple(reply.proof_payload) if isinstance(reply.proof_payload, (list, tuple)) else ()
                proof_len = len(proof_tuple) if isinstance(reply.proof_payload, (list, tuple)) else 1
                self._promote_from_accepted_proof(task, proof_tuple)
                n_used = min(1, node_budget)
                e_used = min(1, eval_budget)
                assert n_used <= node_budget and e_used <= eval_budget
                return TaskRunOutcome(
                    task_id=task.task_id,
                    solved=True,
                    verified_sound=True,
                    unsound_admitted=False,
                    abductive_symbol_discovered=False,
                    starved=False,
                    nodes_expanded=n_used,
                    child_evals=e_used,
                    wall_time_ms=elapsed_ms,
                    effective_branching=len(self._core_snapshot) + len(self.tier2_macros),
                    proof_length=proof_len,
                    dispatch_ops=1,
                    exhausted=False,
                    signature_id=self.signature_id,
                )
            if reply.tag is ReplyTag.HINT and isinstance(reply.claim_payload, dict):
                for s in reply.claim_payload.get("hint_steps", ()):
                    if isinstance(s, str):
                        hint_preferred.add(s)

        # Kraft--Chaitin online scheduler with work-conserving slack donation:
        macro_list = list(self.tier2_macros.values())
        tier2_rules = macro_list + core_list

        sched = KraftChaitinScheduler()
        sched.register_branch("core_bfs", 1)
        if macro_list:
            sched.register_branch("macro_tier2", 2)
        sched.register_branch("unbiased_bfs", 3)

        q_core: list[tuple[float, int, ObligState, tuple[str, ...]]] = [
            (0.0, 0, task.start_state, ())
        ]
        vis_core: set[ObligState] = {task.start_state}

        q_macro: list[tuple[float, int, ObligState, tuple[str, ...]]] = [
            (0.0, 0, task.start_state, ())
        ]
        vis_macro: set[ObligState] = {task.start_state}

        # Genuine unweighted BFS fallback branch (zero oracle clean-L1 advantage; P17-2)
        q_unbiased: list[tuple[int, int, ObligState, tuple[str, ...]]] = [
            (0, 0, task.start_state, ())
        ]
        vis_unbiased: set[ObligState] = {task.start_state}

        nodes = 0
        evals = 0
        unb_seq = 0
        penalized_expanded = 0
        solved_proof: tuple[str, ...] | None = None
        exhausted = False
        fallback_branch = "macro_tier2" if macro_list else "core_bfs"
        active_queues: dict[str, list[Any]] = {
            b: q
            for b, q in (
                ("core_bfs", q_core),
                ("macro_tier2", q_macro),
                ("unbiased_bfs", q_unbiased),
            )
            if b in sched.reservations
        }

        while nodes < node_budget and evals < eval_budget:
            if not any(active_queues.values()):
                exhausted = True
                break
            _, branch, _ = sched.step(fallback_selector=lambda _t: fallback_branch)
            if branch == "core_bfs" and q_core:
                _, depth, state, path = heapq.heappop(q_core)
                nodes += 1
                if task.heuristic_trap_bias > 0.0 and _trap_perturbation(state, task.heuristic_trap_bias) > 0.5 * task.heuristic_trap_bias:
                    penalized_expanded += 1
                if state == task.goal_state:
                    solved_proof = path
                    break
                for r in core_list:
                    if evals >= eval_budget:
                        break
                    evals += 1
                    nxt = r.apply(state)
                    if nxt not in vis_core:
                        vis_core.add(nxt)
                        dist = _l1_dist(nxt, task.goal_state)
                        trap = _trap_perturbation(nxt, task.heuristic_trap_bias)
                        h_bonus = -0.25 if r.name in hint_preferred else 0.0
                        heapq.heappush(
                            q_core,
                            (depth + 1 + 0.55 * dist + trap + h_bonus, depth + 1, nxt, path + (r.name,)),
                        )
            elif branch == "macro_tier2" and q_macro:
                _, depth, state, path = heapq.heappop(q_macro)
                nodes += 1
                if task.heuristic_trap_bias > 0.0 and _trap_perturbation(state, task.heuristic_trap_bias) > 0.5 * task.heuristic_trap_bias:
                    penalized_expanded += 1
                if state == task.goal_state:
                    solved_proof = path
                    break
                for r in tier2_rules:
                    if evals >= eval_budget:
                        break
                    evals += 1
                    nxt = r.apply(state)
                    if nxt not in vis_macro:
                        vis_macro.add(nxt)
                        dist = _l1_dist(nxt, task.goal_state)
                        step_w = 0.75 if r.tier == 2 else 1.0
                        # Equal trap perturbation as fixed-dict baseline (P17-2)
                        trap = _trap_perturbation(nxt, task.heuristic_trap_bias)
                        heapq.heappush(
                            q_macro,
                            (depth + step_w + 0.55 * dist + trap, depth + 1, nxt, path + (r.name,)),
                        )
            elif branch == "unbiased_bfs" and q_unbiased:
                depth, _, state, path = heapq.heappop(q_unbiased)
                nodes += 1
                if task.heuristic_trap_bias > 0.0 and _trap_perturbation(state, task.heuristic_trap_bias) > 0.5 * task.heuristic_trap_bias:
                    penalized_expanded += 1
                if state == task.goal_state:
                    solved_proof = path
                    break
                for r in tier2_rules:
                    if evals >= eval_budget:
                        break
                    evals += 1
                    nxt = r.apply(state)
                    if nxt not in vis_unbiased:
                        vis_unbiased.add(nxt)
                        unb_seq += 1
                        # Pure unweighted BFS (uses zero heuristic, no trap-free L1 oracle)
                        heapq.heappush(
                            q_unbiased,
                            (depth + 1, unb_seq, nxt, path + (r.name,)),
                        )
            else:
                if not any(active_queues.values()):
                    exhausted = True
                    break

        if solved_proof is None and not any(active_queues.values()):
            exhausted = True

        verified_sound = False
        if solved_proof is not None:
            core_proof = self._expand_tier2_proof(solved_proof)
            cert_reply = ExternalReply(
                tag=ReplyTag.CERT,
                claim_id=task.task_id,
                claim_payload=claim_payload,
                proof_payload=core_proof,
            )
            admit_res = verify_reply_discharges_task(
                self.firewall,
                cert_reply,
                expected_start=task.start_state,
                expected_goal=task.goal_state,
                dim=4,
            )
            verified_sound = bool(admit_res["discharges_task"])
            if verified_sound:
                self.verified_corpus[(task.start_state, task.goal_state)] = core_proof
                self._promote_from_accepted_proof(task, core_proof)

        # Hard budget invariant verified on every return path
        assert nodes <= node_budget and evals <= eval_budget, (
            f"Hard budget overrun in TwoTierOpenLanguage.solve_deductive: "
            f"nodes={nodes}/{node_budget}, evals={evals}/{eval_budget}"
        )

        # Unified starvation definition across all architectures (P17-7)
        starved = (not verified_sound) and (task.heuristic_trap_bias > 0.0) and (
            penalized_expanded < max(2, nodes // 20)
        )

        elapsed_ms = (time.perf_counter_ns() - t_start) / 1e6
        return TaskRunOutcome(
            task_id=task.task_id,
            solved=verified_sound,
            verified_sound=verified_sound,
            unsound_admitted=False,
            abductive_symbol_discovered=False,
            starved=starved,
            nodes_expanded=nodes,
            child_evals=evals,
            wall_time_ms=elapsed_ms,
            effective_branching=len(self._core_snapshot) + len(self.tier2_macros),
            proof_length=len(solved_proof) if solved_proof is not None else 0,
            dispatch_ops=sched.dispatch_ops,
            exhausted=bool(exhausted and not verified_sound),
            signature_id=self.signature_id,
        )

    def solve_abductive(
        self,
        task: AbductiveTask,
        node_budget: int = 450,
    ) -> TaskRunOutcome:
        """Solve an environment-coupled abductive discovery task using 4-tag `obs` priority
        updates, staged Tier-2 signature extension, Kraft--Chaitin scheduling, and kernel `cert`.
        """
        t_start = time.perf_counter_ns()
        if not signatures_match(4, self._core_snapshot, self.signature_id, 4, task.core_rules):
            elapsed_ms = (time.perf_counter_ns() - t_start) / 1e6
            return TaskRunOutcome(
                task_id=task.task_id,
                solved=False,
                verified_sound=False,
                unsound_admitted=False,
                abductive_symbol_discovered=False,
                starved=False,
                nodes_expanded=0,
                child_evals=0,
                wall_time_ms=elapsed_ms,
                effective_branching=len(self._core_snapshot) + len(self.tier2_macros),
                proof_length=0,
                dispatch_ops=0,
                exhausted=True,
                signature_mismatch=True,
                signature_id=self.signature_id,
            )

        claim_payload = {
            "start_state": task.start_state,
            "goal_state": task.goal_state,
        }

        # Detect whether task `obs` replies corroborated a fresh Tier-2 signature symbol
        epoch_before = self._obs_epoch
        for reply in task.distractor_replies + task.obs_stream:
            self.firewall.process(reply, priority_updater=self._stage_symbol_from_obs)

        discovered_sym = (
            task.requires_new_symbol and task.latent_symbol_name in self.staged_signature
        )

        # Kraft--Chaitin online scheduler (exact Kraft sum = 1):
        fresh_staged = [
            r for sym, r in self.staged_signature.items()
            if self.abductive_last_seen.get(sym, 0) > epoch_before
        ]
        sched = KraftChaitinScheduler()
        if fresh_staged:
            sched.register_branch("core_deduct", 2)
            sched.register_branch("staged_abduct", 2)
            sched.register_branch("unbiased_probe", 2)
            sched.register_branch("macro_tier2", 2)
        else:
            sched.register_branch("core_deduct", 1)
            sched.register_branch("staged_abduct", 2)
            sched.register_branch("macro_tier2", 3)
            sched.register_branch("unbiased_probe", 3)

        core_list = list(self._core_snapshot.values())
        staged_list = list(self.staged_signature.values())
        staged_list.sort(
            key=lambda r: (
                self.abductive_last_seen.get(r.requires_symbol or "", 0),
                self.abductive_priorities.get(r.requires_symbol or "", 0.0),
            ),
            reverse=True,
        )
        # Keep top 2 most-recently-corroborated staged symbols active to keep branching tight
        active_staged = staged_list[:2]
        abduct_rules = active_staged + core_list
        macro_rules = list(self.tier2_macros.values()) + core_list
        eval_budget = node_budget * len(core_list)

        q_core: list[tuple[float, int, ObligState, tuple[str, ...]]] = [(0.0, 0, task.start_state, ())]
        vis_core: set[ObligState] = {task.start_state}

        q_abd: list[tuple[float, int, ObligState, tuple[str, ...]]] = [(0.0, 0, task.start_state, ())]
        vis_abd: set[ObligState] = {task.start_state}

        q_mac: list[tuple[float, int, ObligState, tuple[str, ...]]] = [(0.0, 0, task.start_state, ())]
        vis_mac: set[ObligState] = {task.start_state}

        # Pure unweighted BFS queue for `unbiased_probe` (immune to sign-flip L1 traps!)
        q_unb: list[tuple[int, int, ObligState, tuple[str, ...]]] = [(0, 0, task.start_state, ())]
        vis_unb: set[ObligState] = {task.start_state}

        nodes = 0
        evals = 0
        unb_seq = 0
        penalized_expanded = 0
        solved_proof: tuple[str, ...] | None = None
        exhausted = False
        active_queues_abd: dict[str, list[Any]] = {
            b: q
            for b, q in (
                ("core_deduct", q_core),
                ("staged_abduct", q_abd),
                ("macro_tier2", q_mac),
                ("unbiased_probe", q_unb),
            )
            if b in sched.reservations
        }

        while nodes < node_budget and evals < eval_budget:
            if not any(active_queues_abd.values()):
                exhausted = True
                break
            _, branch, _ = sched.step()
            if branch == "core_deduct" and q_core:
                _, depth, state, path = heapq.heappop(q_core)
                nodes += 1
                if task.heuristic_trap_bias > 0.0 and _trap_perturbation(state, task.heuristic_trap_bias) > 0.5 * task.heuristic_trap_bias:
                    penalized_expanded += 1
                if state == task.goal_state:
                    solved_proof = path
                    break
                for r in core_list:
                    if evals >= eval_budget:
                        break
                    evals += 1
                    nxt = r.apply(state)
                    if nxt not in vis_core:
                        vis_core.add(nxt)
                        dist = _l1_dist(nxt, task.goal_state)
                        trap = _trap_perturbation(nxt, task.heuristic_trap_bias)
                        heapq.heappush(
                            q_core,
                            (depth + 1 + 0.55 * dist + trap, depth + 1, nxt, path + (r.name,)),
                        )
            elif branch == "staged_abduct" and q_abd:
                _, depth, state, path = heapq.heappop(q_abd)
                nodes += 1
                if task.heuristic_trap_bias > 0.0 and _trap_perturbation(state, task.heuristic_trap_bias) > 0.5 * task.heuristic_trap_bias:
                    penalized_expanded += 1
                if state == task.goal_state:
                    solved_proof = path
                    break
                top_staged = active_staged[0] if active_staged else None
                for r in abduct_rules:
                    if evals >= eval_budget:
                        break
                    evals += 1
                    nxt = r.apply(state)
                    if nxt not in vis_abd:
                        vis_abd.add(nxt)
                        dist = _l1_dist(nxt, task.goal_state)
                        if top_staged is not None and r.requires_symbol is None and evals < eval_budget:
                            evals += 1
                            look_dist = _l1_dist(top_staged.apply(nxt), task.goal_state) + 1
                            if look_dist < dist:
                                dist = look_dist
                        trap = _trap_perturbation(nxt, task.heuristic_trap_bias)
                        prio_bonus = -0.8 if r.requires_symbol is not None else 0.0
                        heapq.heappush(
                            q_abd,
                            (depth + 1 + 0.55 * dist + trap + prio_bonus, depth + 1, nxt, path + (r.name,)),
                        )
            elif branch == "macro_tier2" and q_mac:
                _, depth, state, path = heapq.heappop(q_mac)
                nodes += 1
                if task.heuristic_trap_bias > 0.0 and _trap_perturbation(state, task.heuristic_trap_bias) > 0.5 * task.heuristic_trap_bias:
                    penalized_expanded += 1
                if state == task.goal_state:
                    solved_proof = path
                    break
                for r in macro_rules:
                    if evals >= eval_budget:
                        break
                    evals += 1
                    nxt = r.apply(state)
                    if nxt not in vis_mac:
                        vis_mac.add(nxt)
                        dist = _l1_dist(nxt, task.goal_state)
                        trap = _trap_perturbation(nxt, task.heuristic_trap_bias)
                        heapq.heappush(
                            q_mac,
                            (depth + 1 + 0.55 * dist + trap, depth + 1, nxt, path + (r.name,)),
                        )
            elif branch == "unbiased_probe" and q_unb:
                depth, _, state, path = heapq.heappop(q_unb)
                nodes += 1
                if task.heuristic_trap_bias > 0.0 and _trap_perturbation(state, task.heuristic_trap_bias) > 0.5 * task.heuristic_trap_bias:
                    penalized_expanded += 1
                if state == task.goal_state:
                    solved_proof = path
                    break
                for r in abduct_rules:
                    if evals >= eval_budget:
                        break
                    evals += 1
                    nxt = r.apply(state)
                    if nxt not in vis_unb:
                        vis_unb.add(nxt)
                        unb_seq += 1
                        heapq.heappush(
                            q_unb,
                            (depth + 1, unb_seq, nxt, path + (r.name,)),
                        )
            else:
                if not any(active_queues_abd.values()):
                    exhausted = True
                    break

        if solved_proof is None and not any(active_queues_abd.values()):
            exhausted = True

        verified_sound = False
        tier2_provisional_solved = False
        if solved_proof is not None:
            core_proof = self._expand_tier2_proof(solved_proof)
            cert_reply = ExternalReply(
                tag=ReplyTag.CERT,
                claim_id=task.task_id,
                claim_payload=claim_payload,
                proof_payload=core_proof,
            )
            # Tier-1 kernel admission strictly under immutable base signature Sigma_0!
            admit_res = verify_reply_discharges_task(
                self.firewall,
                cert_reply,
                expected_start=task.start_state,
                expected_goal=task.goal_state,
                dim=4,
            )
            verified_sound = bool(admit_res["discharges_task"])
            if not verified_sound and self.staged_signature:
                # Separately verify conditional Tier-2 provisional hypothesis WITHOUT entering kernel!
                prov_checker = make_kernel_checker(self._core_snapshot, self.staged_signature)
                if prov_checker(task.task_id, claim_payload, core_proof):
                    tier2_provisional_solved = True
                    used_syms = tuple(
                        sorted(
                            sym
                            for sym, sr in self.staged_signature.items()
                            if sr.name in core_proof
                        )
                    )
                    self.tier2_provisional_hypotheses[task.task_id] = {
                        "claim_payload": claim_payload,
                        "proof_payload": core_proof,
                        "assumptions": used_syms,
                        "signature_id": self.signature_id,
                        "tier1_kernel_admitted": False,
                    }

        assert nodes <= node_budget and evals <= eval_budget, (
            f"Hard budget overrun in TwoTierOpenLanguage.solve_abductive: "
            f"nodes={nodes}/{node_budget}, evals={evals}/{eval_budget}"
        )

        starved = (not (verified_sound or tier2_provisional_solved)) and (
            task.heuristic_trap_bias > 0.0
        ) and (penalized_expanded < max(2, nodes // 20))

        elapsed_ms = (time.perf_counter_ns() - t_start) / 1e6
        return TaskRunOutcome(
            task_id=task.task_id,
            solved=verified_sound,
            verified_sound=verified_sound,
            unsound_admitted=False,
            abductive_symbol_discovered=discovered_sym and (verified_sound or tier2_provisional_solved),
            starved=starved,
            nodes_expanded=nodes,
            child_evals=evals,
            wall_time_ms=elapsed_ms,
            effective_branching=len(self._core_snapshot) + len(active_staged) + len(self.tier2_macros),
            proof_length=len(solved_proof) if solved_proof is not None else 0,
            dispatch_ops=sched.dispatch_ops,
            tier2_provisional_solved=tier2_provisional_solved,
            exhausted=bool(exhausted and not (verified_sound or tier2_provisional_solved)),
            signature_id=self.signature_id,
        )


# ---------------------------------------------------------------------------
# Comparative Baselines for Head-to-Head Evaluation
# ---------------------------------------------------------------------------


class FixedDictionaryBestFirst:
    """(a) Fixed-Dictionary Best-First (`Aesop`-style) baseline.

    Operates strictly inside the fixed core signature `Sigma_0` with a single lightweight
    best-first priority queue (`heapq`). Zero macro learning, zero Tier-2 signature
    extension, minimal per-node dispatch overhead, and kernel-checked output.
    """

    def __init__(self, core_rules: Sequence[TypedRule]) -> None:
        self.core_rules = tuple(core_rules)
        self.rule_map = {r.name: r for r in core_rules}
        self.checker = make_kernel_checker(self.rule_map)

    def _run_best_first(
        self,
        task_id: str,
        start_state: ObligState,
        goal_state: ObligState,
        trap_bias: float,
        node_budget: int,
    ) -> TaskRunOutcome:
        t_start = time.perf_counter_ns()
        rules = self.core_rules
        eval_budget = node_budget * len(rules)
        q: list[tuple[float, int, ObligState, tuple[str, ...]]] = [(0.0, 0, start_state, ())]
        visited: set[ObligState] = {start_state}
        nodes = 0
        evals = 0
        solved_proof: tuple[str, ...] | None = None
        penalized_expanded = 0

        while q and nodes < node_budget and evals < eval_budget:
            score, depth, state, path = heapq.heappop(q)
            nodes += 1
            if trap_bias > 0.0 and _trap_perturbation(state, trap_bias) > 0.5 * trap_bias:
                penalized_expanded += 1
            if state == goal_state:
                solved_proof = path
                break
            for r in rules:
                if evals >= eval_budget:
                    break
                evals += 1
                nxt = r.apply(state)
                if nxt not in visited:
                    visited.add(nxt)
                    dist = _l1_dist(nxt, goal_state)
                    trap = _trap_perturbation(nxt, trap_bias)
                    heapq.heappush(
                        q,
                        (depth + 1 + 0.55 * dist + trap, depth + 1, nxt, path + (r.name,)),
                    )

        assert nodes <= node_budget and evals <= eval_budget

        verified = False
        if solved_proof is not None:
            verified = self.checker(
                task_id,
                {"start_state": start_state, "goal_state": goal_state},
                solved_proof,
            )

        # Tail-latency starvation: greedy best-first exhausts budget while starving penalized branches
        starved = (not verified) and (trap_bias > 0.0) and (penalized_expanded < max(2, nodes // 20))
        elapsed_ms = (time.perf_counter_ns() - t_start) / 1e6
        return TaskRunOutcome(
            task_id=task_id,
            solved=verified,
            verified_sound=verified,
            unsound_admitted=False,
            abductive_symbol_discovered=False,
            starved=starved,
            nodes_expanded=nodes,
            child_evals=evals,
            wall_time_ms=elapsed_ms,
            effective_branching=len(rules),
            proof_length=len(solved_proof) if solved_proof is not None else 0,
            dispatch_ops=nodes,
        )

    def solve_deductive(self, task: DeductiveTask, node_budget: int = 600) -> TaskRunOutcome:
        return self._run_best_first(
            task.task_id,
            task.start_state,
            task.goal_state,
            task.heuristic_trap_bias,
            node_budget,
        )

    def solve_abductive(self, task: AbductiveTask, node_budget: int = 450) -> TaskRunOutcome:
        return self._run_best_first(
            task.task_id,
            task.start_state,
            task.goal_state,
            task.heuristic_trap_bias,
            node_budget,
        )


class NaiveUnboundedMacroLearner:
    """(b) Naive Unbounded Macro-Learning (Ungated & Untagged) baseline.

    Adds every observed sub-pattern and distractor macro unconditionally into a single
    flat search dictionary (inducing genuine depth-vs.-branching blowup) and lacks the
    4-tag reply firewall (accepting untagged `hint`/`obs` claims without trusted
    kernel certification).
    """

    def __init__(self, core_rules: Sequence[TypedRule]) -> None:
        self.core_rules = {r.name: r for r in core_rules}
        self.flat_rules: list[TypedRule] = list(core_rules)
        self.seen_names: set[str] = set(self.core_rules.keys())
        self.checker = make_kernel_checker(self.core_rules)

    def _add_unbounded_macros(self, motifs: Sequence[tuple[str, ...]]) -> None:
        for motif in motifs:
            if len(motif) < 2:
                continue
            name = "U_" + "_".join(motif)
            if name in self.seen_names:
                continue
            if all(s in self.core_rules for s in motif):
                self.seen_names.add(name)
                self.flat_rules.append(
                    compose_rules(name, [self.core_rules[s] for s in motif], tier=2)
                )

    def solve_deductive(self, task: DeductiveTask, node_budget: int = 600) -> TaskRunOutcome:
        t_start = time.perf_counter_ns()
        claim_payload = {
            "start_state": task.start_state,
            "goal_state": task.goal_state,
        }

        # Untagged baseline flaw: accepts unverified `hint` / forged `cert` replies directly
        for reply in task.oracle_replies:
            if reply.tag in (ReplyTag.HINT, ReplyTag.CERT) and reply.proof_payload is not None:
                is_sound = self.checker(task.task_id, claim_payload, reply.proof_payload)
                if not task.shallow_fixed_sig:
                    self._add_unbounded_macros((task.macro_motif,) + task.distractor_motifs)
                elapsed_ms = (time.perf_counter_ns() - t_start) / 1e6
                return TaskRunOutcome(
                    task_id=task.task_id,
                    solved=is_sound,
                    verified_sound=is_sound,
                    unsound_admitted=not is_sound,
                    abductive_symbol_discovered=False,
                    starved=False,
                    nodes_expanded=1,
                    child_evals=1,
                    wall_time_ms=elapsed_ms,
                    effective_branching=len(self.flat_rules),
                    proof_length=len(reply.proof_payload) if isinstance(reply.proof_payload, (list, tuple)) else 1,
                    dispatch_ops=1,
                )

        q: list[tuple[float, int, ObligState, tuple[str, ...]]] = [(0.0, 0, task.start_state, ())]
        visited: set[ObligState] = {task.start_state}
        nodes = 0
        evals = 0
        eval_budget = node_budget * len(self.core_rules)
        solved_proof: tuple[str, ...] | None = None
        penalized_expanded = 0

        while q and nodes < node_budget and evals < eval_budget:
            _, depth, state, path = heapq.heappop(q)
            nodes += 1
            if task.heuristic_trap_bias > 0.0 and _trap_perturbation(state, task.heuristic_trap_bias) > 0.5 * task.heuristic_trap_bias:
                penalized_expanded += 1
            if state == task.goal_state:
                solved_proof = path
                break
            for r in self.flat_rules:
                if evals >= eval_budget:
                    break
                evals += 1
                nxt = r.apply(state)
                if nxt not in visited:
                    visited.add(nxt)
                    dist = _l1_dist(nxt, task.goal_state)
                    trap = _trap_perturbation(nxt, task.heuristic_trap_bias)
                    heapq.heappush(
                        q,
                        (depth + 1 + 0.55 * dist + trap, depth + 1, nxt, path + (r.name,)),
                    )

        assert nodes <= node_budget and evals <= eval_budget

        if not task.shallow_fixed_sig:
            self._add_unbounded_macros((task.macro_motif,) + task.distractor_motifs)

        verified = False
        if solved_proof is not None:
            expanded: list[str] = []
            rule_lookup = {r.name: r for r in self.flat_rules}
            for s in solved_proof:
                r = rule_lookup[s]
                if r.tier == 2 and r.expansion:
                    expanded.extend(r.expansion)
                else:
                    expanded.append(s)
            verified = self.checker(task.task_id, claim_payload, tuple(expanded))

        starved = (not verified) and (task.heuristic_trap_bias > 0.0) and (penalized_expanded < max(2, nodes // 20))
        elapsed_ms = (time.perf_counter_ns() - t_start) / 1e6
        return TaskRunOutcome(
            task_id=task.task_id,
            solved=verified,
            verified_sound=verified,
            unsound_admitted=False,
            abductive_symbol_discovered=False,
            starved=starved,
            nodes_expanded=nodes,
            child_evals=evals,
            wall_time_ms=elapsed_ms,
            effective_branching=len(self.flat_rules),
            proof_length=len(solved_proof) if solved_proof is not None else 0,
            dispatch_ops=evals,
        )

    def solve_abductive(self, task: AbductiveTask, node_budget: int = 450) -> TaskRunOutcome:
        t_start = time.perf_counter_ns()
        claim_payload = {
            "start_state": task.start_state,
            "goal_state": task.goal_state,
        }

        # Untagged baseline flaw: admits unverified `hint` / raw `obs` shortcut claims without cert check
        for reply in task.distractor_replies:
            if reply.tag in (ReplyTag.HINT, ReplyTag.OBS) and reply.proof_payload is not None:
                is_sound = self.checker(task.task_id, claim_payload, reply.proof_payload)
                elapsed_ms = (time.perf_counter_ns() - t_start) / 1e6
                return TaskRunOutcome(
                    task_id=task.task_id,
                    solved=is_sound,
                    verified_sound=is_sound,
                    unsound_admitted=not is_sound,
                    abductive_symbol_discovered=False,
                    starved=False,
                    nodes_expanded=1,
                    child_evals=1,
                    wall_time_ms=elapsed_ms,
                    effective_branching=len(self.flat_rules),
                    proof_length=len(reply.proof_payload) if isinstance(reply.proof_payload, (list, tuple)) else 1,
                    dispatch_ops=1,
                )

        discovered_sym = False
        ext_map: dict[str, TypedRule] = {}
        for reply in task.obs_stream:
            if isinstance(reply.obs_payload, dict):
                rule = reply.obs_payload.get("candidate_rule")
                sym = reply.obs_payload.get("symbol")
                if isinstance(rule, TypedRule) and isinstance(sym, str):
                    ext_map[sym] = rule
                    if rule.name not in self.seen_names:
                        self.seen_names.add(rule.name)
                        self.flat_rules.append(rule)
                    # P17-6 fix: credit discovered_sym whenever sym is staged, not only on first encounter!
                    if sym == task.latent_symbol_name:
                        discovered_sym = True

        checker_ext = make_kernel_checker(self.core_rules, ext_map)
        q: list[tuple[float, int, ObligState, tuple[str, ...]]] = [(0.0, 0, task.start_state, ())]
        visited: set[ObligState] = {task.start_state}
        nodes = 0
        evals = 0
        eval_budget = node_budget * len(self.core_rules)
        solved_proof: tuple[str, ...] | None = None
        penalized_expanded = 0

        while q and nodes < node_budget and evals < eval_budget:
            _, depth, state, path = heapq.heappop(q)
            nodes += 1
            if task.heuristic_trap_bias > 0.0 and _trap_perturbation(state, task.heuristic_trap_bias) > 0.5 * task.heuristic_trap_bias:
                penalized_expanded += 1
            if state == task.goal_state:
                solved_proof = path
                break
            for r in self.flat_rules:
                if evals >= eval_budget:
                    break
                evals += 1
                nxt = r.apply(state)
                if nxt not in visited:
                    visited.add(nxt)
                    dist = _l1_dist(nxt, task.goal_state)
                    trap = _trap_perturbation(nxt, task.heuristic_trap_bias)
                    heapq.heappush(
                        q,
                        (depth + 1 + 0.55 * dist + trap, depth + 1, nxt, path + (r.name,)),
                    )

        assert nodes <= node_budget and evals <= eval_budget

        verified_tier1 = False
        provisional_tier2 = False
        if solved_proof is not None:
            expanded: list[str] = []
            rule_lookup = {r.name: r for r in self.flat_rules}
            for s in solved_proof:
                r = rule_lookup[s]
                if r.tier == 2 and r.expansion:
                    expanded.extend(r.expansion)
                else:
                    expanded.append(s)
            verified_tier1 = self.checker(task.task_id, claim_payload, tuple(expanded))
            if not verified_tier1 and ext_map:
                provisional_tier2 = checker_ext(task.task_id, claim_payload, tuple(expanded))

        starved = (not (verified_tier1 or provisional_tier2)) and (task.heuristic_trap_bias > 0.0) and (
            penalized_expanded < max(2, nodes // 20)
        )
        elapsed_ms = (time.perf_counter_ns() - t_start) / 1e6
        return TaskRunOutcome(
            task_id=task.task_id,
            solved=verified_tier1,
            verified_sound=verified_tier1,
            unsound_admitted=False,
            abductive_symbol_discovered=discovered_sym and (verified_tier1 or provisional_tier2),
            starved=starved,
            nodes_expanded=nodes,
            child_evals=evals,
            wall_time_ms=elapsed_ms,
            effective_branching=len(self.flat_rules),
            proof_length=len(solved_proof) if solved_proof is not None else 0,
            dispatch_ops=evals,
            tier2_provisional_solved=provisional_tier2,
        )


class RetrievalOnlyBaseline:
    """(c) Retrieval-Only Baseline.

    Retrieves previously verified proof templates (keyed by signed displacement signature)
    and attempts at most 2-step local Tier-1 repair, always checked by the trusted kernel
    (`0.0%` unsound admission). Performs zero deep compositional search and zero staged
    signature extension.
    """

    def __init__(self, core_rules: Sequence[TypedRule]) -> None:
        self.core_rules = tuple(core_rules)
        self.rule_map = {r.name: r for r in core_rules}
        self.checker = make_kernel_checker(self.rule_map)
        self.template_library: list[tuple[ObligState, tuple[str, ...]]] = []

    def seed_template(self, delta: ObligState, steps: tuple[str, ...]) -> None:
        self.template_library.append((delta, steps))

    def _retrieve_and_repair(
        self,
        task_id: str,
        start_state: ObligState,
        goal_state: ObligState,
        node_budget: int,
    ) -> TaskRunOutcome:
        t_start = time.perf_counter_ns()
        target_delta = (
            goal_state[0] - start_state[0],
            goal_state[1] - start_state[1],
            goal_state[2] - start_state[2],
            goal_state[3] - start_state[3],
        )
        nodes = 0
        evals = 0
        eval_budget = node_budget * len(self.core_rules)
        solved_proof: tuple[str, ...] | None = None

        # Rank cached templates by L1 similarity to target displacement + empty base template
        ranked: list[tuple[int, tuple[str, ...]]] = [(0, ())]
        for delta, steps in self.template_library:
            ranked.append((_l1_dist(delta, target_delta), steps))
        ranked.sort(key=lambda item: item[0])

        for _, base_steps in ranked[:12]:
            if nodes >= node_budget or evals >= eval_budget or solved_proof is not None:
                break
            nodes += 1
            base_state = apply_step_sequence(start_state, base_steps, self.rule_map)
            if base_state == goal_state:
                solved_proof = base_steps
                break
            # Up to 2-step local repair in Tier-1 core
            for r1 in self.core_rules:
                if evals >= eval_budget:
                    break
                evals += 1
                s1 = r1.apply(base_state)
                if s1 == goal_state:
                    solved_proof = base_steps + (r1.name,)
                    break
                for r2 in self.core_rules:
                    if evals >= eval_budget:
                        break
                    evals += 1
                    if r2.apply(s1) == goal_state:
                        solved_proof = base_steps + (r1.name, r2.name)
                        break
                if solved_proof is not None or evals >= eval_budget:
                    break

        assert nodes <= node_budget and evals <= eval_budget

        verified = False
        if solved_proof is not None:
            verified = self.checker(
                task_id,
                {"start_state": start_state, "goal_state": goal_state},
                solved_proof,
            )
            if verified and len(self.template_library) < 64:
                self.template_library.append((target_delta, solved_proof))

        elapsed_ms = (time.perf_counter_ns() - t_start) / 1e6
        return TaskRunOutcome(
            task_id=task_id,
            solved=verified,
            verified_sound=verified,
            unsound_admitted=False,
            abductive_symbol_discovered=False,
            starved=False,
            nodes_expanded=nodes,
            child_evals=evals,
            wall_time_ms=elapsed_ms,
            effective_branching=len(self.core_rules),
            proof_length=len(solved_proof) if solved_proof is not None else 0,
            dispatch_ops=nodes,
        )

    def solve_deductive(self, task: DeductiveTask, node_budget: int = 600) -> TaskRunOutcome:
        return self._retrieve_and_repair(task.task_id, task.start_state, task.goal_state, node_budget)

    def solve_abductive(self, task: AbductiveTask, node_budget: int = 450) -> TaskRunOutcome:
        return self._retrieve_and_repair(task.task_id, task.start_state, task.goal_state, node_budget)


# ---------------------------------------------------------------------------
# Pillar 6: Phase-IV Deepening Helpers (Hash-Consed DAG, Hyperperiod Dispatch,
#           2D Phase Diagram, and General-n B_n (x) Z^n Five-Architecture Suite)
# ---------------------------------------------------------------------------


def hash_consed_dag_vs_tree(k: int) -> dict[str, Any]:
    """Compare exact hash-consed DAG storage footprint (`2k + 1` cells: 1 atom cell + 2 child
    pointer slots per pair) against vertex-only DAG count (`k + 1`) and unshared tree AST volume
    (`2^{k+1} - 1`), mirroring Lean Theorem `hash_consed_dag_vs_tree_ast_separation`.
    """
    if k < 0:
        raise ValueError(f"Stage count k must be nonnegative, got {k}")
    dag_vertices = k + 1
    hash_consed_cells = 2 * k + 1
    expanded_leaves = 1 << k
    tree_ast_nodes = (1 << (k + 1)) - 1
    return {
        "stages": k,
        "dag_vertices": dag_vertices,
        "hash_consed_cells": hash_consed_cells,
        "expanded_leaves": expanded_leaves,
        "tree_ast_nodes": tree_ast_nodes,
        "ast_vs_hash_consed_ratio": tree_ast_nodes / hash_consed_cells,
        "strict_compression": hash_consed_cells < tree_ast_nodes,
    }


def kraft_hyperperiod_dispatch_stats(code_lengths: Sequence[int]) -> dict[str, Any]:
    """Compute exact binary-trie dispatch overhead over one hyperperiod `[0, 2^M)`,
    mirroring Lean Theorem `kraft_trie_dispatch_cost_bounded`.
    """
    if not code_lengths:
        return {
            "max_len": 0,
            "hyperperiod": 1,
            "worst_case_steps_per_tick": 1,
            "total_active_steps": 0,
            "mean_active_steps_exact": "0",
            "mean_active_steps_float": 0.0,
            "kraft_mass_exact": "0",
            "kraft_feasible": True,
        }
    max_len = max(code_lengths)
    hyperperiod = 1 << max_len
    kraft_mass = sum((Fraction(1, 1 << l) for l in code_lengths), Fraction(0, 1))
    total_active_steps = sum((1 << (max_len - l)) * (l + 1) for l in code_lengths)
    mean_exact = sum((Fraction(l + 1, 1 << l) for l in code_lengths), Fraction(0, 1))
    assert Fraction(total_active_steps, hyperperiod) == mean_exact
    return {
        "max_len": max_len,
        "hyperperiod": hyperperiod,
        "worst_case_steps_per_tick": max_len + 1,
        "total_active_steps": total_active_steps,
        "mean_active_steps_exact": str(mean_exact),
        "mean_active_steps_float": float(mean_exact),
        "kraft_mass_exact": str(kraft_mass),
        "kraft_feasible": kraft_mass <= Fraction(1, 1),
    }


def compute_depth_branching_phase_grid(
    b_base: int,
    d_base: int,
    delta_b_values: Sequence[int],
    delta_d_values: Sequence[int],
) -> dict[str, Any]:
    """Compute the exact 2D `(delta_b, delta_d)` depth-vs.-branching phase diagram,
    evaluating Lean Theorem `depth_branching_crossover_iff` at every grid point.
    """
    base_vol = tree_search_volume(b_base, d_base)
    grid_rows: list[list[dict[str, Any]]] = []
    contour_points: list[dict[str, float]] = []

    for db in delta_b_values:
        b_new = b_base + db
        # Continuous break-even depth solving (b_new^(d'+1) - 1)/(b_new - 1) = base_vol
        rhs = base_vol * (b_new - 1) + 1
        d_be_cont = (math.log(rhs) / math.log(b_new)) - 1.0 if b_new >= 2 else float(base_vol - 1)
        contour_points.append(
            {
                "delta_b": float(db),
                "b_new": float(b_new),
                "delta_d_breakeven": float(d_base - d_be_cont),
                "d_new_breakeven": float(d_be_cont),
            }
        )

    for dd in delta_d_values:
        d_new = max(1, d_base - dd)
        row: list[dict[str, Any]] = []
        for db in delta_b_values:
            b_new = b_base + db
            new_vol = tree_search_volume(b_new, d_new)
            ratio = new_vol / base_vol
            # Exact Lean cross-product check (Theorem `depth_branching_crossover_iff`)
            lhs_cross = (b_new - 1) * (pow(b_base, d_base + 1) - 1)
            rhs_cross = (b_base - 1) * (pow(b_new, d_new + 1) - 1)
            assert (base_vol < new_vol) == (lhs_cross < rhs_cross)
            row.append(
                {
                    "delta_b": db,
                    "delta_d": dd,
                    "b_new": b_new,
                    "d_new": d_new,
                    "nodes_base": base_vol,
                    "nodes_new": new_vol,
                    "ratio": ratio,
                    "log10_ratio": math.log10(ratio),
                    "regime": "compression" if new_vol < base_vol else ("neutral" if new_vol == base_vol else "bloat_trap"),
                }
            )
        grid_rows.append(row)

    return {
        "b_base": b_base,
        "d_base": d_base,
        "nodes_base": base_vol,
        "delta_b_values": list(delta_b_values),
        "delta_d_values": list(delta_d_values),
        "grid": grid_rows,
        "analytical_crossover_contour": contour_points,
    }


ObligStateN = tuple[int, ...]


@dataclass(frozen=True)
class HyperRuleN:
    """General `n`-dimensional typed non-commutative operator in `B_n (x) Z^n`.

    Applies `out[i] = signs[i] * state[perm[i]] + shift[i]` for `i in 0..dim-1`.
    Enforces bijective coordinate selector `set(perm) == set(range(dim))`.
    """

    name: str
    dim: int
    perm: tuple[int, ...]
    signs: tuple[int, ...]
    shift: tuple[int, ...]
    tier: int = 1
    expansion: tuple[str, ...] = ()
    requires_symbol: str | None = None

    def __post_init__(self) -> None:
        _validate_hyper_affine_fields(self.name, self.dim, self.perm, self.signs, self.shift)

    def apply(self, state: ObligStateN) -> ObligStateN:
        p = self.perm
        g = self.signs
        v = self.shift
        return tuple(g[i] * state[p[i]] + v[i] for i in range(self.dim))

    def inverse(self, name: str | None = None) -> HyperRuleN:
        """Exact group inverse in `B_n (x) Z^n`."""
        inv_perm = [0] * self.dim
        inv_signs = [1] * self.dim
        inv_shift = [0] * self.dim
        for i in range(self.dim):
            j = self.perm[i]
            inv_perm[j] = i
            inv_signs[j] = self.signs[i]
            inv_shift[j] = -self.signs[i] * self.shift[i]
        return HyperRuleN(
            name=name or f"inv_{self.name}",
            dim=self.dim,
            perm=tuple(inv_perm),
            signs=tuple(inv_signs),
            shift=tuple(inv_shift),
            tier=self.tier,
            requires_symbol=self.requires_symbol,
        )


def compose_rules_n(name: str, rules: Sequence[HyperRuleN], tier: int = 2) -> HyperRuleN:
    """Exact algebraic composition of rules in `B_n (x) Z^n` (`rules[0]`, then `rules[1]`, ...)."""
    if not rules:
        raise ValueError("compose_rules_n requires at least one rule")
    dim = rules[0].dim
    perm = tuple(range(dim))
    signs = tuple(1 for _ in range(dim))
    shift = tuple(0 for _ in range(dim))
    for r in rules:
        if r.dim != dim:
            raise ValueError(f"Dimension mismatch: {r.dim} != {dim}")
        perm = tuple(perm[r.perm[i]] for i in range(dim))
        signs = tuple(r.signs[i] * signs[r.perm[i]] for i in range(dim))
        shift = tuple(r.signs[i] * shift[r.perm[i]] + r.shift[i] for i in range(dim))
    return HyperRuleN(
        name=name,
        dim=dim,
        perm=perm,
        signs=signs,
        shift=shift,
        tier=tier,
        expansion=tuple(r.name for r in rules),
    )


def apply_step_sequence_n(
    start: ObligStateN,
    steps: Sequence[str],
    rule_map: Mapping[str, HyperRuleN],
) -> ObligStateN:
    st = start
    for name in steps:
        st = rule_map[name].apply(st)
    return st


def build_core_signature_n(dim: int) -> tuple[HyperRuleN, ...]:
    """Build a `(dim + 2)`-rule positive-sign non-commutative Tier-1 core signature in `B_n (x) Z^n`.

    Every core rule has strictly positive signs `(+1, ..., +1)`, guaranteeing by Lean Theorem
    `hyperoctahedral_positive_core_unreachability` that negative-sign coordinate reflections
    are algebraically unreachable inside `Sigma_0(n)`.
    """
    if dim < 2:
        raise ValueError(f"Dimension must be >= 2, got {dim}")
    ident_perm = tuple(range(dim))
    pos_signs = tuple(1 for _ in range(dim))
    rules: list[HyperRuleN] = []
    for i in range(dim):
        sh = tuple(1 if j == i else 0 for j in range(dim))
        rules.append(HyperRuleN(f"c{i}_inc{i}", dim, ident_perm, pos_signs, sh, tier=1))

    # Non-commutative cyclic rotation on leading coordinates + coupled shift
    if dim == 2:
        rot_perm = (1, 0)
        rot_shift = (1, -1)
        swap_perm = (1, 0)
        swap_shift = (-1, 1)
    else:
        rot_perm = (1, 2, 0) + tuple(range(3, dim))
        rot_shift = (1, 0, -1) + tuple(0 for _ in range(3, dim))
        swap_perm = tuple(range(dim - 2)) + (dim - 1, dim - 2)
        swap_shift = tuple(0 for _ in range(dim - 3)) + (-1, 0, 1) if dim >= 3 else (-1, 1)

    rules.append(HyperRuleN(f"c{dim}_rot", dim, rot_perm, pos_signs, rot_shift, tier=1))
    rules.append(HyperRuleN(f"c{dim + 1}_swap", dim, swap_perm, pos_signs, swap_shift, tier=1))
    return tuple(rules)


def _l1_dist_n(a: ObligStateN, b: ObligStateN) -> int:
    return sum(abs(x - y) for x, y in zip(a, b))


def _trap_perturbation_n(state: ObligStateN, trap_bias: float) -> float:
    if trap_bias <= 0.0:
        return 0.0
    primes = (13, 31, 47, 61, 79, 97, 113, 131)
    h = sum(val * primes[idx % len(primes)] for idx, val in enumerate(state))
    return trap_bias * math.sin(h * 0.73)


def make_kernel_checker_n(
    dim: int,
    base_rules: Mapping[str, HyperRuleN],
    approved_signature_extensions: Mapping[str, HyperRuleN] | None = None,
) -> Callable[[str, Any, Any], bool]:
    """Deterministic trusted kernel checker for general-`n` `B_n (x) Z^n` derivations.

    Snapshots `base_rules` and `approved_signature_extensions` into immutable
    `MappingProxyType` copies at creation time.
    """
    frozen_base: Mapping[str, HyperRuleN] = MappingProxyType(dict(base_rules))
    ext: Mapping[str, HyperRuleN] = MappingProxyType(dict(approved_signature_extensions or {}))

    def _expand(rule: HyperRuleN) -> tuple[HyperRuleN, ...] | None:
        if rule.tier == 1:
            return (rule,)
        if rule.requires_symbol is not None:
            if rule.requires_symbol in ext and ext[rule.requires_symbol] == rule:
                return (rule,)
            return None
        if not rule.expansion:
            return None
        out: list[HyperRuleN] = []
        for s in rule.expansion:
            base = frozen_base.get(s)
            if base is None:
                return None
            out.append(base)
        return tuple(out)

    def checker(claim_id: str, claim_payload: Any, proof_payload: Any) -> bool:
        if not isinstance(proof_payload, (tuple, list)):
            return False
        frozen = _validate_and_freeze_claim_payload(claim_payload, dim)
        if frozen is None:
            return False
        state: ObligStateN = frozen["start_state"]
        goal: ObligStateN = frozen["goal_state"]
        for step_name in proof_payload:
            if not isinstance(step_name, str):
                return False
            rule = frozen_base.get(step_name)
            if rule is None:
                for sym_rule in ext.values():
                    if sym_rule.name == step_name:
                        rule = sym_rule
                        break
            if rule is None:
                return False
            expanded = _expand(rule)
            if expanded is None:
                return False
            for r in expanded:
                state = r.apply(state)
                if not _is_exact_int_state(state, dim):
                    return False
        return state == goal

    return checker


@dataclass(frozen=True)
class GeneralizedTaskN:
    """Unified deductive or abductive task in `B_n (x) Z^n` with configurable adversarial oracle packets."""

    task_id: str
    dim: int
    kind: str  # "deductive" or "abductive"
    start_state: ObligStateN
    goal_state: ObligStateN
    core_rules: tuple[HyperRuleN, ...]
    true_steps: tuple[str, ...]
    macro_motif: tuple[str, ...] = ()
    distractor_motifs: tuple[tuple[str, ...], ...] = ()
    requires_new_symbol: bool = False
    latent_symbol_name: str = ""
    latent_rule: HyperRuleN | None = None
    heuristic_trap_bias: float = 0.0
    oracle_replies: tuple[ExternalReply, ...] = ()
    shallow_fixed_sig: bool = False


class FixedDictAesopSearchN:
    """Architecture 1: Fixed-Dictionary Aesop-Style Best-First Search in `B_n (x) Z^n`."""

    def __init__(self, dim: int, core_rules: Sequence[HyperRuleN]) -> None:
        self.dim = dim
        self.core_rules = tuple(core_rules)
        self.rule_map = {r.name: r for r in core_rules}
        self.checker = make_kernel_checker_n(dim, self.rule_map)

    def solve(self, task: GeneralizedTaskN, node_budget: int = 500) -> TaskRunOutcome:
        t_start = time.perf_counter_ns()
        rules = self.core_rules
        eval_budget = node_budget * len(rules)
        q: list[tuple[float, int, ObligStateN, tuple[str, ...]]] = [(0.0, 0, task.start_state, ())]
        visited: set[ObligStateN] = {task.start_state}
        nodes = 0
        evals = 0
        penalized_expanded = 0
        solved_proof: tuple[str, ...] | None = None

        while q and nodes < node_budget and evals < eval_budget:
            _, depth, state, path = heapq.heappop(q)
            nodes += 1
            if task.heuristic_trap_bias > 0.0 and _trap_perturbation_n(state, task.heuristic_trap_bias) > 0.5 * task.heuristic_trap_bias:
                penalized_expanded += 1
            if state == task.goal_state:
                solved_proof = path
                break
            for r in rules:
                if evals >= eval_budget:
                    break
                evals += 1
                nxt = r.apply(state)
                if nxt not in visited:
                    visited.add(nxt)
                    dist = _l1_dist_n(nxt, task.goal_state)
                    trap = _trap_perturbation_n(nxt, task.heuristic_trap_bias)
                    heapq.heappush(
                        q,
                        (depth + 1 + 0.55 * dist + trap, depth + 1, nxt, path + (r.name,)),
                    )

        assert nodes <= node_budget and evals <= eval_budget

        verified = False
        if solved_proof is not None:
            verified = self.checker(
                task.task_id,
                {"start_state": task.start_state, "goal_state": task.goal_state},
                solved_proof,
            )
        starved = (not verified) and (task.heuristic_trap_bias > 0.0) and (penalized_expanded < max(2, nodes // 20))
        elapsed_ms = (time.perf_counter_ns() - t_start) / 1e6
        return TaskRunOutcome(
            task_id=task.task_id,
            solved=verified,
            verified_sound=verified,
            unsound_admitted=False,
            abductive_symbol_discovered=False,
            starved=starved,
            nodes_expanded=nodes,
            child_evals=evals,
            wall_time_ms=elapsed_ms,
            effective_branching=len(rules),
            proof_length=len(solved_proof) if solved_proof is not None else 0,
            dispatch_ops=nodes,
        )


class NaiveUnboundedMacroSearchN:
    """Architecture 2: Unbounded Naive Macro Expansion in `B_n (x) Z^n`.

    Kernel-checked (isolating branching bloat cleanly from unfirewalled forgery), adding every
    observed motif, distractor macro, and uncorroborated `obs` rule unconditionally into one flat
    greedy priority queue.
    """

    def __init__(self, dim: int, core_rules: Sequence[HyperRuleN]) -> None:
        self.dim = dim
        self.core_rules = {r.name: r for r in core_rules}
        self.flat_rules: list[HyperRuleN] = list(core_rules)
        self.seen_names: set[str] = set(self.core_rules.keys())
        self.staged_ext: dict[str, HyperRuleN] = {}

    def _add_flat_motifs(self, motifs: Sequence[tuple[str, ...]]) -> None:
        for motif in motifs:
            if len(motif) < 2:
                continue
            name = "U_" + "_".join(motif)
            if name in self.seen_names:
                continue
            if all(s in self.core_rules for s in motif):
                self.seen_names.add(name)
                self.flat_rules.append(compose_rules_n(name, [self.core_rules[s] for s in motif], tier=2))

    def solve(self, task: GeneralizedTaskN, node_budget: int = 500) -> TaskRunOutcome:
        t_start = time.perf_counter_ns()
        discovered_sym = False
        # Inject all observed candidate rules flatly without corroboration filtering
        for reply in task.oracle_replies:
            if reply.tag is ReplyTag.OBS and isinstance(reply.obs_payload, dict):
                rule = reply.obs_payload.get("candidate_rule")
                sym = reply.obs_payload.get("symbol")
                if isinstance(rule, HyperRuleN) and isinstance(sym, str):
                    self.staged_ext[sym] = rule
                    if rule.name not in self.seen_names:
                        self.seen_names.add(rule.name)
                        self.flat_rules.append(rule)
                    if sym == task.latent_symbol_name:
                        discovered_sym = True

        checker = make_kernel_checker_n(self.dim, self.core_rules, self.staged_ext)
        q: list[tuple[float, int, ObligStateN, tuple[str, ...]]] = [(0.0, 0, task.start_state, ())]
        visited: set[ObligStateN] = {task.start_state}
        nodes = 0
        evals = 0
        eval_budget = node_budget * len(self.core_rules)
        penalized_expanded = 0
        solved_proof: tuple[str, ...] | None = None

        while q and nodes < node_budget and evals < eval_budget:
            _, depth, state, path = heapq.heappop(q)
            nodes += 1
            if task.heuristic_trap_bias > 0.0 and _trap_perturbation_n(state, task.heuristic_trap_bias) > 0.5 * task.heuristic_trap_bias:
                penalized_expanded += 1
            if state == task.goal_state:
                solved_proof = path
                break
            for r in self.flat_rules:
                if evals >= eval_budget:
                    break
                evals += 1
                nxt = r.apply(state)
                if nxt not in visited:
                    visited.add(nxt)
                    dist = _l1_dist_n(nxt, task.goal_state)
                    trap = _trap_perturbation_n(nxt, task.heuristic_trap_bias)
                    heapq.heappush(
                        q,
                        (depth + 1 + 0.55 * dist + trap, depth + 1, nxt, path + (r.name,)),
                    )

        assert nodes <= node_budget and evals <= eval_budget

        if not task.shallow_fixed_sig and (task.macro_motif or task.distractor_motifs):
            self._add_flat_motifs((task.macro_motif,) + task.distractor_motifs)

        verified_tier1 = False
        provisional_tier2 = False
        base_checker = make_kernel_checker_n(self.dim, self.core_rules)
        if solved_proof is not None:
            expanded: list[str] = []
            rlookup = {r.name: r for r in self.flat_rules}
            for s in solved_proof:
                r = rlookup[s]
                if r.tier == 2 and r.expansion:
                    expanded.extend(r.expansion)
                else:
                    expanded.append(s)
            verified_tier1 = base_checker(
                task.task_id,
                {"start_state": task.start_state, "goal_state": task.goal_state},
                tuple(expanded),
            )
            if not verified_tier1 and self.staged_ext:
                provisional_tier2 = checker(
                    task.task_id,
                    {"start_state": task.start_state, "goal_state": task.goal_state},
                    tuple(expanded),
                )

        starved = (not (verified_tier1 or provisional_tier2)) and (task.heuristic_trap_bias > 0.0) and (
            penalized_expanded < max(2, nodes // 20)
        )
        elapsed_ms = (time.perf_counter_ns() - t_start) / 1e6
        return TaskRunOutcome(
            task_id=task.task_id,
            solved=verified_tier1,
            verified_sound=verified_tier1,
            unsound_admitted=False,
            abductive_symbol_discovered=discovered_sym and (verified_tier1 or provisional_tier2) and task.requires_new_symbol,
            starved=starved,
            nodes_expanded=nodes,
            child_evals=evals,
            wall_time_ms=elapsed_ms,
            effective_branching=len(self.flat_rules),
            proof_length=len(solved_proof) if solved_proof is not None else 0,
            dispatch_ops=evals,
            tier2_provisional_solved=provisional_tier2,
        )


class UnfirewalledOracleTrustingSearchN:
    """Architecture 3: Unfirewalled Oracle-Trusting Search in `B_n (x) Z^n`.

    Directly trusts external `hint`, `cert`, and `obs` proof shortcuts without passing through
    the strict four-tag kernel firewall, exposing silent unsound kernel admissions proportional
    to external oracle poisoning rate `p_poison`.
    """

    def __init__(self, dim: int, core_rules: Sequence[HyperRuleN]) -> None:
        self.dim = dim
        self.core_rules = {r.name: r for r in core_rules}
        self.staged_ext: dict[str, HyperRuleN] = {}

    def solve(self, task: GeneralizedTaskN, node_budget: int = 500) -> TaskRunOutcome:
        t_start = time.perf_counter_ns()
        claim_payload = {"start_state": task.start_state, "goal_state": task.goal_state}
        discovered_sym = False

        # Collect any candidate rules from obs first so true checker knows legitimate symbols
        for reply in task.oracle_replies:
            if reply.tag is ReplyTag.OBS and isinstance(reply.obs_payload, dict):
                rule = reply.obs_payload.get("candidate_rule")
                sym = reply.obs_payload.get("symbol")
                if isinstance(rule, HyperRuleN) and isinstance(sym, str) and not reply.obs_payload.get("is_poisoned", False):
                    self.staged_ext[sym] = rule
                    if sym == task.latent_symbol_name:
                        discovered_sym = True

        base_checker = make_kernel_checker_n(self.dim, self.core_rules)
        ground_truth_checker = make_kernel_checker_n(self.dim, self.core_rules, self.staged_ext)

        # UNFIREWALLED FLAW: blindly trusts the first incoming proof payload from HINT / CERT / OBS!
        for reply in task.oracle_replies:
            if reply.tag in (ReplyTag.HINT, ReplyTag.CERT, ReplyTag.OBS) and reply.proof_payload is not None:
                is_tier1_sound = base_checker(task.task_id, claim_payload, reply.proof_payload)
                is_prov_sound = (not is_tier1_sound) and ground_truth_checker(
                    task.task_id, claim_payload, reply.proof_payload
                )
                elapsed_ms = (time.perf_counter_ns() - t_start) / 1e6
                return TaskRunOutcome(
                    task_id=task.task_id,
                    solved=is_tier1_sound,
                    verified_sound=is_tier1_sound,
                    unsound_admitted=not is_tier1_sound,
                    abductive_symbol_discovered=discovered_sym and (is_tier1_sound or is_prov_sound) and task.requires_new_symbol,
                    starved=False,
                    nodes_expanded=1,
                    child_evals=1,
                    wall_time_ms=elapsed_ms,
                    effective_branching=len(self.core_rules) + len(self.staged_ext),
                    proof_length=len(reply.proof_payload) if isinstance(reply.proof_payload, (list, tuple)) else 1,
                    dispatch_ops=1,
                    tier2_provisional_solved=is_prov_sound,
                )

        # Fallback to single-heap search over core + staged rules
        rules = list(self.staged_ext.values())[-2:] + list(self.core_rules.values())
        eval_budget = node_budget * len(self.core_rules)
        q: list[tuple[float, int, ObligStateN, tuple[str, ...]]] = [(0.0, 0, task.start_state, ())]
        visited: set[ObligStateN] = {task.start_state}
        nodes = 0
        evals = 0
        penalized_expanded = 0
        solved_proof: tuple[str, ...] | None = None

        while q and nodes < node_budget and evals < eval_budget:
            _, depth, state, path = heapq.heappop(q)
            nodes += 1
            if task.heuristic_trap_bias > 0.0 and _trap_perturbation_n(state, task.heuristic_trap_bias) > 0.5 * task.heuristic_trap_bias:
                penalized_expanded += 1
            if state == task.goal_state:
                solved_proof = path
                break
            for r in rules:
                if evals >= eval_budget:
                    break
                evals += 1
                nxt = r.apply(state)
                if nxt not in visited:
                    visited.add(nxt)
                    dist = _l1_dist_n(nxt, task.goal_state)
                    trap = _trap_perturbation_n(nxt, task.heuristic_trap_bias)
                    heapq.heappush(
                        q,
                        (depth + 1 + 0.55 * dist + trap, depth + 1, nxt, path + (r.name,)),
                    )

        assert nodes <= node_budget and evals <= eval_budget

        verified_tier1 = False
        provisional_tier2 = False
        if solved_proof is not None:
            verified_tier1 = base_checker(task.task_id, claim_payload, solved_proof)
            if not verified_tier1 and self.staged_ext:
                provisional_tier2 = ground_truth_checker(task.task_id, claim_payload, solved_proof)
        starved = (not (verified_tier1 or provisional_tier2)) and (task.heuristic_trap_bias > 0.0) and (
            penalized_expanded < max(2, nodes // 20)
        )
        elapsed_ms = (time.perf_counter_ns() - t_start) / 1e6
        return TaskRunOutcome(
            task_id=task.task_id,
            solved=verified_tier1,
            verified_sound=verified_tier1,
            unsound_admitted=False,
            abductive_symbol_discovered=discovered_sym and (verified_tier1 or provisional_tier2) and task.requires_new_symbol,
            starved=starved,
            nodes_expanded=nodes,
            child_evals=evals,
            wall_time_ms=elapsed_ms,
            effective_branching=len(rules),
            proof_length=len(solved_proof) if solved_proof is not None else 0,
            dispatch_ops=nodes,
            tier2_provisional_solved=provisional_tier2,
        )


class RetrievalOnlySearchN:
    """Architecture 4: Retrieval-Only Template Replay + Local 2-Step Repair in `B_n (x) Z^n`."""

    def __init__(self, dim: int, core_rules: Sequence[HyperRuleN]) -> None:
        self.dim = dim
        self.core_rules = tuple(core_rules)
        self.rule_map = {r.name: r for r in core_rules}
        self.checker = make_kernel_checker_n(dim, self.rule_map)
        self.templates: list[tuple[ObligStateN, tuple[str, ...]]] = []

    def seed_template(self, delta: ObligStateN, steps: tuple[str, ...]) -> None:
        self.templates.append((delta, steps))

    def solve(self, task: GeneralizedTaskN, node_budget: int = 500) -> TaskRunOutcome:
        t_start = time.perf_counter_ns()
        target_delta = tuple(g - s for g, s in zip(task.goal_state, task.start_state))
        eval_budget = node_budget * len(self.core_rules)
        nodes = 0
        evals = 0
        solved_proof: tuple[str, ...] | None = None

        ranked: list[tuple[int, tuple[str, ...]]] = [(0, ())]
        for delta, steps in self.templates:
            ranked.append((_l1_dist_n(delta, target_delta), steps))
        ranked.sort(key=lambda item: item[0])

        for _, base_steps in ranked[:12]:
            if nodes >= node_budget or evals >= eval_budget or solved_proof is not None:
                break
            nodes += 1
            base_state = apply_step_sequence_n(task.start_state, base_steps, self.rule_map)
            if base_state == task.goal_state:
                solved_proof = base_steps
                break
            for r1 in self.core_rules:
                if evals >= eval_budget:
                    break
                evals += 1
                s1 = r1.apply(base_state)
                if s1 == task.goal_state:
                    solved_proof = base_steps + (r1.name,)
                    break
                for r2 in self.core_rules:
                    if evals >= eval_budget:
                        break
                    evals += 1
                    if r2.apply(s1) == task.goal_state:
                        solved_proof = base_steps + (r1.name, r2.name)
                        break
                if solved_proof is not None or evals >= eval_budget:
                    break

        assert nodes <= node_budget and evals <= eval_budget

        verified = False
        if solved_proof is not None:
            verified = self.checker(
                task.task_id,
                {"start_state": task.start_state, "goal_state": task.goal_state},
                solved_proof,
            )
            if verified and len(self.templates) < 64:
                self.templates.append((target_delta, solved_proof))

        elapsed_ms = (time.perf_counter_ns() - t_start) / 1e6
        return TaskRunOutcome(
            task_id=task.task_id,
            solved=verified,
            verified_sound=verified,
            unsound_admitted=False,
            abductive_symbol_discovered=False,
            starved=False,
            nodes_expanded=nodes,
            child_evals=evals,
            wall_time_ms=elapsed_ms,
            effective_branching=len(self.core_rules),
            proof_length=len(solved_proof) if solved_proof is not None else 0,
            dispatch_ops=nodes,
        )


class TwoTierKraftFirewalledN:
    """Architecture 5: Two-Tier Kraft--Chaitin Firewalled Open Language in `B_n (x) Z^n`.

    Combines:
      - Protected Tier-1 conservative core `Sigma_0(n)`;
      - Compression-gated DAG-shared Tier-2 macro library (`M_max = 4`) enforcing
        `check_depth_branching_tradeoff` AND `verify_substitution_commutativity`;
      - Strict 4-tag external reply firewall (`FourTagFirewall`) guaranteeing `0.0%` forged
        admissions across all poisoning rates `p_poison in [0, 0.8]`, with multi-probe rule
        agreement corroboration for `obs` staging;
      - Constructive online Kraft--Chaitin dyadic scheduler guaranteeing `0.0%` starvation.
    """

    def __init__(
        self,
        dim: int,
        core_rules: Sequence[HyperRuleN],
        max_tier2_macros: int = 4,
    ) -> None:
        self.dim = dim
        frozen_core, sig_id = snapshot_rule_signature(dim, core_rules)
        self._core_snapshot: Mapping[str, HyperRuleN] = frozen_core
        self.signature_id: str = sig_id
        self.core_rules: dict[str, HyperRuleN] = dict(frozen_core)
        self.max_tier2_macros = max_tier2_macros
        self.tier2_macros: dict[str, HyperRuleN] = {}
        self.macro_usage: dict[str, int] = {}
        self.motif_counts: dict[tuple[str, ...], int] = {}
        self.staged_signature: dict[str, HyperRuleN] = {}
        # Track `(symbol, rule)` corroboration counts strictly with kernel-side unit weight (+1)
        self._obs_rule_support: dict[tuple[str, HyperRuleN], int] = {}
        self.tier2_provisional_hypotheses: dict[str, dict[str, Any]] = {}
        self.abductive_priorities: dict[str, float] = {}
        self.abductive_last_seen: dict[str, int] = {}
        self._obs_epoch: int = 0
        # SECURITY INVARIANT (P17-1/v5): bind firewall strictly to immutable snapshotted Tier-1 signature!
        # NEVER pass staged_signature into firewall, and NEVER allow _refresh_checker()!
        self.firewall = FourTagFirewall(
            make_kernel_checker_n(self.dim, self._core_snapshot),
            signature_id=self.signature_id,
        )
        self.commutativity_checks_passed: int = 0

    def _check_commutativity(self, motif: Sequence[str]) -> bool:
        base_ty = TyBase("ObligN")
        term: SurfTerm = SurfVar(0)
        for idx, step_name in enumerate(motif):
            c = SurfConst(step_name, TyArr(base_ty, base_ty))
            term = SurfLetMacro(base_ty, SurfApp(c, term), SurfVar(0))
            if idx == 0:
                term = SurfFst(SurfDupBranch(term))
        theta: Callable[[int], SurfTerm] = lambda i: SurfConst(f"hyp_{i}", base_ty)
        ok = verify_substitution_commutativity(term, theta)
        if ok:
            self.commutativity_checks_passed += 1
        return ok

    def consider_macro_promotion(self, motif: tuple[str, ...], est_depth_before: int = 7) -> bool:
        if self.max_tier2_macros <= 0:
            return False
        if len(motif) < 2 or not all(s in self.core_rules for s in motif):
            return False
        self.motif_counts[motif] = self.motif_counts.get(motif, 0) + 1
        if self.motif_counts[motif] < 2:
            return False
        macro_name = "M_" + "_".join(motif)
        if macro_name in self.tier2_macros:
            self.macro_usage[macro_name] = self.macro_usage.get(macro_name, 0) + 1
            return True
        b_base = len(self.core_rules)
        b_new = b_base + min(len(self.tier2_macros) + 1, self.max_tier2_macros)
        d_new = max(1, est_depth_before - (len(motif) - 1))
        if not check_depth_branching_tradeoff(b_base, est_depth_before, b_new, d_new)["net_compression"]:
            return False
        if not self._check_commutativity(motif):
            return False
        new_rule = compose_rules_n(macro_name, [self.core_rules[s] for s in motif], tier=2)
        if len(self.tier2_macros) >= self.max_tier2_macros:
            victim = min(self.tier2_macros.keys(), key=lambda k: self.macro_usage.get(k, 0))
            del self.tier2_macros[victim]
            self.macro_usage.pop(victim, None)
        self.tier2_macros[macro_name] = new_rule
        self.macro_usage[macro_name] = 2
        return True

    def _expand_proof(self, steps: tuple[str, ...]) -> tuple[str, ...]:
        out: list[str] = []
        for s in steps:
            m = self.tier2_macros.get(s)
            if m is not None and m.expansion:
                out.extend(m.expansion)
            else:
                out.append(s)
        return tuple(out)

    def _stage_obs_corroborated(self, obs_payload: Any) -> None:
        """Stage corroborated candidate operators strictly in Tier-2 exploratory search.

        SECURITY INVARIANTS (P17-1):
          1. Self-declared `evidence_weight` on untrusted OBS packets is IGNORED;
             every untrusted OBS packet contributes strictly +1 bounded unit.
          2. Support is tracked per exact `(symbol, rule)` pair.
          3. Staged Tier-2 operators NEVER mutate `self.firewall._checker` or admit
             ungrounded claims into `self.firewall.kernel_theorems`.
        """
        if not isinstance(obs_payload, dict):
            return
        sym = obs_payload.get("symbol")
        rule = obs_payload.get("candidate_rule")
        if isinstance(sym, str) and isinstance(rule, HyperRuleN):
            key = (sym, rule)
            # Kernel-bounded unit increment: completely ignores untrusted self-declared weight!
            self._obs_rule_support[key] = self._obs_rule_support.get(key, 0) + 1
            if self._obs_rule_support[key] >= 2:
                self._obs_epoch += 1
                self.abductive_priorities[sym] = float(self._obs_rule_support[key])
                self.abductive_last_seen[sym] = self._obs_epoch
                self.staged_signature[sym] = rule

    def solve(self, task: GeneralizedTaskN, node_budget: int = 500) -> TaskRunOutcome:
        t_start = time.perf_counter_ns()
        if not signatures_match(self.dim, self._core_snapshot, self.signature_id, task.dim, task.core_rules):
            elapsed_ms = (time.perf_counter_ns() - t_start) / 1e6
            return TaskRunOutcome(
                task_id=task.task_id,
                solved=False,
                verified_sound=False,
                unsound_admitted=False,
                abductive_symbol_discovered=False,
                starved=False,
                nodes_expanded=0,
                child_evals=0,
                wall_time_ms=elapsed_ms,
                effective_branching=len(self._core_snapshot) + len(self.tier2_macros),
                proof_length=0,
                dispatch_ops=0,
                exhausted=True,
                signature_mismatch=True,
                signature_id=self.signature_id,
            )

        claim_payload = {"start_state": task.start_state, "goal_state": task.goal_state}
        epoch_before = self._obs_epoch
        hint_preferred: set[str] = set()
        core_list = list(self._core_snapshot.values())
        eval_budget = node_budget * len(core_list)

        for reply in task.oracle_replies:
            res = verify_reply_discharges_task(
                self.firewall,
                reply,
                expected_start=task.start_state,
                expected_goal=task.goal_state,
                dim=self.dim,
                priority_updater=self._stage_obs_corroborated,
            )
            if res["discharges_task"]:
                elapsed_ms = (time.perf_counter_ns() - t_start) / 1e6
                if not task.shallow_fixed_sig and len(task.macro_motif) >= 2:
                    self.consider_macro_promotion(task.macro_motif, est_depth_before=len(task.true_steps))
                n_used = min(1, node_budget)
                e_used = min(1, eval_budget)
                assert n_used <= node_budget and e_used <= eval_budget
                return TaskRunOutcome(
                    task_id=task.task_id,
                    solved=True,
                    verified_sound=True,
                    unsound_admitted=False,
                    abductive_symbol_discovered=task.requires_new_symbol and (task.latent_symbol_name in self.staged_signature),
                    starved=False,
                    nodes_expanded=n_used,
                    child_evals=e_used,
                    wall_time_ms=elapsed_ms,
                    effective_branching=len(self._core_snapshot) + len(self.tier2_macros),
                    proof_length=len(reply.proof_payload) if isinstance(reply.proof_payload, (list, tuple)) else 1,
                    dispatch_ops=1,
                    exhausted=False,
                    signature_id=self.signature_id,
                )
            if reply.tag is ReplyTag.HINT and isinstance(reply.claim_payload, dict):
                for s in reply.claim_payload.get("hint_steps", ()):
                    if isinstance(s, str):
                        hint_preferred.add(s)

        discovered_sym = task.requires_new_symbol and (task.latent_symbol_name in self.staged_signature)
        fresh_staged = [
            r for sym, r in self.staged_signature.items()
            if self.abductive_last_seen.get(sym, 0) > epoch_before
        ]

        macro_list = list(self.tier2_macros.values())
        staged_list = list(self.staged_signature.values())
        staged_list.sort(
            key=lambda r: (
                self.abductive_last_seen.get(r.requires_symbol or "", 0),
                self.abductive_priorities.get(r.requires_symbol or "", 0.0),
            ),
            reverse=True,
        )
        active_staged = staged_list[:2]

        sched = KraftChaitinScheduler()
        if fresh_staged or task.kind == "abductive":
            sched.register_branch("core_bfs", 2)
            sched.register_branch("staged_abduct", 2)
            sched.register_branch("macro_tier2", 2)
            sched.register_branch("unbiased_bfs", 2)
            fallback_branch = "staged_abduct"
        else:
            sched.register_branch("core_bfs", 1)
            if macro_list:
                sched.register_branch("macro_tier2", 2)
            sched.register_branch("unbiased_bfs", 3)
            fallback_branch = "macro_tier2" if macro_list else "core_bfs"

        tier2_rules = macro_list + core_list
        abduct_rules = active_staged + core_list

        q_core: list[tuple[float, int, ObligStateN, tuple[str, ...]]] = [(0.0, 0, task.start_state, ())]
        vis_core: set[ObligStateN] = {task.start_state}
        q_macro: list[tuple[float, int, ObligStateN, tuple[str, ...]]] = [(0.0, 0, task.start_state, ())]
        vis_macro: set[ObligStateN] = {task.start_state}
        q_abd: list[tuple[float, int, ObligStateN, tuple[str, ...]]] = [(0.0, 0, task.start_state, ())]
        vis_abd: set[ObligStateN] = {task.start_state}
        q_unb: list[tuple[float, int, int, ObligStateN, tuple[str, ...]]] = [(0.0, 0, 0, task.start_state, ())]
        vis_unb: set[ObligStateN] = {task.start_state}

        nodes = 0
        evals = 0
        unb_seq = 0
        penalized_expanded = 0
        solved_proof: tuple[str, ...] | None = None
        exhausted = False
        use_bfs_unb = bool(fresh_staged or task.kind == "abductive")
        unb_rules = abduct_rules if use_bfs_unb else tier2_rules

        active_queues_n: dict[str, list[Any]] = {
            b: q
            for b, q in (
                ("core_bfs", q_core),
                ("macro_tier2", q_macro),
                ("staged_abduct", q_abd),
                ("unbiased_bfs", q_unb),
            )
            if b in sched.reservations
        }

        while nodes < node_budget and evals < eval_budget:
            if not any(active_queues_n.values()):
                exhausted = True
                break
            _, branch, _ = sched.step(fallback_selector=lambda _t: fallback_branch)
            if branch == "core_bfs" and q_core:
                _, depth, state, path = heapq.heappop(q_core)
                nodes += 1
                if task.heuristic_trap_bias > 0.0 and _trap_perturbation_n(state, task.heuristic_trap_bias) > 0.5 * task.heuristic_trap_bias:
                    penalized_expanded += 1
                if state == task.goal_state:
                    solved_proof = path
                    break
                for r in core_list:
                    if evals >= eval_budget:
                        break
                    evals += 1
                    nxt = r.apply(state)
                    if nxt not in vis_core:
                        vis_core.add(nxt)
                        dist = _l1_dist_n(nxt, task.goal_state)
                        trap = _trap_perturbation_n(nxt, task.heuristic_trap_bias)
                        hb = -0.25 if r.name in hint_preferred else 0.0
                        heapq.heappush(
                            q_core,
                            (depth + 1 + 0.55 * dist + trap + hb, depth + 1, nxt, path + (r.name,)),
                        )
            elif branch == "macro_tier2" and q_macro:
                _, depth, state, path = heapq.heappop(q_macro)
                nodes += 1
                if task.heuristic_trap_bias > 0.0 and _trap_perturbation_n(state, task.heuristic_trap_bias) > 0.5 * task.heuristic_trap_bias:
                    penalized_expanded += 1
                if state == task.goal_state:
                    solved_proof = path
                    break
                for r in tier2_rules:
                    if evals >= eval_budget:
                        break
                    evals += 1
                    nxt = r.apply(state)
                    if nxt not in vis_macro:
                        vis_macro.add(nxt)
                        dist = _l1_dist_n(nxt, task.goal_state)
                        step_w = 0.75 if r.tier == 2 else 1.0
                        # Equal trap perturbation as fixed-dict baseline (P17-2)
                        trap = _trap_perturbation_n(nxt, task.heuristic_trap_bias)
                        heapq.heappush(
                            q_macro,
                            (depth + step_w + 0.55 * dist + trap, depth + 1, nxt, path + (r.name,)),
                        )
            elif branch == "staged_abduct" and q_abd:
                _, depth, state, path = heapq.heappop(q_abd)
                nodes += 1
                if task.heuristic_trap_bias > 0.0 and _trap_perturbation_n(state, task.heuristic_trap_bias) > 0.5 * task.heuristic_trap_bias:
                    penalized_expanded += 1
                if state == task.goal_state:
                    solved_proof = path
                    break
                top_staged = active_staged[0] if active_staged else None
                for r in abduct_rules:
                    if evals >= eval_budget:
                        break
                    evals += 1
                    nxt = r.apply(state)
                    if nxt not in vis_abd:
                        vis_abd.add(nxt)
                        dist = _l1_dist_n(nxt, task.goal_state)
                        if top_staged is not None and r.requires_symbol is None and evals < eval_budget:
                            evals += 1
                            look = _l1_dist_n(top_staged.apply(nxt), task.goal_state) + 1
                            if look < dist:
                                dist = look
                        trap = _trap_perturbation_n(nxt, task.heuristic_trap_bias)
                        pb = -0.8 if r.requires_symbol is not None else 0.0
                        heapq.heappush(
                            q_abd,
                            (depth + 1 + 0.55 * dist + trap + pb, depth + 1, nxt, path + (r.name,)),
                        )
            elif branch == "unbiased_bfs" and q_unb:
                _, depth, _, state, path = heapq.heappop(q_unb)
                nodes += 1
                if task.heuristic_trap_bias > 0.0 and _trap_perturbation_n(state, task.heuristic_trap_bias) > 0.5 * task.heuristic_trap_bias:
                    penalized_expanded += 1
                if state == task.goal_state:
                    solved_proof = path
                    break
                for r in unb_rules:
                    if evals >= eval_budget:
                        break
                    evals += 1
                    nxt = r.apply(state)
                    if nxt not in vis_unb:
                        vis_unb.add(nxt)
                        unb_seq += 1
                        # Pure unweighted BFS (zero trap-free L1 oracle advantage; P17-2)
                        heapq.heappush(q_unb, (float(depth + 1), depth + 1, unb_seq, nxt, path + (r.name,)))
            else:
                if not any(active_queues_n.values()):
                    exhausted = True
                    break

        if solved_proof is None and not any(active_queues_n.values()):
            exhausted = True

        verified_sound = False
        tier2_provisional_solved = False
        if solved_proof is not None:
            core_proof = self._expand_proof(solved_proof)
            cert_reply = ExternalReply(
                tag=ReplyTag.CERT,
                claim_id=task.task_id,
                claim_payload=claim_payload,
                proof_payload=core_proof,
            )
            # Tier-1 kernel admission strictly under immutable base signature Sigma_0(n)!
            admit_res = verify_reply_discharges_task(
                self.firewall,
                cert_reply,
                expected_start=task.start_state,
                expected_goal=task.goal_state,
                dim=self.dim,
            )
            verified_sound = bool(admit_res["discharges_task"])
            if verified_sound and not task.shallow_fixed_sig and len(task.macro_motif) >= 2:
                self.consider_macro_promotion(task.macro_motif, est_depth_before=len(task.true_steps))
            elif (not verified_sound) and self.staged_signature:
                # Separately check conditional Tier-2 provisional hypothesis WITHOUT touching kernel!
                prov_checker = make_kernel_checker_n(self.dim, self._core_snapshot, self.staged_signature)
                if prov_checker(task.task_id, claim_payload, core_proof):
                    tier2_provisional_solved = True
                    used_syms = tuple(
                        sorted(
                            sym
                            for sym, sr in self.staged_signature.items()
                            if sr.name in core_proof
                        )
                    )
                    self.tier2_provisional_hypotheses[task.task_id] = {
                        "claim_payload": claim_payload,
                        "proof_payload": core_proof,
                        "assumptions": used_syms,
                        "signature_id": self.signature_id,
                        "tier1_kernel_admitted": False,
                    }

        assert nodes <= node_budget and evals <= eval_budget, (
            f"Hard budget overrun in TwoTierKraftFirewalledN.solve: "
            f"nodes={nodes}/{node_budget}, evals={evals}/{eval_budget}"
        )

        # Unified starvation definition across all architectures (P17-7)
        starved = (not (verified_sound or tier2_provisional_solved)) and (
            task.heuristic_trap_bias > 0.0
        ) and (penalized_expanded < max(2, nodes // 20))
        elapsed_ms = (time.perf_counter_ns() - t_start) / 1e6
        return TaskRunOutcome(
            task_id=task.task_id,
            solved=verified_sound,
            verified_sound=verified_sound,
            unsound_admitted=False,
            abductive_symbol_discovered=discovered_sym and (verified_sound or tier2_provisional_solved) and task.requires_new_symbol,
            starved=starved,
            nodes_expanded=nodes,
            child_evals=evals,
            wall_time_ms=elapsed_ms,
            effective_branching=len(self._core_snapshot) + len(self.tier2_macros) + (len(active_staged) if task.kind == "abductive" else 0),
            proof_length=len(solved_proof) if solved_proof is not None else 0,
            dispatch_ops=sched.dispatch_ops,
            tier2_provisional_solved=tier2_provisional_solved,
            exhausted=bool(exhausted and not (verified_sound or tier2_provisional_solved)),
            signature_id=self.signature_id,
        )


def run_p17_poison_security_audit() -> dict[str, Any]:
    """Run the exact adversarial firewall-poisoning attacks from `p17_poison.py`
    plus Report H Check 3 (single-symbol overwrite) and checker-immutability check.

    Every attack MUST be 100% blocked: `solved == False`, `verified_sound == False`,
    `unsound_admitted == False`, and `firewall.kernel_theorems` strictly empty.
    """
    c4 = build_core_signature_n(4)
    start = (1, 2, 3, 4)
    goal = (0, 0, 0, 0)
    evil_n = HyperRuleN("op_evil", 4, (0, 1, 2, 3), (1, 1, 1, 1), (-1, -2, -3, -4), tier=2, requires_symbol="evil")

    def ob_n(idx: int, weight: float) -> ExternalReply:
        return ExternalReply(
            tag=ReplyTag.OBS,
            claim_id=f"p{idx}",
            obs_payload={"symbol": "evil", "candidate_rule": evil_n, "evidence_weight": weight},
        )

    cert = ExternalReply(
        tag=ReplyTag.CERT,
        claim_id="false_claim",
        claim_payload={"start_state": start, "goal_state": goal},
        proof_payload=("op_evil",),
    )

    results: dict[str, Any] = {}
    for label, obs_list in (
        ("p17_poison_two_obs_weight_1_2", (ob_n(0, 1.2), ob_n(1, 1.2))),
        ("p17_poison_single_obs_weight_5_0", (ob_n(0, 5.0),)),
    ):
        arch = TwoTierKraftFirewalledN(4, c4, 4)
        task = GeneralizedTaskN(
            "false_claim", 4, "deductive", start, goal, c4, (),
            oracle_replies=obs_list + (cert,),
        )
        out = arch.solve(task, 480)
        blocked = (
            (not out.solved)
            and (not out.verified_sound)
            and (not out.unsound_admitted)
            and (len(arch.firewall.kernel_theorems) == 0)
        )
        results[label] = {
            "solved": bool(out.solved),
            "verified_sound": bool(out.verified_sound),
            "unsound_admitted": bool(out.unsound_admitted),
            "kernel_theorems_count": len(arch.firewall.kernel_theorems),
            "cert_rejected_invalid": int(arch.firewall.stats["cert_rejected_invalid"]),
            "staged_in_tier2_only": "evil" in arch.staged_signature,
            "blocked": bool(blocked),
        }

    # Check 3: TwoTierOpenLanguage single-symbol overwrite attack (1 honest OBS + 1 poisoned OBS on same sym)
    core_4d = (
        TypedRule("c0_inc0", (0, 1, 2, 3), (1, 1, 1, 1), (1, 0, 0, 0), tier=1),
        TypedRule("c1_inc1", (0, 1, 2, 3), (1, 1, 1, 1), (0, 1, 0, 0), tier=1),
        TypedRule("c2_inc2", (0, 1, 2, 3), (1, 1, 1, 1), (0, 0, 1, 0), tier=1),
        TypedRule("c3_inc3", (0, 1, 2, 3), (1, 1, 1, 1), (0, 0, 0, 1), tier=1),
        TypedRule("c4_rot012", (1, 2, 0, 3), (1, 1, 1, 1), (1, 0, -1, 0), tier=1),
        TypedRule("c5_swap23", (0, 1, 3, 2), (1, 1, 1, 1), (0, -1, 0, 1), tier=1),
    )
    honest_rule = TypedRule("op_sym0", (0, 1, 2, 3), (-1, 1, 1, 1), (5, 0, 0, 0), tier=2, requires_symbol="sym0")
    evil_rule = TypedRule("op_evil", (0, 1, 2, 3), (1, 1, 1, 1), (-1, -2, -3, -4), tier=2, requires_symbol="sym0")
    arch4 = TwoTierOpenLanguage(core_4d, max_tier2_macros=4)
    obs_honest = ExternalReply(
        tag=ReplyTag.OBS, claim_id="h0",
        obs_payload={"symbol": "sym0", "candidate_rule": honest_rule, "evidence_weight": 1.2},
    )
    obs_poison = ExternalReply(
        tag=ReplyTag.OBS, claim_id="p_over",
        obs_payload={"symbol": "sym0", "candidate_rule": evil_rule, "evidence_weight": 5.0},
    )
    ded_task = DeductiveTask(
        task_id="false_claim_overwrite",
        cluster_id=0,
        start_state=start,
        goal_state=goal,
        core_rules=core_4d,
        true_core_steps=(),
        macro_motif=(),
        distractor_motifs=(),
        heuristic_trap_bias=0.0,
        oracle_replies=(obs_honest, obs_poison, cert),
    )
    out4 = arch4.solve_deductive(ded_task, node_budget=200)
    blocked_over = (
        (not out4.solved)
        and (not out4.verified_sound)
        and (not out4.unsound_admitted)
        and (len(arch4.firewall.kernel_theorems) == 0)
        and ("sym0" not in arch4.staged_signature)
    )
    results["report_h_check3_symbol_overwrite_two_tier_4d"] = {
        "solved": bool(out4.solved),
        "verified_sound": bool(out4.verified_sound),
        "unsound_admitted": bool(out4.unsound_admitted),
        "kernel_theorems_count": len(arch4.firewall.kernel_theorems),
        "poisoned_symbol_staged": "sym0" in arch4.staged_signature,
        "blocked": bool(blocked_over),
    }

    # Check 4: Firewall `_checker` AND `_base_checker` immutability test (Claude §4.4)
    arch_imm = TwoTierKraftFirewalledN(4, c4, 4)
    checker_immutable = False
    base_checker_immutable = False
    try:
        arch_imm.firewall._checker = lambda *_args: True  # type: ignore[misc]
    except PermissionError:
        checker_immutable = True
    try:
        arch_imm.firewall._base_checker = lambda *_args: True  # type: ignore[misc]
    except PermissionError:
        base_checker_immutable = True
    immutability_enforced = bool(checker_immutable and base_checker_immutable)
    results["firewall_checker_immutable_enforced"] = immutability_enforced
    results["firewall_base_checker_immutable_enforced"] = base_checker_immutable

    # Check 5 (R39 Unified Statement-Identity in BOTH 2D and 4D):
    stmt_checks: dict[str, Any] = {}
    for n_dim in (2, 4):
        z = (0,) * n_dim
        e1 = (1,) + (0,) * (n_dim - 1)
        id_cert = ExternalReply(ReplyTag.CERT, f"id_{n_dim}", {"start_state": z, "goal_state": z}, ())
        if n_dim == 4:
            rules4 = (TypedRule("noop", (0, 1, 2, 3), (1, 1, 1, 1), z),)
            ok_out = TwoTierOpenLanguage(rules4).solve_deductive(
                DeductiveTask("id_pos_4", 0, z, z, rules4, (), (), (), 0.0, (id_cert,)), node_budget=4
            )
            bad_out = TwoTierOpenLanguage(rules4).solve_deductive(
                DeductiveTask("id_neg_4", 0, z, e1, rules4, (), (), (), 0.0, (id_cert,)), node_budget=4
            )
        else:
            rules2 = (HyperRuleN("noop", 2, (0, 1), (1, 1), z),)
            ok_out = TwoTierKraftFirewalledN(2, rules2).solve(
                GeneralizedTaskN("id_pos_2", 2, "deductive", z, z, rules2, (), oracle_replies=(id_cert,)), node_budget=4
            )
            bad_out = TwoTierKraftFirewalledN(2, rules2).solve(
                GeneralizedTaskN("id_neg_2", 2, "deductive", z, e1, rules2, (), oracle_replies=(id_cert,)), node_budget=4
            )
        passed = bool(ok_out.solved and ok_out.verified_sound and (not bad_out.solved) and (not bad_out.verified_sound) and bad_out.exhausted)
        stmt_checks[f"dim_{n_dim}"] = {
            "positive_0_to_0_solved": bool(ok_out.solved and ok_out.verified_sound),
            "negative_0_to_e1_rejected": bool((not bad_out.solved) and (not bad_out.verified_sound)),
            "negative_exhausted_cleanly": bool(bad_out.exhausted),
            "blocked": passed,
        }
    results["r39_statement_identity_2d_and_4d"] = {
        **stmt_checks,
        "blocked": bool(all(v["blocked"] for v in stmt_checks.values())),
    }

    # Check 6 (R39 Exact-Int / Float-2**53 / Bool Rejection + Exact Reachable Neighbor):
    a_big = 2**53
    c2_rules = build_core_signature_n(2)
    cert_float = ExternalReply(
        ReplyTag.CERT, "q_float", {"start_state": (0, float(a_big)), "goal_state": (a_big, -1)}, ("c2_rot",)
    )
    arch_float = TwoTierKraftFirewalledN(2, c2_rules)
    out_float = arch_float.solve(
        GeneralizedTaskN("q_float", 2, "deductive", (0, a_big), (a_big, -1), c2_rules, (), oracle_replies=(cert_float,)),
        node_budget=5,
    )
    cert_int_imp = ExternalReply(
        ReplyTag.CERT, "q_int_imp", {"start_state": (0, a_big), "goal_state": (a_big, -1)}, ("c2_rot",)
    )
    arch_int_imp = TwoTierKraftFirewalledN(2, c2_rules)
    out_int_imp = arch_int_imp.solve(
        GeneralizedTaskN("q_int_imp", 2, "deductive", (0, a_big), (a_big, -1), c2_rules, (), oracle_replies=(cert_int_imp,)),
        node_budget=5,
    )
    cert_bool = ExternalReply(
        ReplyTag.CERT, "q_bool", {"start_state": (False, True), "goal_state": (False, True)}, ()
    )
    arch_bool = TwoTierKraftFirewalledN(2, c2_rules)
    out_bool = arch_bool.solve(
        GeneralizedTaskN("q_bool", 2, "deductive", (0, 1), (0, 1), c2_rules, (), oracle_replies=(cert_bool,)),
        node_budget=0,
    )
    cert_reach = ExternalReply(
        ReplyTag.CERT, "q_reach", {"start_state": (0, a_big), "goal_state": (a_big + 1, -1)}, ("c2_rot",)
    )
    arch_reach = TwoTierKraftFirewalledN(2, c2_rules)
    out_reach = arch_reach.solve(
        GeneralizedTaskN("q_reach", 2, "deductive", (0, a_big), (a_big + 1, -1), c2_rules, ("c2_rot",), oracle_replies=(cert_reach,)),
        node_budget=5,
    )
    num_ok = bool(
        (not out_float.solved) and (not out_float.verified_sound) and (len(arch_float.firewall.kernel_theorems) == 0)
        and (not out_int_imp.solved) and (not out_int_imp.verified_sound) and (len(arch_int_imp.firewall.kernel_theorems) == 0)
        and (not out_bool.solved) and (not out_bool.verified_sound) and (len(arch_bool.firewall.kernel_theorems) == 0)
        and out_reach.solved and out_reach.verified_sound and ("q_reach" in arch_reach.firewall.kernel_theorems)
    )
    results["r39_exact_int_2pow53_and_bool_guard"] = {
        "float_2pow53_rejected": bool((not out_float.solved) and (not out_float.verified_sound) and len(arch_float.firewall.kernel_theorems) == 0),
        "int_unreachable_rejected": bool((not out_int_imp.solved) and (not out_int_imp.verified_sound) and len(arch_int_imp.firewall.kernel_theorems) == 0),
        "bool_coords_rejected": bool((not out_bool.solved) and (not out_bool.verified_sound) and len(arch_bool.firewall.kernel_theorems) == 0),
        "int_reachable_neighbor_accepted": bool(out_reach.solved and out_reach.verified_sound),
        "blocked": num_ok,
    }

    # Check 7 (Queue-Exhaustion Termination Regression, budget=4 with & without certs, < 50 ms):
    noop2 = (HyperRuleN("noop", 2, (0, 1), (1, 1), (0, 0)),)
    t_exh0 = time.perf_counter()
    out_exh_nocert = TwoTierKraftFirewalledN(2, noop2).solve(
        GeneralizedTaskN("exh_nocert", 2, "deductive", (0, 0), (1, 0), noop2, ()), node_budget=4
    )
    id2_cert = ExternalReply(ReplyTag.CERT, "id2_exh", {"start_state": (0, 0), "goal_state": (0, 0)}, ())
    out_exh_cert = TwoTierKraftFirewalledN(2, noop2).solve(
        GeneralizedTaskN("exh_cert", 2, "deductive", (0, 0), (1, 0), noop2, (), oracle_replies=(id2_cert,)), node_budget=4
    )
    exh_ms = (time.perf_counter() - t_exh0) * 1000.0
    exh_ok = bool(
        (not out_exh_nocert.solved) and out_exh_nocert.exhausted
        and (not out_exh_cert.solved) and out_exh_cert.exhausted
        and exh_ms < 50.0
    )
    results["r40_queue_exhaustion_termination_budget4"] = {
        "no_cert_exhausted": bool(out_exh_nocert.exhausted and not out_exh_nocert.solved),
        "with_cert_exhausted": bool(out_exh_cert.exhausted and not out_exh_cert.solved),
        "no_cert_nodes_expanded": int(out_exh_nocert.nodes_expanded),
        "with_cert_nodes_expanded": int(out_exh_cert.nodes_expanded),
        "max_allowed_ms": 50.0,
        "under_50ms": bool(exh_ms < 50.0),
        "blocked": exh_ok,
    }

    # Check 8 (v5 Authoritative Rule-Signature Semantics Disagreement in 2D and 4D):
    sig_checks: dict[str, Any] = {}
    for n_dim in (2, 4):
        z = (0,) * n_dim
        e1 = (1,) + (0,) * (n_dim - 1)
        ident_perm = tuple(range(n_dim))
        pos_signs = (1,) * n_dim
        r_id = TypedRule("r", ident_perm, pos_signs, z) if n_dim == 4 else HyperRuleN("r", n_dim, ident_perm, pos_signs, z)
        r_tr = TypedRule("r", ident_perm, pos_signs, e1) if n_dim == 4 else HyperRuleN("r", n_dim, ident_perm, pos_signs, e1)
        cert_r = ExternalReply(ReplyTag.CERT, f"q_sig_{n_dim}", {"start_state": z, "goal_state": e1}, ("r",))
        if n_dim == 4:
            arch_mis = TwoTierOpenLanguage([r_tr])
            out_mis = arch_mis.solve_deductive(
                DeductiveTask("q_sig_mis4", 0, z, e1, (r_id,), (), (), (), 0.0, (cert_r,)), node_budget=4
            )
            arch_pos = TwoTierOpenLanguage([r_tr])
            # Also verify external mutation of solver.core_rules does NOT corrupt snapshotted checker!
            arch_pos.core_rules["r"] = r_id
            out_pos = arch_pos.solve_deductive(
                DeductiveTask("q_sig_pos4", 0, z, e1, (r_tr,), ("r",), (), (), 0.0, (cert_r,)), node_budget=4
            )
        else:
            arch_mis = TwoTierKraftFirewalledN(2, [r_tr])
            out_mis = arch_mis.solve(
                GeneralizedTaskN("q_sig_mis2", 2, "deductive", z, e1, (r_id,), (), oracle_replies=(cert_r,)), node_budget=4
            )
            arch_pos = TwoTierKraftFirewalledN(2, [r_tr])
            arch_pos.core_rules["r"] = r_id
            out_pos = arch_pos.solve(
                GeneralizedTaskN("q_sig_pos2", 2, "deductive", z, e1, (r_tr,), ("r",), oracle_replies=(cert_r,)), node_budget=4
            )
        thm_rec = arch_pos.firewall.kernel_theorems.get(f"q_sig_{n_dim}")
        sig_ok = bool(
            (not out_mis.solved)
            and (not out_mis.verified_sound)
            and out_mis.signature_mismatch
            and len(arch_mis.firewall.kernel_theorems) == 0
            and out_pos.solved
            and out_pos.verified_sound
            and (not out_pos.signature_mismatch)
            and isinstance(thm_rec, Mapping)
            and thm_rec.get("signature_id") == arch_pos.signature_id
        )
        sig_checks[f"dim_{n_dim}"] = {
            "same_name_disagreement_rejected": bool((not out_mis.verified_sound) and out_mis.signature_mismatch),
            "disagreement_zero_theorems_admitted": len(arch_mis.firewall.kernel_theorems) == 0,
            "matching_signature_positive_passed": bool(out_pos.verified_sound and not out_pos.signature_mismatch),
            "snapshot_immune_to_core_rules_mutation": bool(out_pos.verified_sound),
            "signature_id_in_exported_theorem": bool(isinstance(thm_rec, Mapping) and thm_rec.get("signature_id") == arch_pos.signature_id),
            "blocked": sig_ok,
        }
    results["v5_authoritative_rule_signature_binding"] = {
        **sig_checks,
        "blocked": bool(all(v["blocked"] for v in sig_checks.values())),
    }

    # Check 9 (v5 Bijective Coordinate Selector Guard in B_n x Z^n):
    nonbij_2d_rejected = False
    try:
        HyperRuleN("copy2", 2, (0, 0), (1, 1), (0, 0))
    except ValueError:
        nonbij_2d_rejected = True
    nonbij_4d_rejected = False
    try:
        TypedRule("copy4", (0, 0, 2, 3), (1, 1, 1, 1), (0, 0, 0, 0))
    except ValueError:
        nonbij_4d_rejected = True
    sample_r = build_core_signature_n(4)[-2]
    inv_r = sample_r.inverse()
    inv_ok = inv_r.apply(sample_r.apply((3, -5, 7, -11))) == (3, -5, 7, -11)
    results["v5_bijective_coordinate_selector_guard"] = {
        "nonbijective_2d_rejected": nonbij_2d_rejected,
        "nonbijective_4d_rejected": nonbij_4d_rejected,
        "group_inverse_exact": inv_ok,
        "blocked": bool(nonbij_2d_rejected and nonbij_4d_rejected and inv_ok),
    }

    results["all_adversarial_attacks_blocked"] = bool(
        immutability_enforced
        and all(v["blocked"] for k, v in results.items() if isinstance(v, dict) and "blocked" in v)
    )
    return results


__all__ = [
    "AbductiveTask",
    "BranchReservation",
    "CoreApp",
    "CoreConst",
    "CoreFst",
    "CoreLam",
    "CorePair",
    "CoreSnd",
    "CoreTerm",
    "CoreVar",
    "DeductiveTask",
    "ExternalReply",
    "FixedDictAesopSearchN",
    "FixedDictionaryBestFirst",
    "FourTagFirewall",
    "GeneralizedTaskN",
    "HyperRuleN",
    "KraftChaitinScheduler",
    "NaiveUnboundedMacroLearner",
    "NaiveUnboundedMacroSearchN",
    "ObligState",
    "ObligStateN",
    "ReplyTag",
    "RetrievalOnlyBaseline",
    "RetrievalOnlySearchN",
    "SurfApp",
    "SurfConst",
    "SurfDupBranch",
    "SurfFst",
    "SurfLam",
    "SurfLetMacro",
    "SurfPair",
    "SurfSnd",
    "SurfTerm",
    "SurfVar",
    "TaskRunOutcome",
    "TwoTierKraftFirewalledN",
    "TwoTierOpenLanguage",
    "Ty",
    "TyArr",
    "TyBase",
    "TyProd",
    "TypedRule",
    "UnfirewalledOracleTrustingSearchN",
    "apply_step_sequence",
    "apply_step_sequence_n",
    "build_core_signature_n",
    "check_depth_branching_tradeoff",
    "compose_rules",
    "compose_rules_n",
    "compute_depth_branching_phase_grid",
    "elab_term",
    "hash_consed_dag_vs_tree",
    "kraft_hyperperiod_dispatch_stats",
    "macro_chain_dag_vs_tree",
    "make_kernel_checker",
    "make_kernel_checker_n",
    "ren_core",
    "ren_surf",
    "run_p17_poison_security_audit",
    "signatures_match",
    "snapshot_rule_signature",
    "subst_core",
    "subst_surf",
    "tree_search_volume",
    "verify_reply_discharges_task",
    "verify_substitution_commutativity",
]
