"""Extract only the 11 April high band. Use --compare for NumPy closure diagnostics."""
import argparse
from pathlib import Path
import tarfile

cache = Path(__file__).resolve().parents[4] / "data/cache/eht-m87"
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--compare", action="store_true")
args = parser.parse_args()

name = "EHTC_FirstM87Results_Apr2019/csv/SR1_M87_2017_101_hi_hops_netcal_StokesI.csv"
with tarfile.open(cache / "2017.csv.tgz", "r:gz") as archive:
    (cache / "april11.csv").write_bytes(archive.extractfile(name).read())

if args.compare:
    import numpy as np

    a = np.genfromtxt(cache / "april11.csv", delimiter=",", dtype=None, encoding="ascii",
                      names="time,i,j,u,v,amp,phase,sigma")
    # Match rows by timestamp before forming a triangle. These baselines
    # have the orientations AA-AZ, AZ-LM, AA-LM in this release.
    z = []
    for i, j in (("AA", "AZ"), ("AZ", "LM"), ("AA", "LM")):
        rows = a[(a["i"] == i) & (a["j"] == j) & (a["amp"] >= 7*a["sigma"])]
        z.append(dict(zip(rows["time"], np.deg2rad(rows["phase"]))))
    t = sorted(set(z[0]) & set(z[1]) & set(z[2]))
    phase = np.array([z[0][x] + z[1][x] - z[2][x] for x in t])
    mean = np.exp(1j*phase).mean()
    print("Rows, unique times, triangles, mean direction (rad), mean resultant length")
    print(len(a), len(np.unique(a["time"])), len(t), np.angle(mean), abs(mean))
    r = np.hypot(a["u"], a["v"]) / 1e9
    for lo, hi in ((1, 2), (3.4, 3.6), (5, 6)):
        print(lo, hi, np.median(a["amp"][(r >= lo) & (r < hi)]))
