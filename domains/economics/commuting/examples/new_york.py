"""Reproduce a closed-city exercise from US Census 2016–2020 ACS Table 1.

The optional C++ example reads counts and margins on standard input. This
independent comparison uses a levels formulation, SciPy's hybrid root solver
with numerical derivatives, and separate full solves for count sensitivities.
"""
import argparse
import hashlib
from pathlib import Path
import subprocess

import numpy as np
from openpyxl import load_workbook
from scipy.optimize import root


URL = "https://www2.census.gov/programs-surveys/demo/tables/metro-micro/2020/commuting-flows-2020/table1.xlsx"
SHA256 = "1dbf52bede8af185ec487e193903e19332c9633cbb3da689afcc382fef7317ee"
COUNTIES = ["005", "047", "061", "081", "085"]  # Bronx, Kings, New York, Queens, Richmond


def census(path, fetch):
    if not path.exists() and fetch:
        data = subprocess.check_output(
            ["curl", "--fail", "--silent", "--show-error", "--location", "--max-time", "90", URL]
        )
        if hashlib.sha256(data).hexdigest() != SHA256:
            raise ValueError("Downloaded workbook differs from the reference release")
        path.parent.mkdir(parents=True, exist_ok=True)
        with path.open("xb") as stream:
            stream.write(data)
    if hashlib.sha256(path.read_bytes()).hexdigest() != SHA256:
        raise ValueError("Wrong workbook or changed release")
    w = load_workbook(path, data_only=True, read_only=True)
    worker, margin = np.zeros((2, 5, 5))
    residents = jobs = 0
    for a, b, _, _, e, f, _, _, number, moe in w["Table 1"].iter_rows(min_row=9, values_only=True):
        home = a == "36" and b in COUNTIES
        work = e == "036" and f in COUNTIES
        if home:
            residents += number
        if work:
            jobs += number
        if home and work:
            i, j = COUNTIES.index(b), COUNTIES.index(f)
            if worker[i, j] or not number or not moe:
                raise ValueError("Expected one positive flow and margin per pair")
            worker[i, j], margin[i, j] = number, moe
    w.close()
    if (residents, jobs, worker.sum()) != (3924213, 4643412, 3643545) or worker.min() <= 0:
        raise ValueError("ACS coverage check failed")
    print(f"FIPS order {COUNTIES}   residents {residents}   jobs {jobs}   internal {int(worker.sum())}")
    return worker, margin


def scenario(c, eta, stock, route=.96):
    residents, jobs = c.sum(axis=1), c.sum(axis=0)
    p = c / residents[:, None]
    q = residents / residents.sum()
    u = np.ones_like(c)
    u[[0, 1, 3, 4], 2] = route
    supply = np.ones(5)
    supply[2] = stock

    def evaluate(x):
        w, r = x[:5], x[5:]
        z = p * (u * w)**5
        access = z.sum(axis=1)**.2
        h = access / r**.3
        home = q * h**eta
        home /= home.sum()
        work = z / z.sum(axis=1)[:, None]
        flow = c.sum() * home[:, None] * work
        return flow, h, home, work

    def equations(x):
        f = evaluate(x)[0]
        wages, rents = x[:5], x[5:]
        # Wage = marginal product. Demand for housing equals floor area supplied.
        return np.r_[wages - (jobs/f.sum(axis=0))**.25,
                     (f @ wages)/(residents*rents) - supply*np.sqrt(rents)]

    result = root(equations, np.ones(10), method="hybr", options={"xtol": 1.e-12})
    if not result.success or np.max(np.abs(equations(result.x))) > 2.e-11:
        raise ValueError("Independent solve failed")
    f, h, home, work = evaluate(result.x)
    wage, rent = result.x[:5], result.x[5:]
    r = f/f.sum()
    utility = np.log(q @ h**eta)/eta if eta else q @ np.log(h)
    gain = np.log(u*wage) - .3*np.log(rent[:, None])
    welfare = np.array([utility, r.sum(axis=0) @ np.log(wage), (r*np.log(u)).sum(),
                        -.3*home @ np.log(rent), (r*np.log(work/p)).sum()/5.,
                        home @ np.log(home/q)/eta if eta else 0., (c*gain).sum()/c.sum()])
    return dict(jobs=f.sum(axis=0), residents=f.sum(axis=1), flow=f.ravel(),
                wage=wage, rent=rent, housing=supply*rent**.5, utility=np.log(h), welfare=welfare)


def compare(c, margin, eta, stock):
    y = scenario(c, eta, stock)

    def target(counts):
        r = scenario(counts, eta, stock)
        return np.array([np.log(r["jobs"][2]/counts[:, 2].sum()), r["welfare"][0]])

    # Recompute the benchmark margins, all choice shares and the equilibrium
    # with one perturbed estimate at a time.
    effects = np.zeros((2, c.size))
    for i in range(c.size):
        d = np.zeros_like(c)
        d.flat[i] = c.flat[i]*1.e-4
        effects[:, i] = (target(c+d)-target(c-d))/(2*d.flat[i])*margin.flat[i]/1.645
    total = np.sum(abs(effects), axis=1)
    minimum = np.maximum(0., 2*abs(effects).max(axis=1)-total)
    sd = np.stack([minimum, np.linalg.norm(effects, axis=1), total], axis=1)
    y.update(log_jobs=np.r_[target(c)[0], sd[0]], log_jobs_effects=effects[0], welfare_sd=sd[1])
    # Separate model solves for the derivatives along the joint path.
    sources = np.zeros(2)
    nodes, weights = np.polynomial.legendre.leggauss(8)
    for node, weight in zip(nodes, weights):
        h = (1+node)/2
        for j, shift in enumerate([.96, stock]):
            step = 1.e-4

            def level(a):
                return scenario(c, eta, stock**h * np.exp(a*(j == 1)),
                                .96**h * np.exp(a*(j == 0)))["welfare"][0]

            slope = (level(-2*step) - 8*level(-step) + 8*level(step) - level(2*step))/(12*step)
            sources[j] += .5*weight*np.log(shift)*slope
    y["welfare_sources"] = sources
    return y


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("workbook", type=Path, help="path to Table 1 (.xlsx)")
    parser.add_argument("--fetch", action="store_true", help="fetch the pinned release if missing")
    parser.add_argument("--exe", type=Path, help="path to example_economics_commuting")
    args = parser.parse_args()
    c, margin = census(args.workbook, args.fetch)
    expected = {}
    for name, eta, stock in [("fixed", 0., 1.), ("mobile", 1.5, 1.), ("housing", 1.5, 1.05)]:
        y = compare(c, margin, eta, stock)
        expected.update({name+"_"+key: x for key, x in y.items()})
        print(name, "Manhattan employment, log change and SD range", y["log_jobs"])
        print("rent ratios", y["rent"], "wage ratios", y["wage"])
        print("log welfare", y["welfare"], "SD range", y["welfare_sd"], "path", y["welfare_sources"])
    if args.exe:
        data = " ".join(str(x) for x in np.r_[c.ravel(), margin.ravel()])
        output = subprocess.run([args.exe.resolve()], input=data, capture_output=True, check=True, text=True)
        actual = {line.split()[0]: np.array(line.split()[1:], float) for line in output.stdout.splitlines()}
        if expected.keys() != actual.keys():
            raise ValueError("Unexpected C++ output")
        for key, v in expected.items():
            np.testing.assert_allclose(actual[key], v, rtol=2.e-10, atol=8.e-12, err_msg=key)
        print(f"C++ and independent reference agree on {sum(v.size for v in expected.values())} numbers")
