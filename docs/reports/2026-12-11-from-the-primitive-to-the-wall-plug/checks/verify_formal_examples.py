"""Independent arithmetic checks for the manuscript's analytical worked examples.

These checks use exact rational arithmetic where possible. They neither rerun the
empirical study nor establish hardware calibration or floating-point certification.
"""

from __future__ import annotations

import json
import math
from fractions import Fraction as Q
from pathlib import Path


def main() -> None:
    checks: dict[str, bool] = {}

    def check(name: str, condition: bool) -> None:
        checks[name] = bool(condition)
        if not condition:
            raise AssertionError(name)

    bias, variance, target = Q(2, 100), Q(1, 100), Q(25, 1000)
    repetitions = math.ceil(variance / (target * target - bias * bias))
    check("biased averaging count", repetitions == 45)
    check("averaging accepts minimal count", bias * bias + variance / repetitions <= target * target)
    check("previous averaging count fails", bias * bias + variance / (repetitions - 1) > target * target)
    correlated_floor = bias * bias + Q(1, 10) * variance
    check("correlated error floor", correlated_floor > target * target)
    check("success-based repetition", Q(1, 5) ** 3 <= Q(1, 100) < Q(1, 5) ** 2)

    share = Q(40, 40 + 50)
    check("complement-based share", share == Q(4, 9))
    check("stage-removal factor", 1 / (1 - share) == Q(9, 5))
    for e in range(20, 41):
        for rest in range(50, 71):
            check_value = Q(e, e + rest)
            if not Q(20, 90) <= check_value <= share:
                raise AssertionError("stage share enclosure")
    check("positive comparison bounds", Q(120, 110) == Q(12, 11) and Q(180, 70) == Q(18, 7))
    check("missing-stage verdict becomes unresolved", Q(120, 160) < 1 < Q(180, 70))

    shared = [Q(2 * x + 1, x + 1) for x in (1, 3)]
    check("dependency-aware ratio", shared == [Q(3, 2), Q(7, 4)])
    check("independent ratio relaxation", Q(3, 4) < min(shared) < max(shared) < Q(7, 2))
    for a in (Q(i, 100) for i in range(101)):
        total = (1 - a) ** 2 + a * a
        if total != 2 * (a - Q(1, 2)) ** 2 + Q(1, 2):
            raise AssertionError("mixed-variable completed square")
        if not Q(1, 2) <= total <= 1:
            raise AssertionError("mixed-variable range")
    check("mixed-variable stationary point", (1 - Q(1, 2)) ** 2 + Q(1, 2) ** 2 == Q(1, 2))

    q, cold, intermediate, room = Q(1), Q(4), Q(40), Q(300)
    w1 = q * (intermediate / cold - 1)
    w2 = (q + w1) * (room / intermediate - 1)
    check("ideal cascade identity", w1 + w2 == q * (room / cold - 1) == 74)
    w1 = q * (intermediate / cold - 1) / Q(1, 2)
    w2 = (q + w1) * (room / intermediate - 1) / Q(1, 4)
    check("nonideal cascade", w1 == 18 and w2 == 494 and w1 + w2 == 512)
    check("supply and facility allocation", (w1 + w2) * Q(6, 5) / Q(4, 5) == 768)

    fabrication, lifetime, utilisation, duration = Q(100), Q(1000), Q(1, 2), Q(1)
    throughput = lifetime * utilisation / duration
    check("lifetime throughput", throughput == 500)
    check("embodied allocation", fabrication / max(Q(1), throughput) == Q(1, 5))
    check("embodied cap", fabrication / max(Q(1), Q(1, 10) * utilisation / duration) == fabrication)

    upper_violation = 1 - 0.05 ** (1 / 300)
    check("zero-failure bound", math.isclose(upper_violation, 0.00994, abs_tol=5e-6))
    check("matrix spectral norm", math.isclose((1 + math.sqrt(2)) ** 2, 3 + 2 * math.sqrt(2)))

    result = {"status": "passed", "checks": checks,
              "scope": "analytical worked examples; no new empirical or hardware results"}
    output = Path(__file__).resolve().parents[1] / ".build" / "formal-examples.json"
    output.parent.mkdir(exist_ok=True)
    output.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    print(f"Analytical examples: {len(checks)} checks passed.")


if __name__ == "__main__":
    main()
