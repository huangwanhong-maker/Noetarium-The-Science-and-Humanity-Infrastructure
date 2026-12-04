"""Verification of the finite witnesses in Self-Legislation and Epistemic Injustice
in the Allocation of Judgment across Human-AI Communities (Appendix A).

Zero dependencies beyond the Python standard library. Prints a JSON report and
exits with status 1 if any check fails. Every number quoted in Appendix A and
Appendix B is produced here.

W1  Standing does not factor through the status quotient; the rankings
    compatible with a standing map that takes incomparable values are its
    linear extensions, and there is more than one (Proposition A.4).
W2  Leaving a pretrained attractor and persisting there after the forcing is
    withdrawn can be produced by forcing alone (Proposition A.9).
W3  Coarsening the description of a source never raises its information about
    a target, and can hide all of it (Proposition A.10).
W4  Two chains that lump exactly onto the same quotient chain agree on every
    quotient-measurable property and differ on a finer one (Proposition A.12).
W5  Criticality asymmetry between deep stable local attractors and near-critical
    multidisciplinary ridges yields strictly incomparable epistemic standings
    (1, 0) and (0, 1), resolved only by co-legislative pairing (Proposition A.14).
W6  Truncating a multi-step procedure to its terminal snapshot collapses distinct
    trajectories onto identical endpoints (0 bits of procedural-justice
    information vs. 1 bit for full trajectories) and fails to commute with
    normative qualification on 2 of 8 states (Proposition A.16).
"""
from __future__ import annotations

import itertools
import json
import math
import random
import sys
from fractions import Fraction

REPORT: dict[str, object] = {}
FAILURES: list[str] = []


def check(name: str, condition: bool, detail: object) -> None:
    REPORT[name] = {"pass": bool(condition), "detail": detail}
    if not condition:
        FAILURES.append(name)


# ---------------------------------------------------------------------------
# W1. Standing over histories versus the status quotient.
# Standing is a pair (authorship claim a, epistemic weight e) ordered
# componentwise: a in {0, 1} (subjected to the norm or not), e in {0, 1, 2}
# (cannot recognize / recognizes in part / recognizes the generativity at stake).
# ---------------------------------------------------------------------------
histories = {
    "h1": {"status": "human", "standing": (1, 2)},  # subjected, recognizes the matter
    "h2": {"status": "human", "standing": (1, 0)},  # subjected, lacks recognition
    "h3": {"status": "AI", "standing": (0, 2)},     # unsubjected, recognizes it
    "h4": {"status": "AI", "standing": (0, 0)},     # neither
}


def leq(x, y):
    return all(a <= b for a, b in zip(x, y))


fibres: dict[str, set] = {}
for h, v in histories.items():
    fibres.setdefault(v["status"], set()).add(v["standing"])
non_constant = {s: sorted(vals) for s, vals in fibres.items() if len(vals) > 1}
check("W1a_status_quotient_does_not_factor", len(non_constant) == 2,
      {"standing values on each status fiber": {s: sorted(v) for s, v in fibres.items()}})

values = sorted({v["standing"] for v in histories.values()})
incomparable = [(x, y) for x, y in itertools.combinations(values, 2) if not leq(x, y) and not leq(y, x)]
check("W1b_incomparable_standings", ((0, 2), (1, 0)) in incomparable or ((1, 0), (0, 2)) in incomparable,
      {"incomparable pairs": incomparable})


def linear_extensions(elements):
    count = 0
    exts = []
    for perm in itertools.permutations(elements):
        # perm lists from lowest to highest; it must respect leq
        if all(not leq(perm[j], perm[i]) or perm[i] == perm[j]
               for i in range(len(perm)) for j in range(i + 1, len(perm))):
            count += 1
            exts.append(perm)
    return count, exts


n_ext, exts = linear_extensions(values)
check("W1c_more_than_one_ranking", n_ext == 2,
      {"linear extensions (low to high)": [list(map(list, e)) for e in exts]})

# ---------------------------------------------------------------------------
# W2. Hysteresis under forcing: dz/dt = z - z^3 + u(t), starting at z = -1.
# The fold of the left branch is at u* = 2 / (3 sqrt 3).
# ---------------------------------------------------------------------------
U_FOLD = 2.0 / (3.0 * math.sqrt(3.0))


