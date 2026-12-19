"""Panel mixture verification using the Apollo Swiss rail stated-choice sample."""
import argparse
from hashlib import sha256
from itertools import product
from pathlib import Path
import subprocess

import numpy as np
import rdata
from scipy.optimize import brentq, least_squares
from scipy.special import expit, log_expit, logsumexp

FILE = "apollo_swissRouteChoiceData.RData"
URL = "https://raw.githubusercontent.com/cran/apollo/82ef716d8b0467efb2a87e24df119456ab8518a5/data/" + FILE
DIGEST = "b9603416d97adc71d2e6f75e85b593e80acf764eba9eabd0a947a66df1fdd393"
TEST = np.arange(388) % 4 == 3


def load(folder, fetch=False):
    path = folder / FILE
    if path.is_file():
        raw = path.read_bytes()
    elif fetch:
        raw = subprocess.check_output(["curl", "-fsSL", "--proto", "=https", "--max-time", "60",
                                       "--max-filesize", "100000", "--retry", "2", URL])
    else:
        raise FileNotFoundError(f"Supply {path} or use --fetch")
    if sha256(raw).hexdigest() != DIGEST:
        raise ValueError("unexpected survey release")
    if not path.exists():
        folder.mkdir(parents=True, exist_ok=True)
        path.write_bytes(raw)
    frame = rdata.read_rda(path)["apollo_swissRouteChoiceData"]
    if frame.shape != (3492, 16) or frame.ID.nunique() != 388 or not (frame.groupby("ID").size() == 9).all():
        raise ValueError("unexpected panel sizes")
    names = "choice tt1 tc1 hw1 ch1 tt2 tc2 hw2 ch2".split()
    rows = frame.sort_values("ID", kind="stable")[names].to_numpy(dtype=float)
    if not np.all(np.isfinite(rows)) or not np.isin(rows[:, 0], [1, 2]).all() or rows.min() < 0:
        raise ValueError("missing or invalid choices")
    return rows.reshape(388, 9, 9)


def run(binary, panels):
    source = "\n".join(" ".join(map(str, [int(row[0]), *row[1:]])) for row in panels.reshape(-1, 9))
    output = subprocess.check_output([binary.resolve()], input=source+"\n", text=True)
    results = {}
    for line in output.splitlines():
        key, variant, *columns = line.split()
        results.setdefault((key, int(variant)), []).append(np.array(columns, dtype=float))
    if sum(map(len, results.values())) != 299:
        raise ValueError("unexpected result coverage")
    return {key: np.vstack(rows) for key, rows in results.items()}


def support(variant):
    points = np.array(list(product((.08, .25, .8), (8., 24., 56.), (0., 6., 18.), (0., 3., 9.))))
    if variant == 2:
        points[:, 1:] *= .75
    return points


def utilities(x, points):
    scale, hours, headway, change = points.T
    beta = -np.column_stack((hours/60, np.ones(len(points)), headway/60, change)) * scale[:, None]
    return x @ beta.T


def em(likelihood, penalty):
    # Direct EM with uniform pseudo-counts. One allocation per respondent.
    mass = np.full(likelihood.shape[1], 1/likelihood.shape[1])
    for iteration in range(1, 50001):
        allocation = likelihood * mass
        allocation /= allocation.sum(axis=1, keepdims=True)
        update = (allocation.mean(axis=0) + penalty/len(mass)) / (1+penalty)
        if np.max(abs(update/mass-1)) < 1e-12:
            return update, iteration
        mass = update
    raise ArithmeticError("EM convergence")


def criterion(mass, likelihood, penalty):
    return np.log(likelihood @ mass).mean() + penalty*np.log(len(mass)*mass).mean()


def influence(mass, likelihood, penalty):
    # Eliminate the last mass by substitution. Use centered scores and
    # the penalized Hessian in the remaining K-1 ordinary probabilities.
    n = len(likelihood)
    scores = (likelihood[:, :-1] - likelihood[:, -1:]) / (likelihood @ mass)[:, None]
    curvature = scores.T @ scores / n
    curvature += (np.diag(1/mass[:-1]**2) + 1/mass[-1]**2) * penalty / len(mass)
    delta = np.linalg.solve(curvature, (scores - scores.mean(axis=0)).T).T
    return np.column_stack((delta, -delta.sum(axis=1)))


def policy(points, mass, responses):
    def scenario(fare, headway):
        menu = np.array([[45, 12, 30, 0], [32, fare, headway, 1]])
        v = utilities(menu, points)
        p = expit(v[1] - v[0])
        return p, 12 + p*(fare-12), logsumexp(v, axis=0)/points[:, 0]

    def summarize(x):
        return mass @ x, (responses @ x).std(ddof=1)/np.sqrt(len(responses))

    p0, revenue0, value0 = scenario(13, 30)
    p, revenue, value = scenario(14.5, 15)
    benefit = value - value0
    losses = (benefit < -1e-10).astype(float)
    result = [v for x in (p0, p, revenue-revenue0, benefit, losses) for v in summarize(x)]
    fare = brentq(lambda x: mass @ scenario(x, 15)[0] - .45, 0, 50)
    x, sd = summarize(scenario(fare, 15)[0])
    slope = mass @ (scenario(fare+1e-4, 15)[0]-scenario(fare-1e-4, 15)[0])/2e-4
    return np.r_[result, fare, x, slope, sd / -slope], benefit


