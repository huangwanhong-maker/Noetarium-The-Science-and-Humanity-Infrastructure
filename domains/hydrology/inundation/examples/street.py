"""Replay Naves et al.'s measured street rainfall (CC BY 4.0, doi:10.5281/zenodo.3935914).

Read two ZIP archives and one RAR archive without extracting or modifying them. All data
stay in the explicit cache. See ../README.md for the comparison protocol.
"""
import argparse
import csv
import hashlib
import io
from pathlib import Path
import shutil
import subprocess
import tempfile
from zipfile import ZipFile

import numpy as np
from scipy.interpolate import LinearNDInterpolator, NearestNDInterpolator

RECORD = "https://zenodo.org/api/records/3935914/files/"
RAIN = "2_Rain_intensity_maps.zip"
BED = "3_Elevation_data.zip"
LAB = "5_Hydraulic_tests.rar"
SHA = {
    RAIN: "e612abe7128039d379fd8c46aa0f4e8452752a84a23c72ca0aec897ee5ad2dc6",
    BED: "1ffd270e50d6c68fc73c072fdc32335dcc8b1e5d266f3a9c52a14ae663dda91f",
    LAB: "3136120595517b9ee6a9c4816e60c839e15c45caddffc0c7837c5c9c73ede19b",
}


def verify(f, name):
    digest = hashlib.file_digest(f, "sha256").hexdigest()
    if digest != SHA[name]:
        raise ValueError(f"Unexpected data for {name}: {digest}")


def prepare(path, fetch):
    path.mkdir(parents=True, exist_ok=True)
    for name in SHA:
        if fetch and not (path / name).exists():
            with tempfile.TemporaryFile(dir=path) as tmp:
                subprocess.run(["curl", "-fsSL", "--max-time", "240", "--max-filesize",
                                "10000000", RECORD + name + "/content"], stdout=tmp, check=True)
                tmp.seek(0)
                verify(tmp, name)
                tmp.seek(0)
                with (path / name).open("xb") as out:
                    shutil.copyfileobj(tmp, out)
        with (path / name).open("rb") as fh:
            verify(fh, name)


def sample(points, xy):
    z = LinearNDInterpolator(points[:, :2], points[:, 2])(xy)
    missing = np.isnan(z)
    z[missing] = NearestNDInterpolator(points[:, :2], points[:, 2])(xy[missing])
    return z


def lab_lines(path, key):
    data = subprocess.check_output(["bsdtar", "-xOf", path / LAB, key])
    return data.decode("utf-8-sig").splitlines()


def grid(path, nominal, dx):
    # Nominal footprint from figure 2, origin at the base of the kerb.
    rows, cols = round(5.8/dx), round(5.7/dx)
    x, y = np.meshgrid((np.arange(cols)+.5)*dx-1.2, 5.8-(np.arange(rows)+.5)*dx)
    x, y = x.ravel(), y.ravel()
    xy = np.column_stack((x, y))
    with ZipFile(path / BED) as archive:
        xyz = np.loadtxt(archive.open("3_Elevation_data/XYZ_Puntual.xyz"))
    if xyz.shape != (210, 3):
        raise ValueError("Expected 210 point measurements")
    # The foot of the kerb has surveyed x offsets down to -9.1 mm.
    z = np.zeros(len(x))
    for subset, use in [(xyz[:, 0] < -.02, x < 0), (xyz[:, 0] >= -.02, x >= 0)]:
        z[use] = sample(xyz[subset], xy[use])
    with ZipFile(path / RAIN) as archive:
        name = f"2_Rain_intensity_maps/Rain_intensity_{nominal}mmh.csv"
        obs = np.loadtxt(archive.open(name), delimiter=";", skiprows=1)
    if obs.shape != (144, 3):
        raise ValueError("Expected 144 rain gauges")
    rate = sample(obs, xy)
    # Equal lumped apertures, assigned to cells whose centres are inside
    # the measured squares. North is the high-y outflow channel.
    pot = np.zeros(len(x), dtype=int)
    for j, start in enumerate((1.4, 5.0), 1):
        pot[(x >= .02) & (x < .32) & (y >= start) & (y < start+.3)] = j
        np.testing.assert_allclose(np.count_nonzero(pot == j)*dx**2, .09)
    lines = lab_lines(path, "Measuring_points.csv")
    sensors = [row for row in csv.reader(lines, delimiter=";") if row[2] == "Surface"]
    if [row[0] for row in sensors] != [f"S{i}" for i in range(7, 13)]:
        raise ValueError("Expected S7 through S12")
    gauges = [int((5.8-float(row[4]))/dx)*cols + int(round((float(row[3])+1.2)/dx, 10))
              for row in sensors]
    return rows, cols, z, rate, pot, gauges


