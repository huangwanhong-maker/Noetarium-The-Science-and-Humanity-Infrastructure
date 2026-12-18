"""Print independent continuous-time checks for stormwater.hpp. Requires SciPy."""
from math import exp

from scipy.integrate import solve_ivp
from scipy.optimize import minimize_scalar


def infiltration(front, pond, rain, end):
    """Integrate the wetting-front equation and detect an exhausted pond."""
    def potential(f):
        return 8 * (1 + 33 / f) if f > 0 else float("inf")

    def dry_surface(t, y):
        return pond + rain * t - (y[0] - front)

    dry_surface.terminal = True
    dry_surface.direction = -1
    t, current = 0, front
    kwargs = dict(atol=1e-13, rtol=1e-13, method="DOP853", max_step=.01)
    if pond > 0:
        solution = solve_ivp(lambda t, y: [potential(y[0])], (0, end), [front],
                             events=dry_surface, **kwargs)
        assert solution.success
        t, current = solution.t[-1], solution.y[0, -1]
    if t < end:
        solution = solve_ivp(lambda t, y: [min(rain, potential(y[0]))],
                             (t, end), [current], **kwargs)
        assert solution.success
        current = solution.y[0, -1]
    return current - front


def detention():
    # Impervious 900 m² source, sealed 100 m² cell and outlet reservoir.
    # State entries are detention water and tracer, network water and
    # tracer, cumulative outlet water and tracer, and treatment loss.
    def rhs(t, y, rain):
        water, mass, network, tracer = y[:4]
        flow = min(14.4, water / .75)
        release = mass * flow / water if water > 0 else 0
        washed = 270 * exp(-.04 * rain * t) * .04 * rain
        return [rain - flow, washed - .35 * mass - release, flow - network / .2,
                release - tracer / .2, network / .2, tracer / .2, .35 * mass]

    state, peak = [0.] * 7, 0.
    for lo, hi, rain in [(0., 1., 30.), (1., 3., 0.)]:
        sol = solve_ivp(rhs, (lo, hi), state, args=(rain,), method="DOP853",
                        dense_output=True, rtol=1e-12, atol=1e-13, max_step=.01)
        assert sol.success
        state = sol.y[:, -1]
        opt = minimize_scalar(lambda x: -sol.sol(x)[2] / (.2 * 3600),
                              bounds=(lo, hi), method="bounded")
        peak = max(peak, -opt.fun)
    print("continuous storage, lag, outlet and removal", *state)
    print("continuous peak m³/s", peak)


if __name__ == "__main__":
    for inputs in [(0., 0., 25., 2.), (.3, .7, 25., 2.), (19., 30., 0., 1.)]:
        print("Green-Ampt depth increment (mm)", infiltration(*inputs))
    detention()