def rk4(z0, u_of_t, t_end, dt=1e-3):
    z, t = z0, 0.0
    f = lambda zz, tt: zz - zz ** 3 + u_of_t(tt)
    while t < t_end - 1e-12:
        k1 = f(z, t)
        k2 = f(z + 0.5 * dt * k1, t + 0.5 * dt)
        k3 = f(z + 0.5 * dt * k2, t + 0.5 * dt)
        k4 = f(z + dt * k3, t + dt)
        z += dt * (k1 + 2 * k2 + 2 * k3 + k4) / 6.0
        t += dt
    return z


def pulse(amplitude, on=10.0):
    return lambda t: amplitude if t < on else 0.0


z_strong = rk4(-1.0, pulse(0.6), 30.0)
z_weak = rk4(-1.0, pulse(0.3), 30.0)
check("W2a_fold_value", abs(U_FOLD - 0.3849) < 1e-4, {"u_fold": round(U_FOLD, 6)})
check("W2b_forcing_above_fold_persists_at_target", abs(z_strong - 1.0) < 1e-3,
      {"u": 0.6, "z_after_withdrawal": round(z_strong, 6)})
check("W2c_forcing_below_fold_returns", abs(z_weak + 1.0) < 1e-3,
      {"u": 0.3, "z_after_withdrawal": round(z_weak, 6)})

# ---------------------------------------------------------------------------
# W3. Data processing: I(c(X); Y) <= I(X; Y), with a coarsening that hides all.
# ---------------------------------------------------------------------------


def mutual_information(joint):
    px, py = {}, {}
    for (x, y), p in joint.items():
        px[x] = px.get(x, 0.0) + p
        py[y] = py.get(y, 0.0) + p
    return sum(p * math.log2(p / (px[x] * py[y])) for (x, y), p in joint.items() if p > 0)


def coarsen(joint, c):
    out = {}
    for (x, y), p in joint.items():
        out[(c(x), y)] = out.get((c(x), y), 0.0) + p
    return out


joint = {(x, x % 2): 0.25 for x in range(4)}
fine = mutual_information(joint)
coarse = mutual_information(coarsen(joint, lambda x: int(x >= 2)))
parity = mutual_information(coarsen(joint, lambda x: x % 2))
check("W3a_coarsening_hides_everything", abs(fine - 1.0) < 1e-12 and abs(coarse) < 1e-12,
      {"I(X;Y) bits": fine, "I(1[X>=2];Y) bits": coarse, "I(X mod 2;Y) bits": parity})

rng = random.Random(20261204)
worst = 0.0
for _ in range(2000):
    nx, ny = rng.randint(2, 6), rng.randint(2, 5)
    w = [[rng.random() for _ in range(ny)] for _ in range(nx)]
    s = sum(map(sum, w))
    jt = {(i, j): w[i][j] / s for i in range(nx) for j in range(ny)}
    labels = [rng.randint(0, nx - 2) for _ in range(nx)]
    gap = mutual_information(coarsen(jt, lambda x: labels[x])) - mutual_information(jt)
    worst = max(worst, gap)
check("W3b_no_coarsening_raises_information", worst <= 1e-12,
      {"random joints": 2000, "largest I(c(X);Y) - I(X;Y)": worst})

# ---------------------------------------------------------------------------
# W4. Exact lumpability onto the same quotient chain, different fine currents.
# States {0, 1, 2}; blocks X = {0}, Y = {1, 2}. Exact rational arithmetic.
# ---------------------------------------------------------------------------
F = Fraction
p, r, s = F(2, 5), F(1, 4), F(1, 5)
A = [[1 - p, p / 2, p / 2],
     [r, 1 - r - s, s],
     [r, s, 1 - r - s]]
B = [[1 - p, p, 0],
     [r, 1 - r - s, s],
     [r, 0, 1 - r]]
blocks = [[0], [1, 2]]


def lumped(P):
    Q = [[None, None], [None, None]]
    for bi, bk in enumerate(blocks):
        for bj, bl in enumerate(blocks):
            rows = {sum(P[i][j] for j in bl) for i in bk}
            if len(rows) != 1:
                return None
            Q[bi][bj] = rows.pop()
    return Q


