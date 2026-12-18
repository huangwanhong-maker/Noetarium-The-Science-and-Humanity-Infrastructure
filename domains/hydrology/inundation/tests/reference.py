"""Check coupled transfers by solving for final street depths directly.

Run with the path to reference_hydrology_inlets. Needs NumPy and SciPy.
"""
import io
import math
from pathlib import Path
import subprocess
import sys

import numpy as np
from scipy.optimize import brentq


def reference(area, dt, pool_area, start, mass, rows):
    def street(row, level):
        bed, h, _, rim, aperture, cap, k, valve = row

        def residual(final):
            u = max(0., bed + final - rim)
            v = max(0., level - rim)
            flux = min(cap, k * max(u, v)**1.5, aperture * math.sqrt(19.62 * abs(u-v)))
            if u < v:
                flux = 0. if valve else -flux
            return (final-h)*area + dt*flux

        return brentq(residual, 0., h+dt*cap/area+1., xtol=1.e-15)

    def signed(level):
        return np.array([(row[1]-street(row, level))*area for row in rows])

    def balance(level):
        return pool_area*level-start-signed(level).sum()

    high = (start+area*rows[:, 1].sum())/pool_area+1.
    level = brentq(balance, 0., high, xtol=1.e-15)
    flow = signed(level)
    concentration = np.divide(rows[:, 2], rows[:, 1], out=np.zeros(len(rows)), where=rows[:, 1] > 0)
    received = flow.clip(min=0.)
    mixed = (mass+received@concentration)/(start+received.sum())
    tracer = np.where(flow >= 0, concentration, mixed)*flow
    values = np.column_stack((rows[:, 1]-flow/area, rows[:, 2]-tracer/area, flow))
    return np.r_[level*pool_area, mass+tracer.sum(), values.ravel()]


def verify(binary):
    rng = np.random.default_rng(95278)
    buf = io.StringIO()
    results = []
    for _ in range(192):
        area, pool_area, start = rng.uniform(.08, 2., 3)
        dt = 10**rng.uniform(-1.5, 1.)
        mass = start*rng.uniform(.1, 3.)
        rows = []
        print(area, dt, pool_area, start, mass, file=buf)
        for _ in range(5):
            bed = rng.uniform(0, 1.)
            h = rng.uniform(0., 1.2) if rng.random() < .9 else 0.
            tracer = h*rng.uniform(0., 2.)
            rim = bed+rng.uniform(0., .15)
            aperture = 10**rng.uniform(-3., -.3)
            cap = rng.uniform(.001, .65)
            weir = rng.uniform(.02, 2.)
            valve = int(rng.random() < .15)
            row = [bed, h, tracer, rim, aperture, cap, weir, valve]
            print(*row, file=buf)
            rows.append(row)
        results.append(reference(area, dt, pool_area, start, mass, np.array(rows)))
    ref = np.array(results)
    data = subprocess.check_output([Path(binary).resolve()], input=buf.getvalue(), text=True)
    actual = np.loadtxt(io.StringIO(data))
    np.testing.assert_allclose(actual, ref, rtol=0., atol=5.e-11)
    flows = ref[:, 4::3]
    counter = np.count_nonzero((flows.max(axis=1) > 1.e-9) & (flows.min(axis=1) < -1.e-9))
    print("cases, quantities, simultaneous return and capture cases, maximum discrepancy")
    print(len(ref), ref.size, counter, np.max(np.abs(actual-ref)))


if __name__ == "__main__":
    verify(sys.argv[1])
