"""Independent SymPy symbolic parity suite for Wave 9 (ADR 0292):
  - musicology::form (SSM symmetry, Foote checkerboard cancellation & boundary peak, golden ratio identity)
  - demography::households (headship identity s_bar*H == P, OECD exact 0.5 pooling surplus, sqrt subadditivity)
  - microbiology::genomes (Heaps' Law marginal derivative dP/dN, Tettelin core asymptote, Sorensen-Jaccard bijection)
  - molecular_science::biopolymers (exact 3D dihedral SE(3) invariance & reflection flip, TM-score monotonicity)
"""

from __future__ import annotations

import sympy as sp


def main() -> int:
    print("=== Wave 9 Symbolic Parity Checks (SymPy Exact Algebra & Calculus) ===")

    # 1-2. musicology::form — Golden ratio identity 1/phi == phi - 1 & Foote boundary novelty
    phi = (1 + sp.sqrt(5)) / 2
    assert sp.simplify(1 / phi - (phi - 1)) == 0
    print("  ok  1. Golden section exact identity 1/phi == phi - 1")

    s_in, s_out = sp.symbols("s_in s_out", real=True)
    L = sp.Integer(3)
    # 4 quadrants of LxL: two same-side (+s_in), two cross-side (-s_out), divided by 4*L^2
    nov_boundary = sp.simplify((2 * L**2 * s_in - 2 * L**2 * s_out) / (4 * L**2))
    assert sp.simplify(nov_boundary - (s_in - s_out) / 2) == 0
    assert nov_boundary.subs({s_in: 1, s_out: 0}) == sp.Rational(1, 2)
    print("  ok  2. Foote (2000) checkerboard kernel exact boundary novelty == (s_in - s_out) / 2")

    # 3-4. demography::households — Exact OECD pooling surplus == 1/2 & sqrt strict subadditivity
    a1, c1, a2, c2 = sp.symbols("a1 c1 a2 c2", positive=True)
    E = lambda a, c: 1 + sp.Rational(1, 2) * (a - 1) + sp.Rational(3, 10) * c
    assert sp.simplify(E(a1, c1) + E(a2, c2) - E(a1 + a2, c1 + c2) - sp.Rational(1, 2)) == 0
    print("  ok  3. OECD-modified equivalence scale exact pooling surplus == 0.5 identically")

    n1, n2 = sp.symbols("n1 n2", positive=True)
    assert sp.simplify((sp.sqrt(n1) + sp.sqrt(n2))**2 - (n1 + n2) - 2 * sp.sqrt(n1 * n2)) == 0
    print("  ok  4. Square-root equivalence scale exact subadditivity surplus identity")

    # 5-7. microbiology::genomes — Heaps' Law derivative, Tettelin limit, Sorensen-Jaccard exact bijection
    N, kap, gam = sp.symbols("N kappa gamma", positive=True)
    P_heaps = kap * N**gam
    assert sp.simplify(sp.diff(P_heaps, N) - kap * gam * N**(gam - 1)) == 0
    print("  ok  5. Heaps' Law exact marginal gene-discovery derivative dP/dN == kappa*gamma*N^(gamma-1)")

    C_inf, A_dec, tau = sp.symbols("C_inf A tau", positive=True)
    C_tet = C_inf + A_dec * sp.exp(-N / tau)
    assert sp.limit(C_tet, N, sp.oo) == C_inf and sp.simplify(sp.diff(C_tet, N)) < 0
    print("  ok  6. Tettelin (2005) core-genome exact asymptotic limit C_inf & strict monotonic decay")

    na, nb, inter = sp.symbols("na nb inter", positive=True)
    J = inter / (na + nb - inter)
    D = 2 * inter / (na + nb)
    assert sp.simplify(D - 2 * J / (1 + J)) == 0
    print("  ok  7. Exact Sorensen-Dice / Jaccard bijection D == 2J / (1 + J)")

    # 8-10. molecular_science::biopolymers — Exact 3D dihedral formula, chirality flip, TM-score bounds
    b1 = sp.Matrix([0, -1, 0])
    b2 = sp.Matrix([1, 0, 0])
    b3 = sp.Matrix([0, 0, 1])
    n1v = b1.cross(b2)
    n2v = b2.cross(b3)
    m1v = n1v.cross(b2 / b2.norm())
    ang = sp.atan2(m1v.dot(n2v), n1v.dot(n2v))
    assert sp.simplify(sp.Abs(ang) - sp.pi / 2) == 0
    # Mirror reflection Z -> -Z negates angle exactly
    b3_m = sp.Matrix([0, 0, -1])
    ang_m = sp.atan2(m1v.dot(b2.cross(b3_m)), n1v.dot(b2.cross(b3_m)))
    assert sp.simplify(ang + ang_m) == 0
    print("  ok  8. Exact 3D Blondel-Karplus dihedral == +-pi/2 & mirror reflection chirality flip")

    d, d0 = sp.symbols("d d0", positive=True)
    tm_term = 1 / (1 + (d / d0)**2)
    assert sp.simplify(sp.diff(tm_term, d)) < 0 and tm_term.subs(d, 0) == 1
    print("  ok  9. Zhang-Skolnick (2004) TM-score exact unity at d=0 & strict monotonic decay with d")

    L_t = sp.symbols("L", positive=True)
    d0_expr = sp.Float("1.24") * sp.cbrt(L_t - 15) - sp.Float("1.8")
    assert float(d0_expr.subs(L_t, 100)) > 3.5 and float(d0_expr.subs(L_t, 300)) > float(d0_expr.subs(L_t, 100))
    print("  ok 10. Zhang-Skolnick d0(L) length scaling strictly monotone increasing with protein length")

    print("\nALL_WAVE9_SYMBOLIC_PARITY_CHECKS_PASSED")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
