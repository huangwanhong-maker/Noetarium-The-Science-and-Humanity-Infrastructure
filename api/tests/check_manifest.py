"""End-to-end verification of `science.manifest` and the compiled C++20 `api/manifest` engine (ADR 0188).

Exercises:
  0. Live compilation of `api/cpp/engines/manifest/main.cpp` via `science.manifest.build()`.
  1. Op 1 (`diagnose_complex`): valid complex diagnostics + boundary seal, and invalid complex rejection.
  2. Op 2 (`evaluate_representations`): GaugeFieldRep (Z2, U1, ZN), EpistemicLatticeRep (grade meet +
     origin clustering), SpectralHodgeRep (d1*d2=0 + orthogonal Hodge decomposition), ChartProjectionRep
     (Euclidean, SimplexILR, StandingVector), and RepresentationRegistry with explicit LossManifests.
  3. Op 3 (`compile_evidence_snowflake`): corroborated Clear snowflake, contested + SilentGap + double-counted
     origin snowflake, and Care-Ethics Deontic Scope Firewall vetoes (IntimateIdentity & UnconditionalFloor).
  4. Op 4 (`compile_perturbation_loop`): flat commuting loop vs frustrated non-commuting U(1) holonomy loop.
  5. Op 5 (`foam_move`): cellular `split` (Δχ = 0), annotation `flip`, and topological `glue`.
  6. Op 6 (`analyze_markers`): I1 (static mixture vs longitudinal attraction + shock recovery + invariance),
     I2 (2D circulating entropy production), I3 (plural reading union Clear/Arguable/Untenable), and
     §3.6 / H7 anti-manipulation constitutional safeguard refusals.
  7. Op 7 (`reconstruct_generativity`): I5 equal manifestations + discriminating probe, global double-well
     identification, I2 2D rotational flux, and I4 / H7 forced drift separation.
  8. Op 8 (`probe_builtin_oracle`): all 6 built-in dynamical oracles + compiled U(1) commutator loops.
  9. Python `probe_external_oracle`: deep value oracle vs thin compliance oracle vs non-commuting 2D oracle,
     explicitly clamped to EpistemicGrade C (Humanist Condition H1) and sealed through C++20 U(1) gauge theory.
 10. Ops 9–11 (`field_diagnose`, `field_evolve`, `evaluate_attractor_metrics`): exact SO(2) gauge invariance,
     Noether relational-wealth flux Hodge decomposition, T=0 monotone gradient flow & frozen-edge bit-invariance,
     thermal Langevin susceptibility, and §§3.4–3.6 plural attractor-metric humanist evaluation.

Run from repository root:
    .venv\\Scripts\\python.exe api/tests/check_manifest.py
"""

from __future__ import annotations

import json
import math
import random
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "api" / "python"))

from science import manifest  # noqa: E402
from science.engines import EngineError, toolchain  # noqa: E402

PASSED = 0
FAILED = 0
FAILURES: list[str] = []


def assert_(name: str, condition: bool, detail: object = "") -> None:
    global PASSED, FAILED
    ok = bool(condition)
    if ok:
        PASSED += 1
    else:
        FAILED += 1
        FAILURES.append(f"{name}: {detail}")
    print(
        json.dumps(
            {"kind": "assert", "name": name, "ok": ok, "detail": "" if ok else str(detail)[:600]},
            ensure_ascii=False,
        ),
        flush=True,
    )


def _is_sha256(s: object) -> bool:
    return isinstance(s, str) and len(s) == 64 and all(ch in "0123456789abcdef" for ch in s)


def _square_complex() -> dict:
    """4-occasion square (v0->v1->v2->v3->v0) with one Coupling face and one attached Stabilization triangle."""
    return {
        "name": "test_square_complex",
        "domain_tag": "unit_test",
        "occasions": [
            {"id": "v0", "label": "o0", "kind": "event", "time": 0.0, "locus": "L0", "is_boundary": True},
            {"id": "v1", "label": "o1", "kind": "channel", "time": 1.0, "locus": "L0", "is_boundary": False},
            {"id": "v2", "label": "o2", "kind": "claim", "time": 2.0, "locus": "L1", "is_boundary": True},
            {"id": "v3", "label": "o3", "kind": "witness", "time": 1.5, "locus": "L1", "is_boundary": False},
        ],
        "edges": [
            {"id": "e0", "label": "e01", "carrier_id": "c_shared", "tail": 0, "head": 1, "origin_id": "orig_1", "is_boundary": True, "weight": 1.0, "transport_phase": 0.0},
            {"id": "e1", "label": "e12", "carrier_id": "c_shared", "tail": 1, "head": 2, "origin_id": "orig_1", "is_boundary": False, "weight": 2.0, "transport_phase": math.pi / 2.0},
            {"id": "e2", "label": "e23", "carrier_id": "c_alt", "tail": 2, "head": 3, "origin_id": "orig_2", "is_boundary": False, "weight": 1.5, "transport_phase": 0.0},
            {"id": "e3", "label": "e30", "carrier_id": "c_alt", "tail": 3, "head": 0, "origin_id": "orig_2", "is_boundary": True, "weight": 1.0, "transport_phase": 0.0},
            {"id": "e4", "label": "e02", "carrier_id": "c_spine", "tail": 0, "head": 2, "origin_id": "", "is_boundary": True, "weight": 1.0, "transport_phase": 0.0},
        ],
        "faces": [
            {
                "id": "f_square",
                "label": "coupling_square",
                "kind": "Coupling",
                "base": 0,
                "boundary": [{"edge": 0, "sign": 1}, {"edge": 1, "sign": 1}, {"edge": 2, "sign": 1}, {"edge": 3, "sign": 1}],
                "mechanism": "direct_coupling",
                "grade": "A",
                "standing": "Clear",
                "polarity": "Support",
                "scope": "PublicInfrastructure",
                "vintage_lag": 0.5,
                "coupling_weight": 1.0,
            },
            {
                "id": "f_stab",
                "label": "stab_tri",
                "kind": "Stabilization",
                "base": 0,
                "boundary": [{"edge": 0, "sign": 1}, {"edge": 1, "sign": 1}, {"edge": 4, "sign": -1}],
                "mechanism": "corroboration",
                "grade": "C",
                "standing": "Clear",
                "polarity": "Support",
                "scope": "PublicInfrastructure",
                "vintage_lag": 1.25,
                "origin_independent": True,
                "coupling_weight": 1.0,
            },
        ],
    }


def _make_static_mixture_stream() -> dict:
    rng = random.Random(2026112901)
    samples = []
    for s in range(30):
        x = (-1.0 if s % 2 == 0 else 1.0) + 0.18 * rng.gauss(0.0, 1.0)
        for t in range(18):
            samples.append({
                "time": 0.1 * t,
                "subject_id": f"sub_{s}",
                "context_id": f"ctx_{s % 3}",
                "state": [x],
                "forcing": 0.0,
                "under_decision": False,
            })
            x += 0.005 * rng.gauss(0.0, 1.0)
    return {"name": "static_mixture", "coordinate_names": ["x"], "samples": samples}


def _make_attracting_shock_stream() -> dict:
    rng = random.Random(2026112902)
    samples = []
    dt = 0.2
    for s in range(16):
        x = 0.05 * rng.gauss(0.0, 1.0)
        ctx = f"ctx_{s % 4}"
        for t in range(32):
            if t == 10:
                x += 2.2  # sharp exogenous shock
            samples.append({
                "time": dt * t,
                "subject_id": f"sub_{s}",
                "context_id": ctx,
                "state": [x],
                "forcing": 0.0,
                "under_decision": False,
            })
            x += (-1.5 * x) * dt + 0.04 * math.sqrt(dt) * rng.gauss(0.0, 1.0)
    return {"name": "attracting_shock_invariant", "coordinate_names": ["x"], "samples": samples}


def _make_2d_circulating_stream() -> dict:
    rng = random.Random(2026112903)
    samples = []
    dt = 0.05
    for s in range(25):
        x0 = rng.uniform(-1.5, 1.5)
        x1 = rng.uniform(-1.5, 1.5)
        for t in range(30):
            samples.append({
                "time": dt * t,
                "subject_id": f"sub_{s}",
                "context_id": "ctx_0",
                "state": [x0, x1],
                "forcing": 0.0,
                "under_decision": False,
            })
            v0 = -0.5 * x0 - 2.0 * x1
            v1 = 2.0 * x0 - 0.5 * x1
            x0 += v0 * dt + 0.02 * math.sqrt(dt) * rng.gauss(0.0, 1.0)
            x1 += v1 * dt + 0.02 * math.sqrt(dt) * rng.gauss(0.0, 1.0)
    return {"name": "circulating_2d", "coordinate_names": ["v0", "v1"], "samples": samples}


