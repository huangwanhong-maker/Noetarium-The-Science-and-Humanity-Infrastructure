"""Optional Kepler-8 quarter 4 comparison against NumPy SVD and MAST SAP_FLUX.

Download the DR25 target pixels and simple-aperture light curve into the
ignored build tree. No input files or derived time series need to be tracked.
"""

import argparse
import hashlib
import io
from pathlib import Path
import subprocess
import sys
from urllib.request import urlopen

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[4]))
from data.formats import fits

NAME = "kplr006922244-2010078095331"
ORIGIN = "https://archive.stsci.edu/missions/kepler/"
TPF = ("target_pixel_files", "_lpd-targ.fits.gz",
       "e69262f385d0bde1641a765fbbce628157a83cb71594b9fd4afbd46ef4c9bfa0")
LC = ("lightcurves", "_llc.fits",
      "3dd9096da2753b01a1bbc2bd97b58da7526f4b98ea06c07b83c67d70abfe0224")
PERIOD = 3.52249905
T0_BJD = 2455003.433596


def get_product(cache, spec):
    family, suffix, digest = spec
    path = cache / (NAME + suffix)
    if path.exists():
        data = path.read_bytes()
    else:
        url = f"{ORIGIN}{family}/0069/006922244/{path.name}"
        with urlopen(url, timeout=90) as src:
            data = src.read()
    if hashlib.sha256(data).hexdigest() != digest:
        raise ValueError(f"unexpected release or checksum for {path}")
    hdus = fits.read(data)
    if not all(hdu.verify()["checksum"] for hdu in hdus):
        raise ValueError("invalid FITS checksum")
    if any(hdus[0].header[k] != v for k, v in {"KEPLERID": 6922244, "QUARTER": 4, "DATA_REL": 25}.items()):
        raise ValueError("unexpected star or data release")
    if hdus[1].header["BJDREFI"] != 2454833 or hdus[1].header["TIMESYS"] != "TDB":
        raise ValueError("unexpected time system")
    if not path.exists():
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
    return hdus


def svd_reference(training, scale, values, errors):
    # Normalize each training image and obtain principal modes by direct SVD.
    fractions = training / training.sum(axis=1)[:, None]
    mean = fractions.mean(axis=0)
    modes = np.linalg.svd((fractions - mean)/scale, full_matrices=False)[2][:5]
    design = np.column_stack([mean, (modes*scale).T])
    a = design[None, :, :]/errors[:, :, None]
    b = values/errors
    u, singular, vh = np.linalg.svd(a, full_matrices=False)
    pinv = (vh.transpose(0, 2, 1)/singular[:, None, :]) @ u.transpose(0, 2, 1)
    coefficients = pinv @ b[:, :, None]
    chi2 = np.sum(((a @ coefficients)[:, :, 0]-b)**2, axis=1)
    return np.column_stack([coefficients[:, 0, 0], np.linalg.norm(pinv[:, 0, :], axis=1), chi2,
                            np.full(len(values), a.shape[1]-a.shape[2])])


def event_depths(epoch, phase, flux, sap):
    # Hold the ephemeris fixed. Report one local median dip per eligible event.
    depths = []
    for k in np.unique(epoch):
        center = (epoch == k) & (np.abs(phase) < .025)
        side = (epoch == k) & (.12 < np.abs(phase)) & (np.abs(phase) < .30)
        if center.sum() >= 2 and side.sum() >= 10:
            depths.append([1-np.median(data[center])/np.median(data[side]) for data in (flux, sap)])
    return np.asarray(depths)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("--cache", required=True, type=Path)
    parser.add_argument("--output", help="optional held-out CSV", type=Path)
    args = parser.parse_args()
    pixels = get_product(args.cache, TPF)
    tpf = fits.named(pixels, "TARGETTABLES")
    curve = fits.named(get_product(args.cache, LC), "LIGHTCURVE")
    np.testing.assert_array_equal(tpf.column("CADENCENO"), curve.column("CADENCENO"))
    mask = (fits.named(pixels, "APERTURE").image() & 1).ravel().astype(bool)
    if len(mask) != 25 or mask.sum() != 24:
        raise ValueError("unexpected pixel support")
    t = tpf.values("TIME")
    sap = curve.values("SAP_FLUX")
    f = tpf.values("FLUX").reshape(len(t), -1)
    err = tpf.values("FLUX_ERR").reshape(len(t), -1)
    keep = ((tpf.values("QUALITY") == 0) & (curve.values("SAP_QUALITY") == 0)
            & np.isfinite(t) & np.isfinite(sap) & np.isfinite(f[:, mask]).all(axis=1)
            & np.isfinite(err[:, mask]).all(axis=1) & (err[:, mask] > 0).all(axis=1))
    t, sap, f, err = t[keep], sap[keep], f[keep], err[keep]
    np.testing.assert_allclose(t, curve.values("TIME")[keep], atol=1e-6, rtol=0.)
    f[:, ~mask] = err[:, ~mask] = 0.
    delta = t - (T0_BJD - 2454833.)
    epoch = np.rint(delta/PERIOD)
    phase = delta - PERIOD*epoch
    train = (tpf.column("CADENCENO")[keep] % 4 == 0) & (np.abs(phase) > .1)
    use = ~train
    scale = np.median(err[train], axis=0)
    stream = io.StringIO()
    print(train.sum(), file=stream)
    np.savetxt(stream, scale[None, :], fmt="%.17g")
    np.savetxt(stream, f[train], fmt="%.17g")
    np.savetxt(stream, np.column_stack([f[use], err[use]**2]), fmt="%.17g")
    proc = subprocess.run([args.executable.resolve(), "--kepler"], text=True, input=stream.getvalue(),
                          check=True, stdout=subprocess.PIPE)
    measured = np.loadtxt(io.StringIO(proc.stdout))
    reference = svd_reference(f[train][:, mask], scale[mask], f[use][:, mask], err[use][:, mask])
    np.testing.assert_allclose(measured, reference, atol=1e-7, rtol=1e-10)
    depths = event_depths(epoch[use], phase[use], measured[:, 0], sap[use])
    print(f"{keep.sum()} usable cadences, {train.sum()} training, {use.sum()} held out")
    print(f"Median held-out reduced chi squared {np.median(measured[:, 2]/measured[:, 3]):.6f}")
    print(f"{len(depths)} events, median central dips (template, SAP) {np.median(depths, axis=0)}")
    print(f"Standard deviations {np.std(depths, axis=0, ddof=1)}")
    if args.output:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        data = np.column_stack([t[use], epoch[use], phase[use], measured, sap[use]])
        np.savetxt(args.output, data, delimiter=",", fmt="%.14g", comments="",
                   header="bkjd,epoch,phase_days,flux,formal_sd,chi_squared,dof,sap_flux")


if __name__ == "__main__":
    main()
