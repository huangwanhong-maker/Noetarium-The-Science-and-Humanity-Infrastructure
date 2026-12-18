"""Check a small Envisat network and six matched GNSS/Sentinel-1 tables.

No executable code is fetched. Requires NumPy and h5py. Data credits,
coordinate conventions, assumptions and interpretation are in ../README.md.
"""

import argparse
import hashlib
import io
from pathlib import Path
import subprocess

import h5py
import numpy as np

ETNA = ("https://raw.githubusercontent.com/ManonDls/KFTS-InSAR/"
        "e18fa84cd16992db5e157d4312cca3295223f1f5/testdata/Etna_sample.h5")
ETNA_SHA = "ffa854067fdaf17b1a583592c0b17999f99b668e798af862b99d47d210b98eea"
ICELAND = "https://zenodo.org/records/7434807/files/InSAR_vs_GPS_vels_T{}_zenodo.txt"
TRACKS = {
    9: "3d9118b84de437576a69c7423f9606d4d0aef2b59cdd29cc5f8e6059f6b9399d",
    16: "3a38dc543f1c5ba205a1e3c2b8cab44c608fab496af161084ff69520ebcf581a",
    111: "54f61a52ba8226ec1e8886689493d4720245136ab272911a5bb239399056912f",
    118: "b14caaaf3a4c57d02a9eac41911e3fed16ee4bc55d1cc259b9b7ee82ae2d764b",
    147: "8fd07c5684873c7d897066599f9af836d1671d83ca3a36d478ce7e0a8bc67db9",
    155: "2226e4454f86d39919379ce37f5af47dfb5ec535efb4636201e1282a9876787d",
}


def checked(args, url, digest):
    path = args.cache / url.rsplit("/", 1)[1]
    if path.is_file():
        payload = path.read_bytes()
    elif args.fetch:
        payload = subprocess.check_output([
            "curl", "--fail", "--location", "--silent", "--show-error",
            "--max-filesize", "1000000", "--max-time", "60", "--retry", "2",
            "--proto", "=https", url,
        ])
    else:
        raise FileNotFoundError(f"{path} absent, pass --fetch to download")
    if hashlib.sha256(payload).hexdigest() != digest:
        raise ValueError(f"digest mismatch for {path}")
    if not path.exists():
        args.cache.mkdir(parents=True, exist_ok=True)
        path.write_bytes(payload)
    return io.BytesIO(payload)


def run(binary, records):
    text = "".join(" ".join(map(str, row)) + "\n" for row in records)
    result = subprocess.run([str(binary.resolve())], input=text, text=True,
                            stdout=subprocess.PIPE, check=True)
    summary, epochs, cov = {}, [], []
    for line in result.stdout.splitlines():
        name, *data = line.split()
        if name == "epoch":
            epochs.append(list(map(float, data)))
        elif name == "covariance":
            cov.append(list(map(float, data)))
        else:
            summary[name] = float(data[0])
    return summary, np.array(epochs), np.array(cov)


def compare(result, **reference):
    for key, value in reference.items():
        np.testing.assert_allclose(result[key], value, rtol=1e-8, atol=1e-9, err_msg=key)


def network(binary, j, obs, t, reference):
    n, m = len(t), len(obs)
    src, dst = j.argmin(axis=1), j.argmax(axis=1)
    records = [("etna", m, n), t, *zip(src, dst, obs, *reference.T)]
    result, epochs, cov = run(binary, records)

    # Independent oracle: transitive closure for components, Moore-Penrose
    # inverse in a zero-sum gauge, then transform to relative coordinates.
    reachable = np.abs(j).T @ np.abs(j) > 0
    supported = np.diag(reachable).copy()
    np.fill_diagonal(reachable, True)
    for k in range(n):
        reachable |= reachable[:, k, None] & reachable[k, :]
    anchor = reachable.argmax(axis=1)
    datum = np.eye(n) - np.eye(n)[anchor]
    g = np.linalg.pinv(j, rcond=1e-12)
    relative = datum @ g
    # Independent 1 mm pair errors and additive 2 mm epoch errors.
    # The latter lie in the column space of J, leaving the unregularized
    # estimate unchanged and adding 4 * datum @ datum.T to its covariance.
    reference_cov = relative @ relative.T + 4 * datum @ datum.T
    np.testing.assert_array_equal(epochs[:, 0], anchor)
    np.testing.assert_array_equal(epochs[:, 1], supported)
    np.testing.assert_allclose(epochs[:, 2], relative @ obs, atol=1e-9, rtol=1e-9)
    np.testing.assert_allclose(cov, reference_cov, atol=1e-9, rtol=1e-9)
    p = np.eye(m) - j @ g
    e = p @ obs
    valid = np.diag(p) > 1e-10
    score = np.max(abs(e[valid]) / np.sqrt(np.diag(p)[valid]))

    # Evaluate all zero and single-cycle errors simultaneously by applying
    # the residual projector to each perturbed data vector.
    perturb = 28 * np.eye(m)
    shifts = np.column_stack((np.zeros(m), perturb, -perturb))

    def search(y):
        chi = np.sum((p @ (y[:, None] - shifts))**2, axis=0)
        return chi, np.flatnonzero(chi <= chi.min() + 1e-10 * (1 + chi.min()))

    chi, ties = search(obs)
    _, injected = search(obs + perturb[0])
    components = len(np.unique(anchor))
    compare(result, components=components, loops=m - n + components, closure_chi=e @ e,
            change=(relative @ obs)[-1], change_sd=np.sqrt(reference_cov[-1, -1]),
            bridges=sum(~valid), max_z=score, profile_min=chi.min(),
            profile_count=len(chi), profile_ties=len(ties),
            injected_recovered=int(injected.tolist() == [1]))

    # Fit the temporal model directly to *pair differences*. In contrast,
    # C++ propagates the full estimated displacement covariance to stage two.
    a = j @ np.column_stack((t, np.sin(2*np.pi*t), np.cos(2*np.pi*t)))
    for noise in (0, 4):
        errors = np.eye(m) + noise * j @ j.T
        precision_a = np.linalg.solve(errors, a)
        model_cov = np.linalg.inv(a.T @ precision_a)
        b = model_cov @ precision_a.T @ obs
        if noise == 0:
            compare(result, trend_independent=b[0], trend_independent_sd=np.sqrt(model_cov[0, 0]))
        else:
            other = model_cov @ precision_a.T @ (obs - reference.mean(axis=1))
            compare(result, alternate_trend=other[0])
            r = obs - a @ b
            total = r @ np.linalg.solve(errors, r)
            compare(result, trend=b[0], trend_sd=np.sqrt(model_cov[0, 0]),
                    trend_chi=total - e @ e)
    return result


