"""Independent synthetic checks. Requires NumPy and SciPy, no data files."""
import numpy as np
from scipy.integrate import solve_ivp
from scipy.optimize import minimize


def fit(pr):
    t, status = np.array([row for risks, _ in pr for row in risks]).T
    losses = status > 0
    counts = np.bincount(status.astype(int))[1:]

    def likelihood(rates):
        total = rates.sum()
        return (
            np.log(-np.expm1(-total * t[losses])).sum()
            + counts @ np.log(rates / total)
            - total * t[~losses].sum()
        )

    opt = minimize(lambda x: -likelihood(np.exp(x)), [-2, -2], method="Nelder-Mead",
                   options={"xatol": 1e-12, "fatol": 1e-13})
    assert opt.success
    rates = np.exp(opt.x)

    # Eliminate the nuisance stem intercepts by explicit differencing.
    score, info, sumsq, constant = 0., 0., 0., 0.
    for _, history in pr:
        times, diameters, sds = np.array(history).T
        incidence = np.diff(np.eye(len(times)), axis=0)
        dt, dy = incidence @ times, incidence @ diameters
        cov = np.diag(dt * .05) + incidence @ np.diag(sds**2) @ incidence.T
        precision = np.linalg.inv(cov)
        info += dt @ precision @ dt
        score += dt @ precision @ dy
        sumsq += dy @ precision @ dy
        constant += np.linalg.slogdet(2 * np.pi * cov)[1]
    drift = score / info
    chisq = sumsq - score * drift
    return np.array([*rates, drift]), (-opt.fun, info**-.5, chisq, -.5 * (constant + chisq))


def census():
    plots = [
        ([(2, 0), (1, 1), (3, 0)], [(1, 20, .1), (2, 19.8, .2), (5, 22, .3)]),
        ([(6, 2), (2, 0), (2.5, 0)], [(0, 12, .3), (4, 13.3, .1)]),
        ([(7, 1), (5, 0), (1, 2)], [(0, 11, .2), (1, 11.6, .3), (4, 13.8, .1), (6, 14.5, .2)]),
    ]
    print("rates and drift, LL(risk), SE(drift), chi², LL(growth)", *fit(plots))
    estimates = np.array([fit(plots[:i] + plots[i+1:])[0] for i in range(3)])
    print("delete-plot covariance", np.cov(estimates.T, ddof=0) * 2)


def stand():
    # ODE in live diameter, abundance, explicit carbon pools and cumulative
    # fluxes. The C++ implementation uses closed forms and quadrature instead.
    years = 6.5
    initial = np.array([16, 32, 500, 100, 500, 750, 350, 1100, 400, 0, 0, 0, 0, 0.])
    stress = .8 + (.15-.8) * 3 / years * (1-np.exp(-years/3))
    areas = np.pi * initial[2:4] * (initial[:2]/200)**2
    bal = np.array([areas[1], 0])
    speed = .9 * np.exp(-.007*areas.sum() - .021*bal - .2*stress)
    h = .012 + .0002*areas.sum() + .0004*bal + .018*stress
    a, b, c = np.array([.03, .07, .13]) * 2**.37

    def mass(d):
        wood = .47 * .11 * d**2.35
        return wood, wood * .21 * np.exp(.9/d)

    def rhs(_, y):
        d, n = y[:2], y[2:4]
        s, down, r, long, short = y[4:9]
        g = speed * (1-d/65)
        wood, root = mass(d)
        live_gain = (g*n/d) @ (2.35*(wood+root)-root*.9/d)
        m = h*n @ wood
        below = h*n @ root
        return np.r_[g, -n*h, .7*m-(a+.08)*s, .3*m+.08*s-b*down, below-c*r,
                     -.02*long, -.34*short, live_gain, a*s+b*down+c*r, .02*long+.34*short, m+below, .08*s]

    sol = solve_ivp(rhs, [0, years], initial, method="DOP853", atol=1e-12, rtol=1e-13)
    assert sol.success
    y = sol.y[:, -1].copy()
    print("before interventions", y)
    d, n = y[:2], y[2:4]
    wood, root = mass(d)
    area = (np.pi*(d/200)**2) @ n
    cut = (area-13)/(np.pi*(d[0]/200)**2)
    assert 0 < cut < n[0]
    n[0] -= cut
    y[5:9] += cut * np.array([.25*wood[0], root[0], .4*wood[0], .2*wood[0]])
    print("cut stems, fuel", cut, .15*cut*wood[0])
    killed = n * (1-.78**1.4)
    n -= killed
    burn = .2*y[4] + .4*y[5] + .3*(killed @ wood)
    y[4] = .8*y[4] + .7*(killed @ wood)
    y[5] *= .6
    y[6] += killed @ root
    ingrowth = sum(mass(5)) * 55
    print("final state", y, "fire, ingrowth, final stock", burn, ingrowth,
          n @ (wood + root) + ingrowth + y[4:9].sum())


if __name__ == "__main__":
    np.set_printoptions(precision=15)
    census()
    stand()
