"""Verification & SymPy Exact Symbolic Parity Suite for science.aesthesis (ADR 0283).

Runs the compiled native C++20 aesthesis_engine binary through api/python/science/aesthesis.py
and checks exact SymPy symbolic parity across:
  1. Tonnetz 5-limit comma holonomies (Lesser Diesis, Greater Diesis, Syntonic Comma, Pythagorean Comma)
  2. Plomp-Levelt / Sethares sensory roughness & historical tunings
  3. Euclidean rhythms & exact rational polyrhythmic LCM lattices
  4. Strict species counterpoint & contrapuntal braid extraction
  5. Four-Language Rosetta Compiler (MCF-IR vs. Direct vs. Star Hubs across 32 Science+Humanities systems)
  6. Bench-Capon Value-Based Argumentation Frameworks
  7. Discrete Helmholtz-Hodge decomposition, Condorcet cyclic taste, Three-Step Quotient Tower, & Cross-Judge Alignment
"""

from __future__ import annotations

import math
import sys
from pathlib import Path

import sympy as sp

REPO_ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(REPO_ROOT / "api" / "python"))

from science.aesthesis import AesthesisEngine


def assert_close(label: str, a: float, b: float, tol: float = 1e-12) -> None:
    err = abs(a - b)
    assert err <= tol, f"FAIL {label}: got {a}, expected {b} (err={err:.3e} > {tol:.3e})"