def stationary3(P):
    # Solve pi P = pi, sum pi = 1, by Gaussian elimination in rationals.
    n = 3
    M = [[P[j][i] - (1 if i == j else 0) for j in range(n)] for i in range(n)]
    M[-1] = [F(1)] * n
    b = [F(0)] * (n - 1) + [F(1)]
    for col in range(n):
        piv = next(rw for rw in range(col, n) if M[rw][col] != 0)
        M[col], M[piv] = M[piv], M[col]
        b[col], b[piv] = b[piv], b[col]
        for rw in range(n):
            if rw != col and M[rw][col] != 0:
                fac = M[rw][col] / M[col][col]
                M[rw] = [a - fac * c for a, c in zip(M[rw], M[col])]
                b[rw] -= fac * b[col]
    return [b[i] / M[i][i] for i in range(n)]


QA, QB = lumped(A), lumped(B)
piA, piB = stationary3(A), stationary3(B)
current = lambda P, pi: pi[1] * P[1][2] - pi[2] * P[2][1]
check("W4a_both_lump_to_same_chain", QA is not None and QA == QB,
      {"Q": [[str(x) for x in row] for row in QA] if QA else None})
check("W4b_same_quotient_stationary_law", piA[0] == piB[0] and piA[1] + piA[2] == piB[1] + piB[2],
      {"pi_A": [str(x) for x in piA], "pi_B": [str(x) for x in piB]})
check("W4c_fine_current_differs", current(A, piA) == 0 and current(B, piB) != 0,
      {"J_12 under A": str(current(A, piA)), "J_12 under B": str(current(B, piB))})

# ---------------------------------------------------------------------------
# W5. Criticality-asymmetry incomparability on a two-basin landscape.
# Basins B1 = {1a, 1b}, B2 = {2a, 2b}, saddle barrier Delta_E = 4.0, horizon H = 20.
# Deep-attractor observer: beta_loc = 2.0 (fine intra-basin readout, exponentially
# suppressed cross-basin escape). Near-critical hilltop observer: beta_crit = 0.05
# (high cross-basin visibility, coarse basin-only quotient hiding micro-states).
# ---------------------------------------------------------------------------
DELTA_E = 4.0
HORIZON = 20
BETA_LOC = 2.0
BETA_CRIT = 0.05

p_cross_loc = 0.5 * math.exp(-BETA_LOC * DELTA_E)
tau_cross_loc = 1.0 / p_cross_loc
vis_loc = 1.0 - (1.0 - p_cross_loc) ** HORIZON

p_cross_crit = 0.5 * math.exp(-BETA_CRIT * DELTA_E)
tau_cross_crit = 1.0 / p_cross_crit
vis_crit = 1.0 - (1.0 - p_cross_crit) ** HORIZON

# Conditional intra-basin mutual information inside B1 = {1a, 1b} (uniform micro-states)
b1_joint = {(0, 0): 0.5, (1, 1): 0.5}  # (micro_state, intra_basin_stake)
mi_loc_intra = mutual_information(b1_joint)
mi_crit_intra = mutual_information(coarsen(b1_joint, lambda x: 0))  # hilltop merges B1

# Epistemic standing pair (intra-basin depth >= 0.5 bit, cross-basin visibility >= 0.5)
st_loc = (int(mi_loc_intra >= 0.5), int(vis_loc >= 0.5))
st_crit = (int(mi_crit_intra >= 0.5), int(vis_crit >= 0.5))
st_paired = (max(st_loc[0], st_crit[0]), max(st_loc[1], st_crit[1]))

check("W5a_deep_attractor_depth_and_barrier",
      abs(mi_loc_intra - 1.0) < 1e-12 and vis_loc < 0.005 and tau_cross_loc > 5900.0,
      {"p_cross_loc": round(p_cross_loc, 8), "tau_cross_loc": round(tau_cross_loc, 2),
       "P_cross_H20_loc": round(vis_loc, 6), "I_intra_loc_bits": mi_loc_intra})
