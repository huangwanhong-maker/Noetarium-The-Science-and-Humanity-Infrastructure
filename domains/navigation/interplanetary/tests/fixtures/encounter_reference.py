"""Independent Cartesian flyby reference. Run with Python 3, NumPy and SciPy."""
from pathlib import Path
import numpy as np
from scipy.integrate import solve_ivp

# Prescribed circular planets, star GM = 1. Positions in the heliocentric frame.
bodies = [(1e-3, 1., 0.), (8e-4, 1.55, .51)]


def planet(t, gm, a, phase):
    n = np.sqrt((1 + gm) / a**3)
    s, c = np.sin(n*t + phase), np.cos(n*t + phase)
    return a*np.array([c, s, 0]), n*a*np.array([-s, c, 0])


def field(t, y):
    r = y[:3]
    accel = -r / np.linalg.norm(r)**3
    for body in bodies:
        p, _ = planet(t, *body)
        accel += body[0] * ((p-r) / np.linalg.norm(p-r)**3 - p / np.linalg.norm(p)**3)
    return np.r_[y[3:], accel]


def radial(t, y):
    p, v = planet(t, *bodies[0])
    return (y[:3]-p) @ (y[3:]-v)


radial.direction = 1
initial = [.91, -.24, .014, .24, 1.42, -.003]
sol = solve_ivp(field, (0, 1), initial, method='Radau', rtol=1e-12, atol=1e-14,
                max_step=.004, events=radial)
assert sol.success and len(sol.t_events[0]) == 1
t = sol.t_events[0][0]
d = np.linalg.norm(sol.y_events[0][0][:3] - planet(t, *bodies[0])[0])
np.savetxt(Path(__file__).with_suffix('.txt'), [np.r_[sol.y[:, -1], t, d]], fmt='%.17g')