def etna(args):
    with h5py.File(checked(args, ETNA, ETNA_SHA), "r") as archive:
        j = archive["Jmat"][:]
        data = archive["igram"][:].astype(float)
        time = archive["tims"][:]
        dates = archive["dates"][:]
    if j.shape != (214, 61) or data.shape != (214, 20, 20):
        raise ValueError("unknown interferogram layout")
    expected = np.eye(61)[j.argmax(1)] - np.eye(61)[j.argmin(1)]
    np.testing.assert_array_equal(j, expected)
    np.testing.assert_allclose(time, (dates - dates[0])/365.25, atol=1e-9)
    reference = data[:, 17:19, 13:15].reshape(-1, 4)
    if not np.isfinite(reference).all():
        raise ValueError("missing spatial tie point")
    for y, x in ((0, 0), (3, 8), (10, 10), (15, 10)):
        pixel = data[:, y, x]
        valid = np.isfinite(pixel)
        r = network(args.binary, j[valid], pixel[valid], time, reference[valid])
        print(f"Etna y={y} x={x} pairs={sum(valid)} components={r['components']:.0f}"
              f" loops={r['loops']:.0f} chi2={r['closure_chi']:.3f}"
              f" max_abs_z={r['max_z']:.3f} bridges={r['bridges']:.0f}"
              f" ties={r['profile_ties']:.0f} injected_recovered={r['injected_recovered']:.0f}"
              f" trend={r['trend']:.4f} sd={r['trend_sd']:.4f}"
              f" alternate={r['alternate_trend']:.4f}"
              f" independent={r['trend_independent']:.4f} sd={r['trend_independent_sd']:.4f}")


def iceland(args):
    # The track files have no column headings. Use unsigned agreement
    # diagnostics only. Group repeated station labels before differencing.
    for track, digest in TRACKS.items():
        raw = np.loadtxt(checked(args, ICELAND.format(track), digest), dtype=str)
        values = raw[:, 1:].astype(float)
        _, station = np.unique(raw[:, 0], return_inverse=True)
        cells = np.floor(values[:, :2]).astype(int)
        _, block = np.unique(cells, axis=0, return_inverse=True)
        pairs = zip(station, block, values[:, -1], values[:, -2])
        result, _, _ = run(args.binary, [("iceland", len(raw)), *pairs])

        delta = values[:, -1] - values[:, -2]
        d = np.array([delta[station == i].mean() for i in np.unique(station)])
        groups = np.array([block[station == i][0] for i in np.unique(station)])

        def pair_rms(x):
            diff = x[:, None] - x[None, :]
            return np.sqrt(np.mean(diff[np.triu_indices(len(x), k=1)]**2))

        deletion = [pair_rms(d[groups != i]) for i in np.unique(groups)]
        compare(result, sites=len(d), blocks=len(deletion), rms=np.sqrt(np.mean(d**2)),
                centered=np.std(d), pair_rms=pair_rms(d), delete_min=min(deletion), delete_max=max(deletion))
        print(f"Iceland track {track} records={len(delta)} sites={len(d)} blocks={len(deletion)}"
              f" raw_sd={np.std(delta):.4f} site_sd={result['centered']:.4f}"
              f" pair_rms={result['pair_rms']:.4f}"
              f" delete=[{result['delete_min']:.4f},{result['delete_max']:.4f}]")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path)
    parser.add_argument("cache", type=Path)
    parser.add_argument("--fetch", action="store_true")
    parser.add_argument("--case", choices=("etna", "iceland", "both"), default="both")
    args = parser.parse_args()
    if args.case != "iceland":
        etna(args)
    if args.case != "etna":
        iceland(args)


if __name__ == "__main__":
    main()