def simulate(args, nominal):
    dx = args.spacing
    rows, cols, z, rate, pots, gauges = grid(args.cache, nominal, dx)
    buf = io.StringIO()
    print(rows, cols, dx, args.manning, args.opening, file=buf)
    np.savetxt(buf, np.column_stack((z, rate, pots)), fmt=["%.17g", "%.17g", "%d"])
    print(*gauges, file=buf)
    out = subprocess.check_output([args.exe.resolve()], input=buf.getvalue(), text=True)
    history = np.loadtxt(io.StringIO(out))
    if history.shape != (120, 13) or not np.isfinite(history).all() or history.min() < 0:
        raise ValueError("Invalid model results")
    # Independent imposed-rain integral and complete five-second water ledger.
    t, rain, stored = history[:, :3].T
    np.testing.assert_array_equal(t, np.arange(5, 601, 5))
    np.testing.assert_allclose(rain, (t <= 300)*rate.sum()*dx**2*5/3600000, atol=2e-14, rtol=0)
    np.testing.assert_allclose(np.cumsum(rain-history[:, 3:6].sum(axis=1)), stored, atol=1e-11, rtol=0)
    return history


def observations(path, nominal):
    index = {30: 1, 50: 3, 80: 5}[nominal]

    def read(i, mode, flow):
        suffix = "Flow_Processed(Ls)" if flow else "Depth_Processed(mm)"
        key = f"HY{i:02}_{nominal}_{mode}/{suffix}.csv"
        lines = lab_lines(path, key)
        if flow and lines[0].split(",")[:4] != ["Time(s)", "Q_Outlet(L/s)", "Q_GP1(L/s)", "Q_GP2(L/s)"]:
            raise ValueError("Unexpected gully labels")
        values = np.genfromtxt(lines, delimiter="," if flow else ";", skip_header=1,
                               usecols=range(4 if flow else 13))
        np.testing.assert_allclose(values[:, 0], np.linspace(0, 600, 1201 if flow else 3001))
        return values

    diverted = read(index, "GP", True)
    connected = read(index+1, "O", True)
    depths = read(index, "GP", False)
    # Keep measurement configurations separate. Skip the final point for
    # half-open five-second flow intervals and use endpoints for depths.
    q = np.column_stack((diverted[:-1, 2:4], connected[:-1, 1])).reshape(120, 10, 3).mean(axis=1)
    h = depths[25::25, 7:]
    if not np.isfinite(q).all() or not np.isfinite(h).all():
        raise ValueError("Missing measurement for selected sensors")
    return q, h


def compare(args, nominal):
    history = simulate(args, nominal)
    q, h = observations(args.cache, nominal)
    # Transfer through the two street inlets and total surface export as
    # proxies for the diverted gully series and the connected outlet.
    outputs = history[:, 3:6]*1000/5
    model = np.column_stack((outputs[:, 1:], outputs.sum(axis=1)))
    depth = 1000*history[:, 6:12]
    plateau = (history[:, 0] > 180) & (history[:, 0] <= 280)
    print("nominal mm/h, spacing m, n, opening fraction", nominal, args.spacing, args.manning, args.opening)
    print("water in L, final pond L", history[:, 1].sum()*1000, history[-1, 2]*1000)
    print("180-280 s, GP1 GP2 Qout L/s, measured and model")
    print(q[plateau].mean(axis=0), model[plateau].mean(axis=0))
    print("180-280 s, S7-S12 mm, measured and model")
    print(h[plateau].mean(axis=0), depth[plateau].mean(axis=0))
    print("all 5 s bins MAE, L/s by flow gauge and pooled depth mm")
    print(np.abs(q-model).mean(axis=0), np.abs(h-depth).mean(), flush=True)
    if args.save:
        dest = args.cache / f"series-{nominal}-{args.spacing}-{args.manning}-{args.opening}.tsv"
        np.savetxt(dest, np.column_stack((history, q, h)), delimiter="\t",
                   header="t rain_m3 store_m3 lateral_m3 g1_m3 g2_m3 S7m S8m S9m S10m S11m S12m steps "
                          "g1_Ls g2_Ls outlet_Ls S7mm S8mm S9mm S10mm S11mm S12mm")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("cache", type=Path)
    parser.add_argument("exe", type=Path)
    parser.add_argument("--fetch", action="store_true")
    parser.add_argument("--save", action="store_true", help="write results to the data cache")
    parser.add_argument("--spacing", type=float, choices=(.1, .05), default=.1)
    parser.add_argument("--manning", type=float, default=.016)
    parser.add_argument("--opening", type=float, default=1.)
    parser.add_argument("--rain", type=int, nargs="+", choices=(30, 50, 80), default=(30, 50, 80))
    args = parser.parse_args()
    prepare(args.cache, args.fetch)
    for nominal in args.rain:
        compare(args, nominal)