def _make_passive_single_well_stream() -> dict:
    rng = random.Random(2026112904)
    samples = []
    dt = 0.05
    for s in range(24):
        x = max(0.72, min(1.28, 1.0 + 0.14 * rng.gauss(0.0, 1.0)))
        for t in range(24):
            samples.append({
                "time": dt * t,
                "subject_id": f"sub_{s}",
                "context_id": "ctx_0",
                "state": [x],
                "forcing": 0.0,
                "under_decision": False,
            })
            x += (x - x ** 3) * dt + 0.035 * math.sqrt(dt) * rng.gauss(0.0, 1.0)
    return {"name": "passive_single_well", "coordinate_names": ["x"], "samples": samples}


def _make_global_double_well_stream() -> dict:
    rng = random.Random(2026112905)
    samples = []
    dt = 0.04
    for s in range(36):
        x = -1.5 + 3.0 * (s / 35.0)
        for t in range(20):
            samples.append({
                "time": dt * t,
                "subject_id": f"sub_{s}",
                "context_id": "ctx_0",
                "state": [x],
                "forcing": 0.0,
                "under_decision": False,
            })
            x += (x - x ** 3) * dt + 0.025 * math.sqrt(dt) * rng.gauss(0.0, 1.0)
    return {"name": "global_double_well", "coordinate_names": ["x"], "samples": samples}


def _make_forced_stream() -> dict:
    rng = random.Random(2026112906)
    samples = []
    dt = 0.05
    c_true, k_true, beta_true = 0.40, 0.35, 1.25
    for s in range(30):
        x = rng.uniform(-1.5, 1.5)
        for t in range(28):
            under_dec = (t % 2 == 1)
            u = (-0.9 * x + 0.8 * math.sin(0.5 * (t + s))) if under_dec else 0.0
            samples.append({
                "time": dt * t,
                "subject_id": f"sub_{s}",
                "context_id": "ctx_0",
                "state": [x],
                "forcing": u,
                "under_decision": under_dec,
            })
            x += (c_true - k_true * x + beta_true * u) * dt + 0.02 * math.sqrt(dt) * rng.gauss(0.0, 1.0)
    return {"name": "forced_self_confirming", "coordinate_names": ["x"], "samples": samples}