def frontier(mass, likelihood, penalty, score, allowance):
    # Independently solve stationarity, simplex and objective-level
    # equations simultaneously, in log weights and log multiplier.
    k = len(mass)
    best = criterion(mass, likelihood, penalty)

    def equations(z, jacobian=False):
        w, t, lagrange = np.exp(z[:k]), np.exp(z[k]), z[-1]
        ratios = likelihood / (likelihood @ w)[:, None]
        g = ratios.mean(axis=0) + t * score - lagrange
        if not jacobian:
            return np.r_[g + penalty/(k*w), w.sum()-1, criterion(w, likelihood, penalty)-best+allowance]
        u = ratios*w
        matrix = np.zeros((k+2, k+2))
        matrix[:k, :k] = -np.diag(penalty/(k*w))-ratios.T @ u / len(u)
        matrix[:k, k] = t*score
        matrix[:k, k+1] = -1.
        matrix[k, :k] = w
        matrix[k+1, :k] = u.mean(axis=0)+penalty/k
        return matrix

    start = np.r_[np.log(mass), np.log(.05), 1+penalty+.05*(mass @ score)]
    # At an untilted optimum the level constraint is tangent to the
    # simplex. First obtain an interior starting point at a fixed tilt.
    fixed = np.arange(k+2) != k
    def pack(z):
        vector = start.copy()
        vector[fixed] = z
        return vector
    pilot = least_squares(lambda z: equations(pack(z))[:-1], start[fixed],
                          jac=lambda z: equations(pack(z), True)[:-1, fixed], x_scale="jac",
                          xtol=1e-13, gtol=1e-13, ftol=1e-13, max_nfev=300)
    solved = least_squares(equations, pack(pilot.x), jac=lambda z: equations(z, True),
                           x_scale="jac", xtol=1e-13, gtol=1e-13, ftol=1e-13, max_nfev=500)
    if not solved.success or np.max(abs(solved.fun)) > 1e-9:
        raise ArithmeticError(f"profile optimum unresolved {solved.message} {np.max(abs(solved.fun))}")
    return score @ np.exp(solved.x[:k])


def close(actual, target, tol=1e-8):
    np.testing.assert_allclose(actual, target, rtol=0, atol=tol, equal_nan=False)


def verify(data, output):
    y = data[:, :, 0] == 1
    for variant in (0, 1, 2):
        points = support(variant)
        penalty = .10 if variant == 1 else .02
        difference = utilities(data[:, :, 1:5] - data[:, :, 5:9], points)
        logp = log_expit(np.where(y[:, :, None], difference, -difference))
        prob = np.exp(logp.sum(axis=1))
        training = prob[~TEST]
        mass, steps = em(training, penalty)
        objective = criterion(mass, training, penalty)
        fitted, = output["fit", variant]
        close(fitted, np.r_[np.log(training @ mass).mean(), objective, 0, mass])
        predictions = expit(difference[TEST])
        histories = np.cumsum(logp[TEST], axis=1)
        previous = np.pad(histories[:, :-1], ((0, 0), (1, 0), (0, 0)))
        posterior = np.exp(previous + np.log(mass) - logsumexp(previous + np.log(mass), axis=2, keepdims=True))
        online = (posterior * predictions).sum(axis=2)
        redraw = predictions @ mass
        scores = np.log(prob[TEST] @ mass)
        uniform = np.log(prob[TEST].mean(axis=1))
        brier = 2*((online - y[TEST])**2).mean(axis=1)
        close(output["test", variant], np.column_stack((scores, brier, online, redraw, uniform)))
        ref, benefit = policy(points, mass, influence(mass, training, penalty))
        close(output["policy", variant][0], ref)
        redraw_loss = -np.log(np.where(y[TEST], redraw, 1-redraw)).mean(axis=1)
        gain = redraw_loss + scores/9
        print(f"Variant {variant}, EM iterations {steps}, training log likelihood per person {fitted[0]:.7f}")
        print("Test loss per task, prior / redraw / persistent, Brier",
              *np.round([-uniform.mean()/9, redraw_loss.mean(), -scores.mean()/9, brier.mean()], 7))
        print("Paired predictive gain and test SE", gain.mean(), gain.std(ddof=1)/np.sqrt(len(gain)))
        print("Service estimates and SEs, then target fare, share, slope and SE", ref.round(7))
        if variant == 0:
            for row, allowance in zip(output["profile", variant], [.005, .02], strict=True):
                close(row[0], allowance)
                for direction, witness in zip([-1, 1], row[1:].reshape(2, -1)):
                    value, loss, gap, *weights = witness
                    w = np.array(weights)
                    if w.min() <= 0 or loss > allowance+1e-10 or not 0 <= gap <= np.ptp(benefit)*1e-7:
                        raise ValueError("invalid profile witness or gap")
                    close([w.sum(), w@benefit, objective-criterion(w, training, penalty)], [1, value, loss])
                    exact = frontier(mass, training, penalty, direction*benefit, allowance)
                    if not -1e-8 <= exact-direction*value <= gap+1e-8:
                        raise ArithmeticError("independent optimum outside profile bracket")
                print(f"Objective allowance {allowance}, passenger benefit {row[1]:.7f} to {row[85]:.7f}")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("binary", type=Path)
    cli.add_argument("folder", type=Path)
    cli.add_argument("--fetch", action="store_true", help="download the pinned Apollo RData file if absent")
    args = cli.parse_args()
    panels = load(args.folder, args.fetch)
    verify(panels, run(args.binary, panels))
