"""Independent SymPy symbolic parity suite for Wave 10 Finale (ADR 0293 — 100th SymPy Check!):
  - markets::competition (merger Delta-HHI, symmetric n-firm Cournot Nash FOC & competitive limit)
  - linguistics::phonetics (Mel forward/inverse exact bijection, uniform vocal-tract schwa 1:3:5, Fant DC unity)
"""

from __future__ import annotations

import sympy as sp


def main() -> int:
    print("=== Wave 10 Symbolic Parity Checks (SymPy Checks #96-#100) ===")

    # 1. Exact merger Delta-HHI == 2 * s1 * s2
    s1, s2 = sp.symbols("s1 s2", positive=True)
    assert sp.simplify((s1 + s2)**2 - s1**2 - s2**2 - 2 * s1 * s2) == 0
    print("  ok  1. Merger HHI exact identity (s1 + s2)^2 - s1^2 - s2^2 == 2*s1*s2")

    # 2. Symmetric n-firm Cournot Nash equilibrium FOC & competitive limit lim_{n->oo} P(n) == c
    a, b, c, n, qi, Q_other = sp.symbols("a b c n qi Q_other", positive=True)
    profit_i = (a - b * (qi + Q_other) - c) * qi
    foc = sp.diff(profit_i, qi).subs(Q_other, (n - 1) * qi)
    q_star = sp.solve(foc, qi)[0]
    assert sp.simplify(q_star - (a - c) / ((n + 1) * b)) == 0
    P_star = sp.simplify(a - b * n * q_star)
    assert sp.limit(P_star, n, sp.oo) == c
    print("  ok  2. Symmetric n-firm Cournot exact Nash q* = (a-c)/((n+1)b) & lim_{n->oo} P* == c")

    # 3. Mel scale exact bijection mel_to_hz(hz_to_mel(f)) == f
    f = sp.symbols("f", positive=True)
    m = 2595 * sp.log(1 + f / 700, 10)
    f_back = 700 * (10**(m / 2595) - 1)
    assert sp.simplify(f_back - f) == 0
    print("  ok  3. O'Shaughnessy Mel scale exact symbolic bijection mel_to_hz(hz_to_mel(f)) == f")

    # 4. Uniform vocal-tract quarter-wave odd harmonics (L = 17.5 cm, c = 350 m/s -> 500, 1500, 2500 Hz)
    c_air, L_vt = sp.Rational(350), sp.Rational(175, 1000)
    formants = [(2 * k - 1) * c_air / (4 * L_vt) for k in (1, 2, 3)]
    assert formants == [500, 1500, 2500]
    print("  ok  4. Uniform vocal-tract schwa quarter-wave resonances == [500, 1500, 2500] Hz")

    # 5. Fant (1960) resonator DC unity |H(0)| == 1 & resonance gain > 1 for underdamped B < F
    F_f, B_f = sp.symbols("F B", positive=True)
    num = F_f**2 + (B_f / 2)**2
    H_f = num / sp.sqrt((num - f**2)**2 + (f * B_f)**2)
    assert sp.simplify(H_f.subs(f, 0) - 1) == 0
    assert float(H_f.subs({f: 500, F_f: 500, B_f: 60})) > 8.0
    print("  ok  5. Fant (1960) source-filter resonator DC gain |H(0)| == 1 & resonance peak")

    print("\nALL_WAVE10_SYMBOLIC_PARITY_CHECKS_PASSED")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