check("W5b_critical_ridge_breadth_and_flattening",
      vis_crit > 0.9999 and tau_cross_crit < 2.5 and abs(mi_crit_intra) < 1e-12,
      {"p_cross_crit": round(p_cross_crit, 6), "tau_cross_crit": round(tau_cross_crit, 4),
       "P_cross_H20_crit": round(vis_crit, 6), "I_intra_crit_bits": mi_crit_intra})
check("W5c_incomparable_regimes_paired_dominance",
      st_loc == (1, 0) and st_crit == (0, 1)
      and (not leq(st_loc, st_crit)) and (not leq(st_crit, st_loc))
      and st_paired == (1, 1) and leq(st_loc, st_paired) and leq(st_crit, st_paired),
      {"standing_local_attractor": st_loc, "standing_critical_ridge": st_crit,
       "standing_paired_colegislative": st_paired})

# ---------------------------------------------------------------------------
# W6. Procedural-horizon truncation and retention-qualification noncommutativity.
# Multi-step trajectory states (r, v, w, e): record retained, prior voice,
# intermediate repair, terminal disposition.
# ---------------------------------------------------------------------------
gamma_1 = (("prior_voice", (1, 1, 0, 0)),
           ("repair_verify", (1, 1, 1, 0)),
           ("adjudicate_open", (1, 1, 1, 1)),
           ("archive_summary", (0, 1, 1, 1)))
gamma_2 = (("bypass_voice", (1, 0, 0, 0)),
           ("skip_repair", (1, 0, 0, 0)),
           ("adjudicate_open", (1, 0, 0, 1)),
           ("archive_summary", (0, 0, 0, 1)))


def pi_end(gamma):
    r_m, _v, _w, e_m = gamma[-1][1]
    return (r_m, e_m)


def j_proc(gamma):
    _r, v_m, w_m, e_m = gamma[-1][1]
    return int(v_m == 1 and w_m == 1 and e_m == 1)


proc_joint = {("gamma_1", j_proc(gamma_1)): 0.5, ("gamma_2", j_proc(gamma_2)): 0.5}
mi_full_traj = mutual_information(proc_joint)
mi_trunc_end = mutual_information(coarsen(proc_joint, lambda g: pi_end(gamma_1 if g == "gamma_1" else gamma_2)))

check("W6a_endpoint_collision_hides_procedural_justice",
      pi_end(gamma_1) == pi_end(gamma_2) == (0, 1)
      and j_proc(gamma_1) == 1 and j_proc(gamma_2) == 0,
      {"pi_end(gamma_1)": pi_end(gamma_1), "pi_end(gamma_2)": pi_end(gamma_2),
       "J_proc(gamma_1)": j_proc(gamma_1), "J_proc(gamma_2)": j_proc(gamma_2)})
check("W6b_truncated_horizon_zero_information",
      abs(mi_full_traj - 1.0) < 1e-12 and abs(mi_trunc_end) < 1e-12,
      {"I(Gamma; J_proc) bits": mi_full_traj, "I(pi_end(Gamma); J_proc) bits": mi_trunc_end})


# Retention-qualification noncommutativity on (r, q, e) in {0, 1}^3
def op_Q(x):
    r_val, q_val, _e_val = x
    return (r_val, q_val, r_val * q_val)


def op_D(x):
    _r_val, q_val, e_val = x
    return (0, q_val, e_val)


all_states = list(itertools.product((0, 1), repeat=3))
noncomm_states = [x for x in all_states if op_D(op_Q(x)) != op_Q(op_D(x))]
check("W6c_retention_qualification_noncommutativity",
      noncomm_states == [(1, 1, 0), (1, 1, 1)]
      and op_D(op_Q((1, 1, 0))) == (0, 1, 1)
      and op_Q(op_D((1, 1, 0))) == (0, 1, 0),
      {"total_states": len(all_states), "noncommuting_states": noncomm_states,
       "D(Q(1,1,0))": op_D(op_Q((1, 1, 0))), "Q(D(1,1,0))": op_Q(op_D((1, 1, 0)))})

REPORT["summary"] = {"checks": len(REPORT), "failed": FAILURES}
print(json.dumps(REPORT, indent=2, default=str))
sys.exit(1 if FAILURES else 0)