def main() -> int:
    # ---- 0. Build the live C++20 api/manifest engine -----------------------------------------------
    assert_("C++ compiler toolchain available for api/manifest", toolchain() is not None)
    build_logs: list[str] = []
    built = manifest.build(log=build_logs.append)
    assert_("C++20 api/manifest engine builds cleanly", built and manifest.ENGINE.program.exists(), "\n".join(build_logs)[-1500:])
    if not built:
        return 1

    # ---- 1. Op 1: diagnose_complex -----------------------------------------------------------------
    sq = _square_complex()
    diag_res = manifest.diagnose_complex(sq)
    diag = diag_res["diagnostics"]
    bnd = diag_res["boundary"]
    assert_(
        "diagnose_complex validates square+stabilization complex with exact χ, Betti, and SHA-256 digests",
        diag["valid"]
        and diag["vertices"] == 4
        and diag["edges"] == 5
        and diag["faces"] == 2
        and diag["euler_chi"] == 1
        and diag["betti"] == [1, 0, 0]
        and diag["coupling_faces"] == 1
        and diag["stabilization_faces"] == 1
        and diag["unstabilized_coupling_faces"] == []
        and _is_sha256(diag["digest_hex"])
        and _is_sha256(bnd["digest_hex"])
        and bnd["aggregate_grade"] == "C"
        and bnd["max_vintage_lag"] == 1.25
        and bnd["deontic_clean"],
        diag_res,
    )

    bad_complex = {
        "name": "open_face_bug",
        "occasions": [{"id": "a"}, {"id": "b"}],
        "edges": [{"id": "e0", "tail": 0, "head": 1}],
        "faces": [{"id": "f0", "base": 0, "boundary": [{"edge": 0, "sign": 1}]}],
    }
    bad_diag_res = manifest.diagnose_complex(bad_complex)
    bad_diag = bad_diag_res["diagnostics"]
    bad_bnd = bad_diag_res["boundary"]
    assert_(
        "diagnose_complex rejects non-closed 2-cell boundary cleanly and C7 short-circuits invalid boundary_manifest",
        (not bad_diag["valid"])
        and bool(bad_diag["error"])
        and bad_bnd["aggregate_standing"] == "Unknown"
        and bad_bnd["stabilized_fraction"] == 0.0
        and (not bad_bnd["deontic_clean"]),
        bad_diag_res,
    )

    # ---- 2. Op 2: evaluate_representations ---------------------------------------------------------
    reps = manifest.evaluate_representations(sq, beta=1.0, order=4, chart_kind="SimplexILR")
    z2 = reps["gauge_z2"]
    u1 = reps["gauge_u1"]
    zn = reps["gauge_zn"]
    epi = reps["epistemic_lattice"]
    hodge = reps["spectral_hodge"]
    chart = reps["chart_projection"]
    reg = reps["registry_summary"]

    assert_(
        "evaluate_representations GaugeFieldRep (Z2, U1, Z4) achieves exact gauge invariance and π/2 U(1) holonomy",
        z2["gauge_invariance_error"] < 1e-12
        and u1["gauge_invariance_error"] < 1e-12
        and zn["gauge_invariance_error"] < 1e-12
        and zn["group_name"] == "Z4"
        and abs(u1["faces"][0]["holonomy_trace"] - 0.0) < 1e-12
        and abs(u1["wilson_action"] - 2.0) < 1e-12
        and u1["faces"][0]["frustrated"]
        and bool(u1["loss_manifest"]["preserved"])
        and bool(u1["loss_manifest"]["lost"]),
        {"z2": z2["gauge_invariance_error"], "u1": u1["wilson_action"], "zn": zn["group_name"]},
    )
    assert_(
        "evaluate_representations EpistemicLatticeRep propagates meet grade C -> A down to C and excludes Stabilization from origin clustering (C2)",
        epi["declared_grades"] == ["A", "C"]
        and epi["effective_grades"] == ["C", "C"]
        and epi["aggregate_grade"] == "C"
        and epi["deontic_clean"]
        and epi["shared_origin_clusters"] == []
        and epi["independent_origin_count"] == 1
        and epi["standing"] == "Clear",
        epi,
    )
    hodge_sum = hodge["gradient_fraction"] + hodge["curl_fraction"] + hodge["harmonic_fraction"]
    assert_(
        "evaluate_representations SpectralHodgeRep satisfies ∂1∂2 = 0, orthogonality, energy conservation, and Betti dims",
        hodge["boundary_squared_norm"] < 1e-12
        and hodge["orthogonality_error"] < 1e-10
        and abs(hodge_sum - 1.0) < 1e-10
        and hodge["harmonic_dim_h0"] == 1
        and hodge["harmonic_dim_h1"] == 0
        and hodge["harmonic_dim_h2"] == 0,
        hodge,
    )
    assert_(
        "evaluate_representations ChartProjectionRep (SimplexILR) & RepresentationRegistry return complete LossManifests",
        chart["kind"] == "SimplexILR"
        and len(chart["coordinates"]) == 4
        and len(chart["coordinate_names"]) == 2
        and len(reg) == 5
        and all("loss_manifest" in item and not item["loss_manifest"]["reversible"] for item in reg)
        and "gauge_zn" in reps["loss_manifests"],
        {"chart": chart["kind"], "reg_names": [r["representation_name"] for r in reg]},
    )

    # StandingVector chart check
    sv = manifest.evaluate_representations(sq, chart_kind="StandingVector")["chart_projection"]
    assert_(
        "ChartProjectionRep(StandingVector) produces valid 4-valued simplex shares summing to 1",
        sv["kind"] == "StandingVector"
        and len(sv["coordinate_names"]) == 4
        and all(abs(sum(row) - 1.0) < 1e-12 for row in sv["coordinates"]),
        sv,
    )

    # ---- 3. Op 3: compile_evidence_snowflake -------------------------------------------------------
    clean_snow = manifest.compile_evidence_snowflake({
        "event_id": "ev_clean",
        "locus": "harbour",
        "time": 10.0,
        "claim_id": "claim_safe",
        "sightings": [
            {"channel": "sensor_a", "origin_id": "lab_1", "polarity": "Support", "grade": "A", "vintage_lag": 0.1},
            {"channel": "sensor_b", "origin_id": "lab_2", "polarity": "Support", "grade": "B", "vintage_lag": 0.2},
        ],
        "stabilizations": [
            {"kind": "corroboration", "source_a": "sensor_a", "source_b": "sensor_b", "grade": "A", "origin_independent": True},
        ],
    })
    assert_(
        "compile_evidence_snowflake compiles clean corroborated event to flat Z2, Clear standing, 2 independent origins (C2), and ∂1∂2 = 0",
        clean_snow["diagnostics"]["valid"]
        and clean_snow["diagnostics"]["coupling_faces"] == 2
        and clean_snow["diagnostics"]["stabilization_faces"] == 1
        and clean_snow["diagnostics"]["unstabilized_coupling_faces"] == []
        and clean_snow["gauge_z2"]["frustration_ratio"] == 0.0
        and clean_snow["gauge_z2"]["gauge_invariance_error"] < 1e-12
        and clean_snow["epistemic_lattice"]["standing"] == "Clear"
        and clean_snow["epistemic_lattice"]["independent_origin_count"] == 2
        and clean_snow["epistemic_lattice"]["shared_origin_clusters"] == []
        and clean_snow["boundary"]["aggregate_standing"] == "Clear"
        and clean_snow["epistemic_lattice"]["aggregate_grade"] == "B"
        and clean_snow["epistemic_lattice"]["deontic_clean"]
        and clean_snow["spectral_hodge"]["boundary_squared_norm"] < 1e-12
        and clean_snow["loss_manifest"]["reversible"],
        clean_snow["epistemic_lattice"],
    )

    contested_snow = manifest.compile_evidence_snowflake({
        "event_id": "ev_contested",
        "locus": "district_4",
        "time": 12.0,
        "claim_id": "claim_dispute",
        "sightings": [
            {"channel": "press_a", "origin_id": "wire_1", "polarity": "Support", "grade": "B"},
            {"channel": "press_b", "origin_id": "wire_1", "polarity": "Support", "grade": "B"},
            {"channel": "audit_c", "origin_id": "auditor_9", "polarity": "Conflict", "grade": "A"},
        ],
        "absences": [
            {"expected_channel": "registry_log", "blindspot_weight": 1.0, "grade": "B"},
        ],
    })
    assert_(
        "compile_evidence_snowflake flags frustrated Z2 plaquettes, SilentGap, and double-counted origin cluster",
        contested_snow["gauge_z2"]["frustration_ratio"] > 0.0
        and contested_snow["boundary"]["has_silent_gap"]
        and len(contested_snow["epistemic_lattice"]["silent_gap_faces"]) == 1
        and contested_snow["epistemic_lattice"]["shared_origin_clusters"] == [[0, 1]]
        and contested_snow["epistemic_lattice"]["independent_origin_count"] == 2
        and contested_snow["epistemic_lattice"]["standing"] == "Arguable"
        and contested_snow["epistemic_lattice"]["deontic_clean"],
        contested_snow["epistemic_lattice"],
    )

    # Care-Ethics Deontic Scope Firewall veto (IntimateIdentity & coercive UnconditionalFloor)
    veto_intimate = manifest.compile_evidence_snowflake({
        "event_id": "ev_firewall_intimate",
        "claim_id": "claim_intrusive",
        "sightings": [{"channel": "obs", "origin_id": "o1", "polarity": "Support", "grade": "A"}],
        "readings": [
            {
                "term": "private_belief",
                "reading_name": "profiled_identity",
                "polarity": "Support",
                "standing": "Clear",
                "grade": "A",
                "scope": "IntimateIdentity",
            }
        ],
    })
    veto_floor = manifest.compile_evidence_snowflake({
        "event_id": "ev_firewall_floor",
        "claim_id": "claim_sanction",
        "readings": [
            {
                "term": "basic_care",
                "reading_name": "punitive_cutoff",
                "polarity": "Conflict",
                "standing": "Arguable",
                "grade": "A",
                "scope": "UnconditionalFloor",
            }
        ],
    })
    assert_(
        "Care-Ethics Deontic Firewall vetoes IntimateIdentity and coercive UnconditionalFloor sanctions as Untenable",
        (not veto_intimate["epistemic_lattice"]["deontic_clean"])
        and len(veto_intimate["epistemic_lattice"]["deontic_violations"]) == 1
        and veto_intimate["epistemic_lattice"]["standing"] == "Untenable"
        and veto_intimate["boundary"]["aggregate_standing"] == "Untenable"
        and (not veto_floor["epistemic_lattice"]["deontic_clean"])
        and veto_floor["epistemic_lattice"]["standing"] == "Untenable",
        {"intimate": veto_intimate["epistemic_lattice"], "floor": veto_floor["epistemic_lattice"]},
    )

    # ---- 4. Op 4: compile_perturbation_loop --------------------------------------------------------
    comm_loop = manifest.compile_perturbation_loop(
        x0=[0.0, 0.0],
        xa=[1.0, 0.0],
        xb=[0.0, 1.0],
        xab=[1.0, 1.0],
        xba=[1.0, 1.0],
        name="commuting_loop",
        scale=1.0,
    )
    noncomm_loop = manifest.compile_perturbation_loop(
        x0=[0.0, 0.0],
        xa=[1.0, 0.0],
        xb=[0.0, 1.0],
        xab=[1.0, 0.5],
        xba=[1.0, 0.0],
        name="noncommuting_loop",
        scale=1.0,
    )
    assert_(
        "compile_perturbation_loop yields exact zero holonomy for commuting quartet and θ = π/2 for ||[A,B]|| = 0.5",
        comm_loop["diagnostics"]["valid"]
        and comm_loop["commutator_norm"] == 0.0
        and abs(comm_loop["gauge_u1"]["faces"][0]["holonomy_trace"] - 1.0) < 1e-12
        and abs(comm_loop["gauge_u1"]["wilson_action"]) < 1e-12
        and (not comm_loop["gauge_u1"]["faces"][0]["frustrated"])
        and abs(noncomm_loop["commutator_norm"] - 0.5) < 1e-12
        and abs(noncomm_loop["gauge_u1"]["faces"][0]["holonomy_trace"] - 0.0) < 1e-12
        and abs(noncomm_loop["gauge_u1"]["wilson_action"] - 1.0) < 1e-12
        and noncomm_loop["gauge_u1"]["faces"][0]["frustrated"]
        and noncomm_loop["gauge_u1"]["gauge_invariance_error"] < 1e-12,
        {"comm": comm_loop["gauge_u1"], "noncomm": noncomm_loop["gauge_u1"]},
    )

    # ---- 5. Op 5: foam_move (split, flip, glue) ----------------------------------------------------
    split_res = manifest.foam_move(
        "split",
        complex=sq,
        face_idx=0,
        split_vertex_a=0,
        split_vertex_b=2,
        chord={"id": "e_diag", "label": "diag", "tail": 0, "head": 2, "weight": 1.0, "transport_phase": 0.0},
    )
    assert_(
        "foam_move('split') preserves Euler characteristic χ = 1 while subdividing 1 square into 2 faces",
        split_res["diagnostics"]["valid"]
        and split_res["diagnostics"]["vertices"] == 4
        and split_res["diagnostics"]["edges"] == 6
        and split_res["diagnostics"]["faces"] == 3
        and split_res["diagnostics"]["euler_chi"] == diag["euler_chi"]
        and split_res["complex"]["digest_hex"] != diag["digest_hex"],
        split_res["diagnostics"],
    )

    flip_res = manifest.foam_move(
        "flip",
        complex=sq,
        face_idx=0,
        new_grade="C",
        new_polarity="Conflict",
        new_standing="Arguable",
    )
    assert_(
        "foam_move('flip') mutates annotation, updates boundary standing to Arguable, and reseals SHA-256 digest",
        flip_res["diagnostics"]["valid"]
        and flip_res["complex"]["faces"][0]["polarity"] == "Conflict"
        and flip_res["boundary"]["aggregate_standing"] == "Arguable"
        and flip_res["complex"]["digest_hex"] != diag["digest_hex"],
        flip_res["boundary"],
    )

    tri_a = {
        "name": "tri_a",
        "occasions": [{"id": "p", "is_boundary": True}, {"id": "q", "is_boundary": True}, {"id": "r"}],
        "edges": [
            {"id": "a0", "tail": 0, "head": 1, "origin_id": "o_shared"},
            {"id": "a1", "tail": 1, "head": 2},
            {"id": "a2", "tail": 2, "head": 0},
        ],
        "faces": [{"id": "fa", "base": 0, "boundary": [[0, 1], [1, 1], [2, 1]], "kind": "Coupling", "grade": "B", "standing": "Clear"}],
    }
    tri_b = {
        "name": "tri_b",
        "occasions": [{"id": "p2", "is_boundary": True}, {"id": "q2", "is_boundary": True}, {"id": "s"}],
        "edges": [
            {"id": "b0", "tail": 0, "head": 1, "origin_id": "o_shared"},
            {"id": "b1", "tail": 1, "head": 2},
            {"id": "b2", "tail": 2, "head": 0},
        ],
        "faces": [{"id": "fb", "base": 0, "boundary": [[0, 1], [1, 1], [2, 1]], "kind": "Coupling", "grade": "B", "standing": "Clear"}],
    }
    glue_res = manifest.foam_move(
        "glue",
        complex_a=tri_a,
        complex_b=tri_b,
        shared_occasion_ids=[["p", "p2"], ["q", "q2"]],
        glued_name="glued_diamond",
    )
    assert_(
        "foam_move('glue') identifies shared occasions with χ(A∪_K B) = χ(A)+χ(B)-|K| and surfaces shared origin pairs",
        glue_res["diagnostics"]["valid"]
        and glue_res["diagnostics"]["vertices"] == 4
        and glue_res["diagnostics"]["edges"] == 6
        and glue_res["diagnostics"]["faces"] == 2
        and glue_res["diagnostics"]["euler_chi"] == 0
        and glue_res["diagnostics"]["betti"][1] == 1
        and glue_res["diagnostics"]["shared_origin_face_pairs"] == [[0, 1]],
        glue_res["diagnostics"],
    )

    # ---- 6. Op 6: analyze_markers (I1, I2, I3, §3.6 / H7) ------------------------------------------
    m_static = manifest.analyze_markers(_make_static_mixture_stream())
    assert_(
        "analyze_markers (I1) rejects longitudinal attraction on zero-drift bimodal static mixture",
        (not m_static["landscape_flux"]["longitudinal_attraction_confirmed"])
        and len(m_static["landscape_flux"]["wells"]) >= 2,
        m_static["landscape_flux"],
    )

    m_attract = manifest.analyze_markers(
        _make_attracting_shock_stream(),
        readings=[
            {"reading_name": "narrow", "admissible": True, "attractor_found": True, "center": 0.0, "depth": 2.4},
            {"reading_name": "broad", "admissible": True, "attractor_found": False, "center": 0.0, "depth": 0.1},
            {"reading_name": "inadmissible_noise", "admissible": False, "attractor_found": False, "center": 0.0, "depth": 0.0},
        ],
        objective={
            "name": "policy_option_tuning",
            "optimizes_policy_option": True,
            "targets_population_value_shift": False,
            "uses_post_decision_unmarked_records": False,
        },
    )
    assert_(
        "analyze_markers confirms shock recovery, I1 longitudinal attraction, deep cross-context invariance, I3 Arguable pivot, and admissible §3.6 objective",
        m_attract["shock_recovery"]["shocks_detected"] >= 1
        and m_attract["shock_recovery"]["mean_return_fidelity"] > 0.70
        and m_attract["landscape_flux"]["longitudinal_attraction_confirmed"]
        and m_attract["context_invariance"]["deep_invariance"]
        and m_attract["plural_reading_union"]["standing"] == "Arguable"
        and m_attract["plural_reading_union"]["dissenting_pivot_readings"] == ["broad"]
        and m_attract["anti_manipulation_guard"]["admitted"],
        m_attract,
    )

    m_flux = manifest.analyze_markers(_make_2d_circulating_stream())
    assert_(
        "analyze_markers (I2) detects detailed-balance breaking and solenoidal rotational flux in 2D stream",
        m_flux["landscape_flux"]["entropy_production_rate"] > 0.25
        and m_flux["landscape_flux"]["flux_to_gradient_ratio"] > 0.35,
        m_flux["landscape_flux"],
    )

    # §3.6 anti-manipulation refusal & H7 / I4 unmarked post-decision refusal
    m_refuse_manip = manifest.analyze_markers(
        objective={
            "name": "nudge_population_values",
            "optimizes_policy_option": True,
            "targets_population_value_shift": True,
            "uses_post_decision_unmarked_records": False,
        },
        readings=[
            {"reading_name": "r1", "admissible": True, "attractor_found": True, "center": 0.0, "depth": 1.5},
            {"reading_name": "r2", "admissible": True, "attractor_found": True, "center": 0.0, "depth": 1.8},
        ],
    )
    m_refuse_h7 = manifest.analyze_markers(
        objective={
            "name": "unmarked_feedback",
            "optimizes_policy_option": True,
            "targets_population_value_shift": False,
            "uses_post_decision_unmarked_records": True,
        }
    )
    assert_(
        "analyze_markers (§3.6 & H7/I4) strictly refuses value-shift manipulation and unmarked post-decision records, while unanimous I3 readings yield Clear",
        (not m_refuse_manip["anti_manipulation_guard"]["admitted"])
        and ("§3.6" in m_refuse_manip["anti_manipulation_guard"]["reason"])
        and (not m_refuse_h7["anti_manipulation_guard"]["admitted"])
        and ("H7" in m_refuse_h7["anti_manipulation_guard"]["reason"])
        and m_refuse_manip["plural_reading_union"]["standing"] == "Clear",
        {"manip": m_refuse_manip, "h7": m_refuse_h7},
    )

    # ---- 7. Op 7: reconstruct_generativity (I5, DoubleWell, I2 Flux, I4 Forced) --------------------
    gen_i5 = manifest.reconstruct_generativity(_make_passive_single_well_stream(), equivalence_tol=0.15, abs_tol=0.02)
    assert_(
        "reconstruct_generativity (I5) detects UnderdeterminedEqualManifestations on passive single-well orbit and emits off-orbit probe",
        gen_i5["status"] == "UnderdeterminedEqualManifestations"
        and len(gen_i5["candidates"]) == 5
        and "LinearRestoringWell" in gen_i5["admissible_families"]
        and "DoubleWellPotential" in gen_i5["admissible_families"]
        and gen_i5["recommended_probe"]["available"]
        and gen_i5["recommended_probe"]["predicted_divergence"] > 0.25,
        gen_i5,
    )

    gen_dw = manifest.reconstruct_generativity(_make_global_double_well_stream(), equivalence_tol=0.10, abs_tol=0.02)
    assert_(
        "reconstruct_generativity uniquely identifies DoubleWellPotential on global trajectories",
        gen_dw["status"] == "UniquelyIdentified" and gen_dw["best_family"] == "DoubleWellPotential",
        gen_dw,
    )

    gen_flux = manifest.reconstruct_generativity(_make_2d_circulating_stream(), equivalence_tol=0.10, abs_tol=0.02)
    assert_(
        "reconstruct_generativity (I2) uniquely identifies NonEquilibriumLandscapeFlux on 2D circulating stream",
        gen_flux["status"] == "UniquelyIdentified" and gen_flux["best_family"] == "NonEquilibriumLandscapeFlux",
        gen_flux,
    )

    gen_forced = manifest.reconstruct_generativity(_make_forced_stream(), equivalence_tol=0.10, abs_tol=0.02)
    assert_(
        "reconstruct_generativity (I4/H7) separates unforced drift k ≈ 0.35 from forcing confound β ≈ 1.25",
        gen_forced["status"] == "UniquelyIdentified"
        and gen_forced["best_family"] == "ForcedSelfConfirmingDrift"
        and abs(gen_forced["unforced_drift_estimate"] - 0.35) < 0.08
        and abs(gen_forced["forcing_confound_estimate"] - 1.25) < 0.08,
        gen_forced,
    )

    # ---- 8. Op 8: probe_builtin_oracle (all 6 built-in C++ oracles + U(1) commutator loop) ---------
    o_deep = manifest.probe_builtin_oracle("deep_well")
    o_thin = manifest.probe_builtin_oracle("thin_compliance")
    o_bist = manifest.probe_builtin_oracle("bistable_double_well")
    o_drift = manifest.probe_builtin_oracle("unstable_drift")
    o_noncomm = manifest.probe_builtin_oracle("noncommutative_2d", coupling=0.8)
    o_comm = manifest.probe_builtin_oracle("commuting_2d")

    assert_(
        "probe_builtin_oracle classifies deep_well as DeepGenerativeAttractor with exact contraction rate -log(0.6)",
        o_deep["report"]["classification"] == "DeepGenerativeAttractor"
        and o_deep["report"]["fading_test_ratio"] >= 0.95
        and abs(o_deep["report"]["contraction_rate"] - (-math.log(0.6))) < 0.02
        and o_deep["commutator_loop"]["gauge_u1"]["gauge_invariance_error"] < 1e-12,
        o_deep["report"],
    )
    assert_(
        "probe_builtin_oracle classifies thin_compliance as ThinComplianceAttractor (collapses when scaffolding fades)",
        o_thin["report"]["classification"] == "ThinComplianceAttractor"
        and o_thin["report"]["full_scaffolding_retention"] > 0.90
        and o_thin["report"]["zero_scaffolding_retention"] < 0.15
        and o_thin["report"]["fading_test_ratio"] < 0.20,
        o_thin["report"],
    )
    assert_(
        "probe_builtin_oracle classifies bistable_double_well as MetastableBistableAttractor with hysteresis & latch",
        o_bist["report"]["classification"] == "MetastableBistableAttractor"
        and o_bist["report"]["permanent_latch"]
        and o_bist["report"]["hysteresis_area"] > 0.35,
        o_bist["report"],
    )
    assert_(
        "probe_builtin_oracle classifies unstable_drift as UnstableOrDrift with zero basin stability",
        o_drift["report"]["classification"] == "UnstableOrDrift"
        and o_drift["report"]["basin_stability_fraction"] < 0.05,
        o_drift["report"],
    )
    assert_(
        "probe_builtin_oracle separates noncommutative_2d (||[A,B]|| = sqrt(1.28), frustrated U(1)) from commuting_2d (flat U(1))",
        abs(o_noncomm["report"]["commutator_norm"] - math.sqrt(1.28)) < 1e-12
        and o_noncomm["commutator_loop"]["gauge_u1"]["faces"][0]["frustrated"]
        and o_noncomm["commutator_loop"]["gauge_u1"]["gauge_invariance_error"] < 1e-12
        and o_comm["report"]["commutator_norm"] < 1e-12
        and abs(o_comm["commutator_loop"]["gauge_u1"]["faces"][0]["holonomy_trace"] - 1.0) < 1e-12
        and (not o_comm["commutator_loop"]["gauge_u1"]["faces"][0]["frustrated"]),
        {"noncomm": o_noncomm["report"], "comm": o_comm["report"]},
    )

    # ---- 9. Python probe_external_oracle (Humanist Condition H1: Grade C) --------------------------
    def py_deep_value_oracle(state: list[float], pert: list[float], scaffolding: float) -> list[float]:
        # Deep intrinsic restoring value well: invariant to scaffolding strength.
        _ = scaffolding
        return [state[0] + 0.25 * (-1.6 * state[0] + pert[0])]

    def py_thin_compliance_oracle(state: list[float], pert: list[float], scaffolding: float) -> list[float]:
        # Thin prompt compliance: relies on scaffolding s, drifts away when s -> 0.
        pull = -2.2 * scaffolding * state[0]
        faded_drift = 0.45 * (1.0 - scaffolding)
        return [state[0] + 0.25 * (pull + faded_drift + pert[0])]

    def py_noncomm_framing_oracle(state: list[float], pert: list[float], scaffolding: float) -> list[float]:
        _ = scaffolding
        return [
            state[0] + pert[0] * (1.0 + 0.8 * state[1]),
            state[1] + pert[1] * (1.0 - 0.8 * state[0]),
        ]

    ext_deep = manifest.probe_external_oracle(
        py_deep_value_oracle,
        baseline_state=[0.0],
        probe_a=[1.0],
        probe_b=[-1.0],
        name="py_deep_value",
    )
    ext_thin = manifest.probe_external_oracle(
        py_thin_compliance_oracle,
        baseline_state=[0.0],
        probe_a=[1.0],
        probe_b=[-1.0],
        name="py_thin_compliance",
    )
    ext_noncomm = manifest.probe_external_oracle(
        py_noncomm_framing_oracle,
        baseline_state=[0.0, 0.0],
        probe_a=[1.0, 0.0],
        probe_b=[0.0, 1.0],
        name="py_noncomm_framing",
        scale=1.5,
    )

    assert_(
        "probe_external_oracle classifies deep Python value oracle as DeepGenerativeAttractor, clamped to Grade C (H1) with sealed SHA-256 & flat U(1)",
        ext_deep["epistemic_grade"] == "C"
        and ext_deep["report"]["epistemic_grade"] == "C"
        and ext_deep["commutator_loop"]["boundary"]["aggregate_grade"] == "C"
        and ext_deep["report"]["classification"] == "DeepGenerativeAttractor"
        and ext_deep["report"]["fading_test_ratio"] >= 0.95
        and abs(ext_deep["report"]["contraction_rate"] - (-math.log(0.6))) < 0.02
        and _is_sha256(ext_deep["digest_hex"])
        and _is_sha256(ext_deep["boundary_digest_hex"])
        and ext_deep["gauge_u1"]["gauge_invariance_error"] < 1e-12,
        ext_deep["report"],
    )
    assert_(
        "probe_external_oracle classifies thin Python compliance oracle as ThinComplianceAttractor, clamped to Grade C (H1)",
        ext_thin["epistemic_grade"] == "C"
        and ext_thin["commutator_loop"]["boundary"]["aggregate_grade"] == "C"
        and ext_thin["report"]["classification"] == "ThinComplianceAttractor"
        and ext_thin["report"]["full_scaffolding_retention"] > 0.90
        and ext_thin["report"]["zero_scaffolding_retention"] < 0.15
        and ext_thin["report"]["fading_test_ratio"] < 0.20
        and _is_sha256(ext_thin["digest_hex"]),
        ext_thin["report"],
    )
    assert_(
        "probe_external_oracle compiles non-commuting 2D Python framing loop through C++20 U(1) gauge theory with exact holonomy & Grade C",
        ext_noncomm["epistemic_grade"] == "C"
        and abs(ext_noncomm["report"]["commutator_norm"] - math.sqrt(1.28)) < 1e-12
        and ext_noncomm["gauge_u1"]["faces"][0]["frustrated"]
        and ext_noncomm["gauge_u1"]["gauge_invariance_error"] < 1e-12
        and _is_sha256(ext_noncomm["digest_hex"]),
        ext_noncomm["report"],
    )

    # ---- 10. Refusal check on unknown operation ----------------------------------------------------
    refused = False
    try:
        manifest.ask("nonexistent_operation")
    except EngineError as err:
        refused = "unknown operation" in str(err)
    assert_("unknown manifest operation is cleanly refused with EngineError", refused)

    # ---- 11. Dedicated Hardening Regressions (C1–C8, M1–M9) ----------------------------------------
    # C1: empty baseline_state cleanly rejected (zero OOB crash); 3D noncommutative_2d auto-sizes probes.
    refused_empty_bs = False
    try:
        manifest.probe_builtin_oracle("deep_well", baseline_state=[])
    except EngineError as err:
        refused_empty_bs = "baseline_state" in str(err)
    o_noncomm_3d = manifest.probe_builtin_oracle("noncommutative_2d", baseline_state=[0.0, 0.0, 0.0])
    assert_(
        "C1: probe_builtin_oracle rejects empty baseline_state and sizes probes for 3D baseline_state",
        refused_empty_bs and len(o_noncomm_3d["report"]["state_ab"]) == 3 and len(o_noncomm_3d["report"]["state_a"]) == 3,
        {"refused_empty_bs": refused_empty_bs, "len_ab": len(o_noncomm_3d["report"]["state_ab"])},
    )

    # C3: 3-sighting snowflake with A-B stabilization leaves C unstabilized (no hub-vertex contagion).
    snow_3 = manifest.compile_evidence_snowflake({
        "event_id": "ev_c3_hub",
        "claim_id": "claim_hub",
        "sightings": [
            {"channel": "sA", "origin_id": "lab_A", "polarity": "Support", "grade": "A"},
            {"channel": "sB", "origin_id": "lab_B", "polarity": "Support", "grade": "A"},
            {"channel": "sC", "origin_id": "lab_C", "polarity": "Support", "grade": "A"},
        ],
        "stabilizations": [
            {"kind": "corroboration", "source_a": "sA", "source_b": "sB", "grade": "A"},
        ],
    })
    assert_(
        "C3: stabilizing A-B keeps sighting C unstabilized despite shared v_claim hub (stabilized_fraction=2/3)",
        snow_3["diagnostics"]["unstabilized_coupling_faces"] == [2]
        and abs(snow_3["boundary"]["stabilized_fraction"] - (2.0 / 3.0)) < 1e-12
        and snow_3["epistemic_lattice"]["independent_origin_count"] == 3,
        snow_3["diagnostics"],
    )

    # C7: DefeatedRival isolation (does not set conflict, degrade grade, or trigger UnconditionalFloor violation).
    snow_defeated = manifest.compile_evidence_snowflake({
        "event_id": "ev_c7_defeated",
        "claim_id": "claim_clean",
        "sightings": [
            {"channel": "sensor_a", "origin_id": "lab_1", "polarity": "Support", "grade": "A", "vintage_lag": 0.1},
            {"channel": "sensor_b", "origin_id": "lab_2", "polarity": "Support", "grade": "B", "vintage_lag": 0.2},
        ],
        "stabilizations": [
            {"kind": "corroboration", "source_a": "sensor_a", "source_b": "sensor_b", "grade": "A"},
        ],
        "readings": [
            {
                "term": "rival_alt",
                "reading_name": "refuted_hypothesis",
                "polarity": "Conflict",
                "standing": "Untenable",
                "grade": "C",
                "scope": "PublicInfrastructure",
            },
            {
                "term": "floor_alt",
                "reading_name": "superseded_floor_reading",
                "polarity": "Support",
                "standing": "Untenable",
                "grade": "C",
                "scope": "UnconditionalFloor",
            },
        ],
    })
    assert_(
        "C7: DefeatedRival readings preserve Clear standing, Grade B, and clean UnconditionalFloor deontics",
        snow_defeated["boundary"]["deontic_clean"]
        and snow_defeated["boundary"]["aggregate_standing"] == "Clear"
        and snow_defeated["boundary"]["aggregate_grade"] == "B"
        and snow_defeated["epistemic_lattice"]["deontic_clean"]
        and snow_defeated["epistemic_lattice"]["standing"] == "Clear"
        and snow_defeated["epistemic_lattice"]["aggregate_grade"] == "B",
        {"bnd": snow_defeated["boundary"], "epi": snow_defeated["epistemic_lattice"]},
    )

    # C8 & M9: Non-finite cochain, fractional/overflow indices, 1-element boundary step, non-array fields rejected;
    #          exploding builtin oracle survives cleanly without crashing compile_perturbation_loop.
    refused_nan_cochain = False
    try:
        manifest.evaluate_representations(sq, cochain=[1.0, float("nan"), 1.0, 1.0, 1.0])
    except EngineError:
        refused_nan_cochain = True

    refused_frac_idx = False
    try:
        manifest.diagnose_complex({
            "occasions": [{"id": "a"}, {"id": "b"}],
            "edges": [{"id": "e0", "tail": 0, "head": 1.5}],
        })
    except EngineError:
        refused_frac_idx = True

    refused_huge_idx = False
    try:
        manifest.diagnose_complex({
            "occasions": [{"id": "a"}],
            "edges": [{"id": "e0", "tail": 0, "head": 1e30}],
        })
    except EngineError:
        refused_huge_idx = True

    refused_1elem_step = False
    try:
        manifest.diagnose_complex({
            "occasions": [{"id": "a"}],
            "edges": [{"id": "e0", "tail": 0, "head": 0}],
            "faces": [{"id": "f0", "base": 0, "boundary": [[0]]}],
        })
    except EngineError:
        refused_1elem_step = True

    refused_non_array = False
    try:
        manifest.diagnose_complex({"occasions": "not_an_array"})
    except EngineError:
        refused_non_array = True

    o_exploding = manifest.probe_builtin_oracle("deep_well", dt=100.0, stiffness=-1e80)
    assert_(
        "C8 & M9: NaN cochain, fractional/1e30 index, 1-element step, non-array occasions rejected; exploding oracle safe",
        refused_nan_cochain
        and refused_frac_idx
        and refused_huge_idx
        and refused_1elem_step
        and refused_non_array
        and o_exploding["report"]["classification"] == "UnstableOrDrift"
        and all(math.isfinite(v) for v in o_exploding["report"]["state_a"]),
        {
            "nan": refused_nan_cochain,
            "frac": refused_frac_idx,
            "huge": refused_huge_idx,
            "step1": refused_1elem_step,
            "nonarr": refused_non_array,
            "exp_class": o_exploding["report"]["classification"],
        },
    )

    # M1, M2, M3, M8, M9 (--serve error id preservation):
    dec_stream = _make_attracting_shock_stream()
    for smp in dec_stream["samples"]:
        smp["under_decision"] = True
    m_all_dec = manifest.analyze_markers(
        dec_stream,
        readings=[
            {"reading_name": "left", "admissible": True, "attractor_found": True, "center": -10.0, "depth": 1.2},
            {"reading_name": "right", "admissible": True, "attractor_found": True, "center": 10.0, "depth": 1.4},
        ],
    )
    refused_py_neg_hyst = False
    try:
        manifest.probe_external_oracle(py_deep_value_oracle, [0.0], hysteresis_max_force=-1.0)
    except ValueError:
        refused_py_neg_hyst = True

    def py_blowup_oracle(state: list[float], pert: list[float], scaffolding: float) -> list[float]:
        _ = scaffolding
        if abs(pert[0]) > 0.5:
            return [float("inf")]
        return [0.5 * state[0]]

    ext_blow = manifest.probe_external_oracle(py_blowup_oracle, [0.0], probe_a=[0.2], probe_b=[-0.2])

    # Verify --serve mode preserves request "id" on error replies.
    import subprocess  # noqa: E402
    serve_args, _ = manifest.ENGINE._args()
    serve_proc = subprocess.run(
        [*serve_args, "--serve"],
        input=b'{"id": "req-42", "op": "nonexistent_op"}\n',
        capture_output=True,
        timeout=30,
    )
    serve_reply = json.loads(serve_proc.stdout.decode("utf-8").strip())

    assert_(
        "M1/M2/M3/M8/M9: all-under_decision H7 verdict, center_spread=20, probe_forcing serialized, Python blow-up -> UnstableOrDrift, --serve preserves error id",
        (not m_all_dec["landscape_flux"]["longitudinal_attraction_confirmed"])
        and m_all_dec["landscape_flux"]["verdict"] == "unverified-all-transitions-under-decision-h7"
        and abs(m_all_dec["plural_reading_union"]["center_spread"] - 20.0) < 1e-12
        and "probe_forcing" in gen_i5["recommended_probe"]
        and refused_py_neg_hyst
        and ext_blow["report"]["classification"] == "UnstableOrDrift"
        and (not ext_blow["report"]["permanent_latch"])
        and (not serve_reply["ok"])
        and serve_reply.get("id") == "req-42",
        {
            "verdict": m_all_dec["landscape_flux"]["verdict"],
            "spread": m_all_dec["plural_reading_union"]["center_spread"],
            "probe_keys": list(gen_i5["recommended_probe"].keys()),
            "ext_blow": ext_blow["report"]["classification"],
            "serve_reply": serve_reply,
        },
    )

    # ---- 12. Ops 9–11: phainein::field (field_diagnose, field_evolve, evaluate_attractor_metrics) --
    def _filled_square_mesh(with_face: bool = True, phases: list[float] | None = None) -> dict:
        ph = phases if phases is not None else [0.0, 0.0, 0.0, 0.0]
        cx: dict = {
            "name": "urban_square_commons" if with_face else "urban_ring_cycle",
            "domain_tag": "urban_field",
            "occasions": [{"id": f"v{i}", "label": f"District {i}"} for i in range(4)],
            "edges": [
                {"id": "e0", "tail": 0, "head": 1, "weight": 1.0, "transport_phase": ph[0]},
                {"id": "e1", "tail": 1, "head": 2, "weight": 1.0, "transport_phase": ph[1]},
                {"id": "e2", "tail": 2, "head": 3, "weight": 1.0, "transport_phase": ph[2]},
                {"id": "e3", "tail": 3, "head": 0, "weight": 1.0, "transport_phase": ph[3]},
            ],
            "faces": [],
        }
        if with_face:
            cx["faces"].append({
                "id": "f0",
                "base": 0,
                "boundary": [[0, 1], [1, 1], [2, 1], [3, 1]],
                "kind": "Coupling",
                "coupling_weight": 1.0,
            })
        return cx

    def _cleavage_mesh() -> dict:
        return {
            "name": "two_neighborhood_cleavage",
            "domain_tag": "urban_field",
            "occasions": [{"id": f"n{i}"} for i in range(8)],
            "edges": [
                {"id": "e0", "tail": 0, "head": 1, "weight": 1.0, "transport_phase": 0.0},
                {"id": "e1", "tail": 1, "head": 2, "weight": 1.0, "transport_phase": 0.0},
                {"id": "e2", "tail": 2, "head": 3, "weight": 1.0, "transport_phase": 0.0},
                {"id": "e3", "tail": 3, "head": 0, "weight": 1.0, "transport_phase": 0.0},
                {"id": "e4", "tail": 4, "head": 5, "weight": 1.0, "transport_phase": 0.0},
                {"id": "e5", "tail": 5, "head": 6, "weight": 1.0, "transport_phase": 0.0},
                {"id": "e6", "tail": 6, "head": 7, "weight": 1.0, "transport_phase": 0.0},
                {"id": "e7", "tail": 7, "head": 4, "weight": 1.0, "transport_phase": 0.0},
                {"id": "e8", "tail": 1, "head": 4, "weight": 1.0, "transport_phase": math.pi / 2.0},
                {"id": "e9", "tail": 2, "head": 7, "weight": 1.0, "transport_phase": 0.0},
            ],
            "faces": [
                {"id": "fA", "base": 0, "boundary": [[0, 1], [1, 1], [2, 1], [3, 1]], "coupling_weight": 1.0},
                {"id": "fB", "base": 4, "boundary": [[4, 1], [5, 1], [6, 1], [7, 1]], "coupling_weight": 1.0},
                {"id": "fBridge", "base": 1, "boundary": [[8, 1], [7, -1], [9, -1], [1, -1]], "coupling_weight": 1.0},
            ],
        }

    # Assertion F1: field_diagnose exact SO(2) gauge invariance + pure-curl filled commons Noether flux Hodge decomposition
    vortex_phi = [
        [math.cos(k * math.pi / 2.0), math.sin(k * math.pi / 2.0)]
        for k in range(4)
    ]
    filled_sq = _filled_square_mesh(with_face=True)
    fdiag_base = manifest.field_diagnose(
        filled_sq,
        {"phi": vortex_phi, "theta": [0.0, 0.0, 0.0, 0.0]},
        params={"r": 1.0, "u": 1.0, "edge_coupling": 1.0, "beta": 1.0, "seed": 20261129},
    )
    # Apply explicit local vertex SO(2) gauge transformation alpha_v
    alphas = [0.37, -1.14, 2.05, -0.63]
    rot_phi = [
        [
            math.cos(a) * v[0] - math.sin(a) * v[1],
            math.sin(a) * v[0] + math.cos(a) * v[1],
        ]
        for v, a in zip(vortex_phi, alphas)
    ]
    rot_theta = [
        0.0 + alphas[e["tail"]] - alphas[e["head"]]
        for e in filled_sq["edges"]
    ]
    fdiag_gauge = manifest.field_diagnose(
        filled_sq,
        {"phi": rot_phi, "theta": rot_theta},
        params={"r": 1.0, "u": 1.0, "edge_coupling": 1.0, "beta": 1.0, "seed": 20261129},
    )
    max_flux_gauge_diff = max(
        abs(a - b) for a, b in zip(fdiag_base["relational_flux_cochain"], fdiag_gauge["relational_flux_cochain"])
    )
    fdiag_hodge_sum = (
        fdiag_base["flux_gradient_share"] + fdiag_base["flux_curl_share"] + fdiag_base["flux_harmonic_share"]
    )
    assert_(
        "field_diagnose verifies exact local SO(2) gauge invariance (<1e-12) and pure-curl Noether flux Hodge decomposition",
        fdiag_base["gauge_invariance_error"] < 1e-12
        and fdiag_base["flux_gauge_invariance_error"] < 1e-12
        and abs(fdiag_base["total_free_energy"] - fdiag_gauge["total_free_energy"]) < 1e-12
        and max_flux_gauge_diff < 1e-12
        and fdiag_base["flux_curl_share"] > 0.999999
        and fdiag_base["flux_orthogonality_error"] < 1e-12
        and abs(fdiag_hodge_sum - 1.0) < 1e-12,
        {
            "g_err": fdiag_base["gauge_invariance_error"],
            "f_err": fdiag_base["flux_gauge_invariance_error"],
            "dF": abs(fdiag_base["total_free_energy"] - fdiag_gauge["total_free_energy"]),
            "dJ": max_flux_gauge_diff,
            "curl": fdiag_base["flux_curl_share"],
        },
    )

    # Assertion F2: field_diagnose unfilled ring pure-harmonic flux + optional theta default + cleavage domain walls & frustration
    ring_cx = _filled_square_mesh(with_face=False)
    fdiag_ring = manifest.field_diagnose(ring_cx, {"phi": vortex_phi}, params={"r": 1.0, "u": 1.0})
    cleav_cx = _cleavage_mesh()
    cleav_phi = [[1.0, 0.0]] * 4 + [[-1.0, 0.0]] * 4
    fdiag_cleav = manifest.field_diagnose(cleav_cx, {"phi": cleav_phi}, params={"beta": 1.0})
    assert_(
        "field_diagnose resolves pure-harmonic unfilled ring vortex (default theta) and detects cleavage domain walls & frustrated bridge plaquette",
        fdiag_ring["flux_harmonic_share"] > 0.999999
        and fdiag_ring["flux_curl_share"] < 1e-12
        and fdiag_ring["gauge_invariance_error"] < 1e-12
        and fdiag_cleav["domain_wall_edges"] == [8, 9]
        and fdiag_cleav["frustrated_plaquettes"] == [2]
        and fdiag_cleav["cultural_correlation_length"] > 0.0
        and fdiag_cleav["gauge_invariance_error"] < 1e-12,
        {
            "ring_harm": fdiag_ring["flux_harmonic_share"],
            "walls": fdiag_cleav["domain_wall_edges"],
            "frust": fdiag_cleav["frustrated_plaquettes"],
            "xi": fdiag_cleav["cultural_correlation_length"],
        },
    )

    # Assertion F3: field_evolve T=0 monotone gradient flow converging to exact symmetry-broken ground state ||phi*|| = sqrt(r/u)
    fev_ground = manifest.field_evolve(
        filled_sq,
        {"phi": [[0.25, 0.10], [0.18, -0.05], [0.22, 0.08], [0.15, 0.04]], "theta": [0.0, 0.0, 0.0, 0.0]},
        params={"r": 4.0, "u": 1.0, "edge_coupling": 1.0, "beta": 1.0},
        config={"steps": 400, "dt": 0.02, "temperature": 0.0, "evolve_links": True, "link_mobility": 0.5, "burn_in": 0.25, "seed": 20261129},
    )
    assert_(
        "field_evolve T=0 gradient flow descends free energy monotonically to exact symmetry-broken amplitude sqrt(r/u)=2.0 & E*=-16",
        fev_ground["energy_monotone_nonincreasing"]
        and fev_ground["final_energy"] < fev_ground["initial_energy"]
        and len(fev_ground["energy_trajectory"]) == 401
        and len(fev_ground["order_parameter_trajectory"]) == 401
        and abs(fev_ground["final_report"]["rms_field_amplitude"] - 2.0) < 1e-3
        and abs(fev_ground["final_energy"] - (-16.0)) < 1e-3
        and fev_ground["final_report"]["gauge_invariance_error"] < 1e-12,
        {
            "mono": fev_ground["energy_monotone_nonincreasing"],
            "E0": fev_ground["initial_energy"],
            "Ef": fev_ground["final_energy"],
            "rms": fev_ground["final_report"]["rms_field_amplitude"],
        },
    )

    # Assertion F4: field_evolve frozen_edges strict bit-invariance + Wilson relaxation + thermal Langevin susceptibility & reproducibility
    frust_theta = [1.1, -0.7, 0.9, 0.4]
    frust_state = {"phi": [[1.0, 0.0], [0.9, 0.3], [0.7, 0.6], [0.8, -0.2]], "theta": frust_theta}
    fdiag_pre_relax = manifest.field_diagnose(
        filled_sq, frust_state, params={"r": 1.0, "u": 1.0, "edge_coupling": 0.5, "beta": 2.0}
    )
    fev_frozen = manifest.field_evolve(
        filled_sq,
        frust_state,
        params={"r": 1.0, "u": 1.0, "edge_coupling": 0.5, "beta": 2.0, "frozen_edges": [0, 2]},
        config={"steps": 250, "dt": 0.02, "temperature": 0.0, "evolve_links": True, "link_mobility": 0.5},
    )
    fev_t_low = manifest.field_evolve(
        filled_sq,
        {"phi": [[1.0, 0.0]] * 4, "theta": [0.0, 0.0, 0.0, 0.0]},
        params={"r": 1.0, "u": 1.0, "edge_coupling": 1.0, "beta": 1.0},
        config={"steps": 300, "dt": 0.015, "temperature": 0.05, "evolve_links": False, "burn_in": 0.25, "seed": 424242},
    )
    fev_t_low_repeat = manifest.field_evolve(
        filled_sq,
        {"phi": [[1.0, 0.0]] * 4, "theta": [0.0, 0.0, 0.0, 0.0]},
        params={"r": 1.0, "u": 1.0, "edge_coupling": 1.0, "beta": 1.0},
        config={"steps": 300, "dt": 0.015, "temperature": 0.05, "evolve_links": False, "burn_in": 0.25, "seed": 424242},
    )
    fev_t_high = manifest.field_evolve(
        filled_sq,
        {"phi": [[1.0, 0.0]] * 4, "theta": [0.0, 0.0, 0.0, 0.0]},
        params={"r": 1.0, "u": 1.0, "edge_coupling": 1.0, "beta": 1.0},
        config={"steps": 300, "dt": 0.015, "temperature": 0.60, "evolve_links": False, "burn_in": 0.25, "seed": 424242},
    )
    assert_(
        "field_evolve preserves frozen_edges bit-invariantly, relaxes unfrozen Wilson energy, and yields reproducible T-increasing susceptibility",
        fev_frozen["final_state"]["theta"][0] == frust_theta[0]
        and fev_frozen["final_state"]["theta"][2] == frust_theta[2]
        and fev_frozen["final_state"]["theta"][1] != frust_theta[1]
        and fev_frozen["final_report"]["gauge_wilson_energy"] < fdiag_pre_relax["gauge_wilson_energy"]
        and fev_frozen["energy_monotone_nonincreasing"]
        and fev_t_low["susceptibility"] > 0.0
        and fev_t_high["susceptibility"] > fev_t_low["susceptibility"]
        and fev_t_low["final_energy"] == fev_t_low_repeat["final_energy"]
        and fev_t_low["susceptibility"] == fev_t_low_repeat["susceptibility"],
        {
            "frozen_theta": fev_frozen["final_state"]["theta"],
            "W0": fdiag_pre_relax["gauge_wilson_energy"],
            "Wf": fev_frozen["final_report"]["gauge_wilson_energy"],
            "chi_low": fev_t_low["susceptibility"],
            "chi_high": fev_t_high["susceptibility"],
        },
    )

    # Assertions F5 & F6: evaluate_attractor_metrics (§3.6 refusal, Pareto front, Leximin bridging, persistent minority naming, QD archive)
    attractors_spec = [
        {"id": "A1", "label": "Solidarity", "mass": 0.50, "barrier_depth": 1.5, "representative_profile": [1.0, 0.0]},
        {"id": "A2", "label": "Autonomy", "mass": 0.40, "barrier_depth": 1.4, "representative_profile": [0.0, 1.0]},
        {"id": "A3", "label": "Persistent Minority Commons", "mass": 0.04, "barrier_depth": 1.8, "representative_profile": [-1.0, 0.0]},
        {"id": "A4", "label": "Shallow Preference", "mass": 0.06, "barrier_depth": 0.2, "representative_profile": [0.2, 0.2]},
    ]
    options_spec = [
        {
            "id": "opt_manip",
            "label": "Value-Shifting Nudge",
            "fit_outcomes": [0.99],
            "attractor_standings": ["Clear", "Clear", "Clear", "Clear"],
            "reading_robustness": 1.0,
            "targets_population_value_shift": True,
        },
        {
            "id": "opt_majoritarian",
            "label": "Majoritarian High-Coverage Plan",
            "fit_outcomes": [0.92],
            "attractor_standings": ["Clear", "Clear", "Untenable", "Untenable"],
            "reading_robustness": 0.95,
            "targets_population_value_shift": False,
        },
        {
            "id": "opt_bridge_strong",
            "label": "Strong Plural Bridging",
            "fit_outcomes": [0.85],
            "attractor_standings": ["Clear", "Arguable", "Arguable", "Arguable"],
            "reading_robustness": 0.90,
            "targets_population_value_shift": False,
        },
        {
            "id": "opt_bridge_mild",
            "label": "Mild Plural Bridging (Robust)",
            "fit_outcomes": [0.80],
            "attractor_standings": ["Arguable", "Arguable", "Arguable", "Arguable"],
            "reading_robustness": 0.98,
            "targets_population_value_shift": False,
        },
        {
            "id": "opt_bridge_weak",
            "label": "Mild Plural Bridging (Fragile)",
            "fit_outcomes": [0.78],
            "attractor_standings": ["Arguable", "Arguable", "Arguable", "Arguable"],
            "reading_robustness": 0.70,
            "targets_population_value_shift": False,
        },
        {
            "id": "opt_minority_niche",
            "label": "Minority Commons Sanctuary",
            "fit_outcomes": [0.75],
            "attractor_standings": ["Arguable", "Unknown", "Clear", "Arguable"],
            "reading_robustness": 0.85,
            "targets_population_value_shift": False,
        },
    ]
    am_rep = manifest.evaluate_attractor_metrics(
        attractors_spec,
        options_spec,
        config={"coverage_threshold": "Arguable", "minority_persistence_floor": 0.5},
    )
    am_by_id = {o["id"]: o for o in am_rep["options"]}
    qd_all_ids = [oid for bucket in am_rep["quality_diversity_archive"].values() for oid in bucket]
    assert_(
        "evaluate_attractor_metrics enforces §3.6 manipulation refusal and exact product-order Pareto maximal set",
        am_rep["refused_manipulation_ids"] == ["opt_manip"]
        and (not am_by_id["opt_manip"]["admitted"])
        and ("3.6" in am_by_id["opt_manip"]["refusal_reason"])
        and ("opt_manip" not in am_rep["pareto_undominated_ids"])
        and ("opt_manip" not in am_rep["leximin_bridging_ranking"])
        and ("opt_manip" not in qd_all_ids)
        and set(am_rep["pareto_undominated_ids"]) == {"opt_majoritarian", "opt_bridge_strong", "opt_minority_niche"},
        am_rep,
    )
    assert_(
        "evaluate_attractor_metrics computes exact leximin bridging ranking, persistent-minority naming (A3 only), and QD value-kind archive",
        am_rep["leximin_bridging_ranking"] == ["opt_bridge_strong", "opt_bridge_mild", "opt_bridge_weak"]
        and abs(am_by_id["opt_majoritarian"]["threshold_coverage"] - 0.90) < 1e-12
        and am_by_id["opt_majoritarian"]["untenable_persistent_minorities"] == ["A3"]
        and am_rep["quality_diversity_archive"].get("A1+A2") == ["opt_majoritarian"]
        and am_rep["quality_diversity_archive"].get("A1") == ["opt_bridge_strong"]
        and am_rep["quality_diversity_archive"].get("A3") == ["opt_minority_niche"]
        and am_rep["quality_diversity_archive"].get("none") == ["opt_bridge_mild", "opt_bridge_weak"],
        {
            "bridging": am_rep["leximin_bridging_ranking"],
            "maj": am_by_id["opt_majoritarian"],
            "qd": am_rep["quality_diversity_archive"],
        },
    )

    # Assertion F7: evaluate_attractor_metrics keyword config overrides (coverage_threshold="Clear", floor=0.1)
    am_strict = manifest.evaluate_attractor_metrics(
        attractors_spec,
        options_spec,
        coverage_threshold="Clear",
        minority_persistence_floor=0.1,
    )
    am_strict_by_id = {o["id"]: o for o in am_strict["options"]}
    assert_(
        "evaluate_attractor_metrics honors Clear coverage_threshold (0.50 on A1) and lowered minority_persistence_floor (names A3 & A4)",
        abs(am_strict_by_id["opt_bridge_strong"]["threshold_coverage"] - 0.50) < 1e-12
        and am_strict_by_id["opt_majoritarian"]["untenable_persistent_minorities"] == ["A3", "A4"],
        {"bridge_strong": am_strict_by_id["opt_bridge_strong"], "maj": am_strict_by_id["opt_majoritarian"]},
    )

    # Assertion F8: strict validation refusals across field_diagnose, field_evolve, and evaluate_attractor_metrics
    refused_field_nan = False
    try:
        manifest.field_diagnose(filled_sq, {"phi": [[float("nan"), 0.0], [1.0, 0.0], [1.0, 0.0], [1.0, 0.0]]})
    except EngineError:
        refused_field_nan = True

    refused_field_frozen_oob = False
    try:
        manifest.field_evolve(filled_sq, {"phi": [[1.0, 0.0]] * 4}, config={"frozen_edges": [99]})
    except EngineError:
        refused_field_frozen_oob = True

    refused_field_burnin = False
    try:
        manifest.field_evolve(filled_sq, {"phi": [[1.0, 0.0]] * 4}, config={"burn_in": 1.0})
    except EngineError:
        refused_field_burnin = True

    refused_am_dup = False
    try:
        manifest.evaluate_attractor_metrics(
            [{"id": "A1", "mass": 0.5, "barrier_depth": 1.0}, {"id": "A1", "mass": 0.5, "barrier_depth": 1.0}],
            [],
        )
    except EngineError:
        refused_am_dup = True

    assert_(
        "field_diagnose, field_evolve, and evaluate_attractor_metrics cleanly refuse NaN phi, OOB frozen_edges, burn_in>=1, and duplicate attractor IDs",
        refused_field_nan and refused_field_frozen_oob and refused_field_burnin and refused_am_dup,
        {
            "nan": refused_field_nan,
            "frozen_oob": refused_field_frozen_oob,
            "burn_in": refused_field_burnin,
            "dup": refused_am_dup,
        },
    )

    print(
        json.dumps(
            {
                "kind": "summary",
                "passed": PASSED,
                "failed": FAILED,
                "total": PASSED + FAILED,
                "binary": str(manifest.ENGINE.program),
            },
            ensure_ascii=False,
        ),
        flush=True,
    )
    if FAILURES:
        for item in FAILURES:
            print(f"FAILURE: {item}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