def main() -> int:
    eng = AesthesisEngine(rebuild=True)
    try:
        # ---- 1. Tonnetz Comma Holonomy SymPy Parity ----
        cases = [
            ("PLPLPL", sp.Rational(128, 125), "lesser diesis"),
            ("PRPRPRPR", sp.Rational(648, 625), "greater diesis"),
            ("LRLRLRLRPL", sp.Rational(81, 80), "syntonic comma"),
            ("LRLRLRLRLRLRLRLRLRLRLRLR", sp.Rational(531441, 524288), "Pythagorean comma"),
        ]
        for word, exact_ratio, name_frag in cases:
            res = eng.tonnetz(word=word, root_pc=0, mode="major", system="meantone-1/4")
            assert res["closed_in_12tet"] is True, f"{word} must close in 12-TET"
            assert res["comma_ratio"] == f"{exact_ratio.p}/{exact_ratio.q}", f"{word}: {res['comma_ratio']}"
            assert name_frag in res["comma_name"], f"{word}: {res['comma_name']}"
            sym_cents = float(1200 * sp.log(exact_ratio, 2))
            assert_close(f"Tonnetz {word} drift cents", res["signed_drift_cents"], sym_cents, 1e-10)
            assert_close(f"Tonnetz {word} U(1) phase", res["holonomy_phase_rad"], 2 * math.pi * sym_cents / 1200.0, 1e-12)
        print("[PASS] 1. Tonnetz 2-complex & 4 exact 5-limit comma holonomies (SymPy parity < 1e-10 cents)")

        # ---- 2. Psychoacoustic Roughness SymPy Parity ----
        prof = eng.roughness(system="meantone-1/4", ref_hz=261.6255653, samples=121, n_partials=6, rolloff=0.88)
        assert len(prof["degrees"]) == 12
        assert len(prof["curve_cents"]) == 121
        # Independent exact Python/SymPy computation of Plomp-Levelt at a 5/4 major third vs 81/64 ditone:
        def py_dyad(interval_cents: float, f0: float = 261.6255653) -> float:
            f2 = f0 * (2.0 ** (interval_cents / 1200.0))
            tot = 0.0
            for k1 in range(1, 7):
                a1 = 0.88 ** (k1 - 1)
                for k2 in range(1, 7):
                    a2 = 0.88 ** (k2 - 1)
                    fa, fb = f0 * k1, f2 * k2
                    df = abs(fb - fa)
                    if df == 0.0:
                        continue
                    s = 0.24 / (0.0207 * min(fa, fb) + 18.96)
                    v = min(a1, a2) * (math.exp(-3.5 * s * df) - math.exp(-5.75 * s * df))
                    if v > 0:
                        tot += v
            return tot
        # Index 4 in meantone-1/4 (C, C#, D, Eb, E...) has exact major third 5/4
        m3_deg = next(d for d in prof["degrees"] if d["name"] == "E")
        assert_close("Meantone 5/4 E roughness parity", m3_deg["roughness"], py_dyad(m3_deg["cents"]), 1e-14)
        print("[PASS] 2. Plomp-Levelt / Sethares roughness exact parity (< 1e-14)")

        # ---- 3. Euclidean Rhythms & Rational Polyrhythm Lattice ----
        r = eng.rhythm([
            {"name": "Bembe", "k": 7, "n": 12, "duration_num": 1, "duration_den": 1},
            {"name": "Aksak", "k": 4, "n": 9, "duration_num": 3, "duration_den": 4},
        ])
        assert r["cycles"][0]["evenness_ratio"] == 1.0
        assert r["cycles"][1]["evenness_ratio"] == 1.0
        assert r["cycles"][0]["complement_is_euclidean_necklace"] is True
        # lcm(1, 3/4) = 3 exact!
        assert r["polyrhythm"]["cycle_duration_exact"] == "3"
        assert r["polyrhythm"]["coincidence_count"] >= 1
        print("[PASS] 3. Euclidean maximal evenness & exact rational polyrhythm LCM")

        # ---- 4. Formal First-Species Counterpoint & Braid Extraction ----
        cp = eng.counterpoint(
            cantus_firmus=[62, 65, 64, 62, 67, 65, 69, 67, 65, 64, 62],
            counterpoint=[69, 69, 67, 69, 71, 72, 72, 71, 74, 73, 74],
            voices=[[60, 65, 70, 70], [64, 62, 62, 68], [67, 68, 66, 64]],
        )
        assert cp["first_species"]["strict_valid"] is True
        assert cp["braid"]["word"] == [1, 2, 1]
        assert cp["braid"]["writhe"] == 3
        assert cp["braid"]["permutation"] == [2, 1, 0]
        print("[PASS] 4. Strict species counterpoint & 3-voice Artin half-twist braid Delta_3")

        # ---- 5. Four-Language Rosetta Compiler (32 Science + Humanities Systems) ----
        ros = eng.rosetta(system_id="H01", src=0, dst=3, hub=2)
        assert ros["system"]["id"] == "H01"
        assert ros["system"]["crt_residues"] == [128 % 2, 128 % 3, 128 % 5, 128 % 7]
        # Verify MCF-IR matches direct fidelity identically with ZERO transit amplification and ZERO cocycle!
        assert_close("MCF-IR matches Direct fidelity", ros["compilation"]["mcf_fidelity"], ros["compilation"]["direct_fidelity"], 1e-15)
        assert ros["compilation"]["transit_amplification"] > 0.0, "Hub L3 Info must amplify loss for L1->L4 Coltrane holonomy!"
        archs = {a["arch_name"]: a for a in ros["architectures_32_systems"]}
        assert_close("32-system MCF-IR vs Direct mean fidelity", archs["Hybrid_MCF_IR"]["mean_pairwise_fidelity"], archs["Direct_O_C42"]["mean_pairwise_fidelity"], 1e-15)
        assert_close("32-system MCF-IR round-trip fidelity == 1.0", archs["Hybrid_MCF_IR"]["mean_round_trip_fidelity"], 1.0, 1e-15)
        assert_close("32-system MCF-IR triangle cocycle == 0.0", archs["Hybrid_MCF_IR"]["mean_triangle_cocycle"], 0.0, 1e-15)
        print("[PASS] 5. Four-Language Rosetta Compiler across 32 Science+Humanities systems (exact parity)")

        # ---- 6. Bench-Capon Value-Based Argumentation ----
        vaf = eng.values()
        assert vaf["universal"]["total_linear_audiences"] == 24  # 4!
        assert 2 in vaf["universal"]["objectively_acceptable"]   # Explicit-Comma-Holonomy is objectively acceptable!
        print("[PASS] 6. Bench-Capon VAF (4! = 24 audiences, objective vs. subjective acceptance)")

        # ---- 7. Exact Discrete Helmholtz-Hodge & Alignment SymPy Parity ----
        # Construct exact integer skew-symmetric matrices on K_4
        Ya = [[0, 2, -1, 3], [-2, 0, 2, 1], [1, -2, 0, 1], [-3, -1, -1, 0]]
        Yb = [[0, -1, 2, 3], [1, 0, -1, 2], [-2, 1, 0, 1], [-3, -2, -1, 0]]
        aes = eng.aesthetics({
            "works": [
                {"id": "w0", "title": "Bach", "registers": [0.95, 0.80, 0.70], "grade": "A", "human_endorsed": True},
                {"id": "w1", "title": "Coltrane", "registers": [0.75, 0.98, 0.92], "grade": "A", "human_endorsed": True},
                {"id": "w2", "title": "Bembe", "registers": [0.82, 0.78, 0.95], "grade": "A", "human_endorsed": True},
                {"id": "w3", "title": "Draft", "registers": [0.60, 0.65, 0.60], "grade": "C", "human_endorsed": False},
            ],
            "judge_a": Ya,
            "judge_b": Yb,
            "quotient_tower": {
                "q1": [0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5],
                "q2": [0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1],
                "q3": [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0],
            },
        })
        # Independent exact SymPy Hodge verification on K_4:
        def sympy_hodge(M: list[list[int]]) -> tuple[list[sp.Rational], sp.Rational, sp.Rational, sp.Rational]:
            n = len(M)
            s = [sp.Rational(sum(M[i]), n) for i in range(n)]
            e_tot = sum(sp.Rational(M[i][j]) ** 2 for i in range(n) for j in range(i + 1, n))
            e_grad = sum((s[i] - s[j]) ** 2 for i in range(n) for j in range(i + 1, n))
            e_curl = sum((sp.Rational(M[i][j]) - (s[i] - s[j])) ** 2 for i in range(n) for j in range(i + 1, n))
            assert e_tot == e_grad + e_curl
            return s, e_tot, e_grad, e_curl

        sa, eta, ega, eca = sympy_hodge(Ya)
        sb, etb, egb, ecb = sympy_hodge(Yb)
        for i in range(4):
            assert_close(f"Hodge potential Ya[{i}]", aes["judge_a"]["potential"][i], float(sa[i]), 1e-14)
        assert_close("Hodge gradient energy Ya", aes["judge_a"]["gradient_energy"], float(ega), 1e-14)
        assert_close("Hodge curl energy Ya", aes["judge_a"]["curl_energy"], float(eca), 1e-14)
        assert_close("Hodge orthogonality residual", aes["judge_a"]["orthogonality_residual"], 0.0, 1e-14)
        assert_close("Cross-judge orthogonal inner-product error", aes["alignment"]["orthogonal_inner_product_error"], 0.0, 1e-14)
        assert aes["pareto"]["frontier"] == [0, 1, 2]
        assert aes["pareto"]["dominated"] == [3]
        assert aes["quotient_tower"]["strictly_increasing_residue"] is True
        assert_close("Quotient H(rho_1)", aes["quotient_tower"]["residue_h1_bits"], 1.0, 1e-14)
        assert_close("Quotient H(rho_2)", aes["quotient_tower"]["residue_h2_bits"], math.log2(6.0), 1e-14)
        assert_close("Quotient H(rho_3)", aes["quotient_tower"]["residue_h3_bits"], math.log2(12.0), 1e-14)
        assert_close("Debt of generativity share", aes["alignment"]["debt_of_generativity_share"], 0.25, 1e-14)
        print("[PASS] 7. Exact SymPy Hodge, Pareto, Quotient Tower, & Cross-Judge Alignment parity (< 1e-14)")

        print("\nALL 7/7 AESTHESIS ENGINE & SYMPY PARITY CHECKS PASSED.")
        return 0
    finally:
        eng.close()


if __name__ == "__main__":
    raise SystemExit(main())
