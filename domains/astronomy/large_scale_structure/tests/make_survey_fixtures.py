"""Rebuild small independent references. Pass the original DESI northern LRG map as argv[1]."""
import hashlib
from pathlib import Path
import sys

from astropy.io import fits
import healpy as hp
import numpy as np
import pyccl as ccl
from scipy.stats import wishart

out = Path(__file__).parent / "fixtures"
# DESI DR1, LSS iron v1.5 hpmaps/LRG_mapprops_healpix_nested_nside256_N.fits
path = Path(sys.argv[1])
with path.open("rb") as f:
    assert hashlib.file_digest(f, "sha256").hexdigest() == "19b9521ba0ca6822be2544455eae8b07f1c4da76543bd9f34ecf844b2604a5d5"
mask = fits.getdata(path)["GALDEPTH_R"] > 0
start = np.flatnonzero(np.diff(np.r_[False, mask, False]))
np.savetxt(out / "desi-north-ranges.txt", start.reshape(-1, 2), fmt="%d")
print(mask.sum(), hp.nside2pixarea(256, degrees=True) * mask.sum(), "deg²")
rng = np.random.default_rng(311728)
phi = rng.uniform(-np.pi, 3 * np.pi, 128)
z = rng.uniform(-1, 1, len(phi))
ids = hp.ang2pix(256, np.arccos(z), phi, nest=True)
np.savetxt(out / "healpy-pixels.txt", np.column_stack([phi, z, ids, mask[ids]]), fmt="%.17g %.17g %d %d")

# Independent CCL geometry, growth, Takahashi Halofit, number counts, shear and IA.
cosmo = ccl.Cosmology(Omega_c=.25, Omega_b=.05, h=.7, sigma8=.8, n_s=.96, m_nu=0,
                      Neff=3.046, T_CMB=2.7255, transfer_function="eisenstein_hu",
                      matter_power_spectrum="halofit")
k = np.geomspace(1e-5, 100, 512)
np.savetxt(out / "ccl-linear.txt", np.column_stack([k, ccl.linear_matter_power(cosmo, k, 1.)]), fmt="%.14e")
with (out / "ccl-nonlinear.txt").open("w") as f:
    for z in [0, .5, 1., 1.5]:
        for wave in [.03, .1, .3, 1., 3., 8.]:
            print(z, wave, ccl.nonlin_matter_power(cosmo, wave, 1 / (1 + z)), file=f)
z = np.linspace(0., 2., 1601)
lens = np.maximum(0., (z - .2) * (.8 - z)) ** 2
source = np.maximum(0., (z - .3) * (1.7 - z)) ** 2
g = ccl.NumberCountsTracer(cosmo, dndz=(z, lens), bias=(z, z * 0 + 1.6),
                           mag_bias=(z, z * 0 + .65), has_rsd=False, n_samples=1024)
e = ccl.WeakLensingTracer(cosmo, dndz=(z, source), ia_bias=(z, 1.2 * ((1 + z) / 1.62) ** .8), n_samples=1024)
w = ccl.WeakLensingTracer(cosmo, dndz=(z, source), n_samples=1024)
ell = np.array([60, 120, 300, 600, 900, 1200])
cl = [ccl.angular_cl(cosmo, a, b, ell) for a, b in ((g,g), (g,e), (e,e), (g,w), (w,w))]
np.savetxt(out / "ccl-joint.txt", np.column_stack([ell] + cl), fmt="%d " + " ".join(["%.14e"] * 5))

# Draw binned gg, gE, EE without revealing the amplitude to the fitting step.
# Wishart skies are ideal Gaussian fields, with 256 independent modes at ell = 300.
base = np.array([[cl[0][2], cl[1][2]], [cl[1][2], cl[2][2]]])
rng = np.random.default_rng(2747295)
amplitudes = rng.uniform(.7, 1.3, 512)
spectra = wishart.rvs(256, base / 256, size=512, random_state=rng) * amplitudes[:, None, None]
np.savetxt(out / "mock-spectra.txt", spectra[:, [0, 0, 1], [0, 1, 1]], fmt="%.14e")
np.savetxt(out / "mock-reveal.txt", amplitudes, fmt="%.14e")
