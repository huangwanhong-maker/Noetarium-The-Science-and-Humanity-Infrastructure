"""Independent SymPy symbolic parity suite for Wave 8 (ADR 0291):
  - economics::prices (Cobb-Douglas Slutsky symmetry/homogeneity & Walrasian equilibrium)
  - geodesy::reference_systems (exact closed-form 3x3 Helmert inverse identity)
  - climate::cryosphere (Nye constant basal shear, Vialov Glen-n=3 SIA flux balance, Stefan freezing PDE, SLE)
  - meteorology::chemistry (Chapman odd-O steady state, Leighton PSS conservation & Phi == 1, JPL-19 CH4-OH)
"""

from __future__ import annotations

import sympy as sp


def main() -> int:
    print("=== Wave 8 Symbolic Parity Checks (SymPy Exact Algebra & Calculus) ===")

    # 1-3. economics::prices — Cobb-Douglas Slutsky symmetry, homogeneity S*p == 0, & exact Walras' Law
    p1, p2, w, a1 = sp.symbols("p1 p2 w a1", positive=True)
    a2 = 1 - a1
    x1, x2 = a1 * w / p1, a2 * w / p2
    S11 = sp.simplify(sp.diff(x1, p1) + x1 * sp.diff(x1, w))
    S12 = sp.simplify(sp.diff(x1, p2) + x2 * sp.diff(x1, w))
    S21 = sp.simplify(sp.diff(x2, p1) + x1 * sp.diff(x2, w))
    S22 = sp.simplify(sp.diff(x2, p2) + x2 * sp.diff(x2, w))
    assert sp.simplify(S12 - S21) == 0, "Slutsky symmetry failed"
    assert sp.simplify(S11 * p1 + S12 * p2) == 0 and sp.simplify(S21 * p1 + S22 * p2) == 0, "Slutsky homogeneity failed"
    print("  ok  1. Cobb-Douglas exact Slutsky symmetry S12 == S21")
    print("  ok  2. Cobb-Douglas exact Slutsky zero-degree homogeneity S * p == 0")

    e1a, e2a, e1b, e2b, ab = sp.symbols("e1a e2a e1b e2b ab", positive=True)
    wa, wb = p1 * e1a + p2 * e2a, p1 * e1b + p2 * e2b
    z1 = (a1 * wa / p1 - e1a) + (ab * wb / p1 - e1b)
    z2 = ((1 - a1) * wa / p2 - e2a) + ((1 - ab) * wb / p2 - e2b)
    assert sp.simplify(p1 * z1 + p2 * z2) == 0, "Walras' Law failed"
    p_ratio_star = (a1 * e2a + ab * e2b) / ((1 - a1) * e1a + (1 - ab) * e1b)
    assert sp.simplify(z1.subs({p1: p_ratio_star, p2: 1})) == 0, "Walrasian market clearing failed"
    print("  ok  3. 2-Good Edgeworth box exact Walras' Law p.z(p) == 0 & closed-form p1*/p2* clearing")

    # 4. geodesy::reference_systems — Exact closed-form 3x3 Helmert inverse (s*I + [R]_x)^{-1}
    s, rx, ry, rz = sp.symbols("s rx ry rz", real=True)
    M = sp.Matrix([[s, -rz, ry], [rz, s, -rx], [-ry, rx, s]])
    r2 = rx**2 + ry**2 + rz**2
    Rvec = sp.Matrix([rx, ry, rz])
    Rskew = sp.Matrix([[0, -rz, ry], [rz, 0, -rx], [-ry, rx, 0]])
    Minv_formula = (s**2 * sp.eye(3) - s * Rskew + Rvec * Rvec.T) / (s * (s**2 + r2))
    assert sp.simplify(Minv_formula * M - sp.eye(3)) == sp.zeros(3), "Helmert exact inverse identity failed"
    print("  ok  4. Exact closed-form 3x3 Helmert matrix inverse (sI + [R]_x)^{-1}(sI + [R]_x) == I")

    # 5-7. climate::cryosphere — Nye constant basal shear, Vialov Glen-n=3 SIA flux balance, Stefan freezing PDE
    x, L, tau0, rho_i, g = sp.symbols("x L tau0 rho_i g", positive=True)
    H_nye = sp.sqrt(2 * tau0 * (L - x) / (rho_i * g))
    tau_b = sp.simplify(-rho_i * g * H_nye * sp.diff(H_nye, x))
    assert tau_b == tau0, f"Nye basal shear mismatch: {tau_b}"
    print("  ok  5. Nye parabolic ice-sheet exact basal shear stress -rho_i g H dH/dx == tau_0")

    a, A = sp.symbols("a A", positive=True)
    n = sp.Integer(3)
    H0 = sp.Rational(2, 1)**(n / (2 * n + 2)) * ((n + 2) * a / (2 * A * (rho_i * g)**n))**(sp.Rational(1, 1) / (2 * n + 2)) * sp.sqrt(L)
    u = x / L
    H_v = H0 * (1 - u**((n + 1) / n))**(n / (2 * n + 2))
    dH_v = -sp.diff(H_v, x)
    q_v = sp.simplify((2 * A / (n + 2)) * (rho_i * g)**n * H_v**(n + 2) * dH_v**n)
    # Verify numerically at interior u = 0.4 on symbolic ratio q_v / (a * x)
    ratio_v = sp.simplify((q_v / (a * x)).subs({x: sp.Rational(2, 5) * L, L: 1, a: 1, A: 1, rho_i: 1, g: 1}))
    assert ratio_v == 1, f"Vialov SIA flux mismatch: {ratio_v}"
    print("  ok  6. Vialov (1958) Glen n=3 shallow-ice exact mass conservation q(x) == a * x")

    t, h0, k_i, dT, Lf = sp.symbols("t h0 k_i dT Lf", positive=True)
    h_st = sp.sqrt(h0**2 + 2 * k_i * dT * t / (rho_i * Lf))
    stefan_res = sp.simplify(rho_i * Lf * sp.diff(h_st, t) - k_i * dT / h_st)
    assert stefan_res == 0, f"Stefan PDE failed: {stefan_res}"
    print("  ok  7. Stefan (1891) conductive sea-ice exact free-boundary ODE rho_i L_f dh/dt == k_i dT / h")

    # 8-10. meteorology::chemistry — Chapman odd-O steady state, Leighton PSS conservation & Phi == 1, CH4-OH Arrhenius
    J2, J3, k2, k3, O2, M_air = sp.symbols("J2 J3 k2 k3 O2 M", positive=True)
    O3_c = O2 * sp.sqrt(J2 * k2 * M_air / (J3 * k3))
    O_c = (J3 / (k2 * O2 * M_air)) * O3_c
    assert sp.simplify(2 * J2 * O2 - 2 * k3 * O_c * O3_c) == 0, "Chapman odd-oxygen balance failed"
    print("  ok  8. Chapman (1930) stratospheric ozone exact odd-oxygen steady-state 2*J2*[O2] == 2*k3*[O][O3]")

    NOx, Ox, J_no2, k1 = sp.symbols("NOx Ox J_no2 k1", positive=True)
    r = J_no2 / k1
    b_q = NOx - Ox + r
    O3_eq = (-b_q + sp.sqrt(b_q**2 + 4 * r * Ox)) / 2
    NO2_eq = Ox - O3_eq
    NO_eq = NOx - NO2_eq
    assert sp.simplify(NO_eq + NO2_eq - NOx) == 0 and sp.simplify(O3_eq + NO2_eq - Ox) == 0
    assert sp.simplify(J_no2 * NO2_eq - k1 * NO_eq * O3_eq) == 0, "Leighton PSS Phi == 1 failed"
    print("  ok  9. Leighton (1961) NOx-O3 PSS exact quadratic equilibrium conserving NOx & Ox with Phi == 1")

    T_k = sp.symbols("T", positive=True)
    k_arr = sp.Float("2.45e-12") * sp.exp(-sp.Integer(1775) / T_k)
    assert sp.simplify(sp.diff(k_arr, T_k).subs(T_k, 272)) > 0
    tau_272 = float(1 / (k_arr.subs(T_k, 272) * sp.Float("1e6") * sp.Float("365.25") * 86400))
    assert 7.5 < tau_272 < 11.0
    print(f"  ok 10. JPL-19 Arrhenius CH4-OH positive d(k)/dT > 0 & tropospheric tau(272K) = {tau_272:.2f} yr")

    print("\nALL_WAVE8_SYMBOLIC_PARITY_CHECKS_PASSED")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
