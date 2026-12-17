"""Regenerate the frozen independent inspiral samples with lalsuite==8.0.2."""

from importlib.metadata import version
from math import log, pi
from pathlib import Path

import lal
import lalsimulation as ls


# m1 m2 chi1 chi2 Lambda1 Lambda2 kappa1 kappa2 distance_Mpc frequencies_Hz
cases = [
    (1.4, 1.4, 0, 0, 0, 0, 1, 1, 10, [20, 42, 90, 177, 602, 1300]),
    (1.4, 1.4, 0, 0, 370, 370, 1, 1, 44, [17, 31, 72, 288, 777, 1250]),
    (1.6, 1.3, .1, -.05, 111, 550, 4, 7, 125, [20, 44, 80, 171, 555, 1000]),
    (1.2, 5.9, -.09, .63, 812, 0, 6.5, 1, 175, [12, 23, 71, 120, 341, 540]),
    (18, 9, -.71, .43, 0, 0, 1, 1, 870, [10, 20, 30, 60, 90, 140]),
]


def samples(m1, m2, s1, s2, l1, l2, k1, k2, distance, frequencies):
    for pn in ([10, 12, 15] if l1 or l2 else [15]):
        p = lal.CreateDict()
        ls.SimInspiralWaveformParamsInsertPNAmplitudeOrder(p, 0)
        ls.SimInspiralWaveformParamsInsertPNPhaseOrder(p, 7)
        ls.SimInspiralWaveformParamsInsertPNSpinOrder(p, 7)
        ls.SimInspiralWaveformParamsInsertPNTidalOrder(p, pn)
        ls.SimInspiralWaveformParamsInsertTidalLambda1(p, float(l1))
        ls.SimInspiralWaveformParamsInsertTidalLambda2(p, float(l2))
        ls.SimInspiralWaveformParamsInsertdQuadMon1(p, float(k1 - 1))
        ls.SimInspiralWaveformParamsInsertdQuadMon2(p, float(k2 - 1))
        # 1 Hz bins give an integer number of cycles from LAL's -1 s epoch.
        # An orbital phase of 3 pi/8 cancels the sign and stationary-phase offset.
        h = ls.SimInspiralTaylorF2(
            3 * pi / 8, 1., m1 * lal.MSUN_SI, m2 * lal.MSUN_SI, s1, s2,
            min(frequencies), max(frequencies), 0., distance * 1e6 * lal.PC_SI, p)
        series = ls.SimInspiralTaylorF2AlignedPhasing(m1, m2, s1, s2, p)
        for f in frequencies:
            v = (pi * lal.MTSUN_SI * (m1 + m2) * f) ** (1 / 3)
            phase = sum((x + y * log(v)) * v ** (i - 5)
                        for i, (x, y) in enumerate(zip(series.v, series.vlogv)))
            z = h.data.data[f]
            yield m1, m2, s1, s2, l1, l2, k1, k2, distance, pn, f, phase, z.real, z.imag


if __name__ == "__main__":
    if version("lalsuite") != "8.0.2":
        raise RuntimeError("The reference implementation is pinned to lalsuite==8.0.2")
    with Path(__file__).with_suffix(".txt").open("w", encoding="ascii") as out:
        print("# m1 m2 chi1 chi2 Lambda1 Lambda2 kappa1 kappa2 Mpc tidal_power Hz phase Re Im", file=out)
        for case in cases:
            for sample in samples(*case):
                print(*(format(v, ".17g") for v in sample), file=out)
