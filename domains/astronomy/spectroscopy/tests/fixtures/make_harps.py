"""Create the compact HARPS relative-velocity benchmark from the ESO archive.

Run with Python, NumPy, SciPy and Astropy. An optional path names a directory of
already downloaded files with ':' replaced by '_' in their ESO identifiers.
"""
from hashlib import sha256
import io
from pathlib import Path
import sys
import tarfile
from urllib.request import urlopen

from astropy.io import fits
import numpy as np
from scipy.interpolate import CubicSpline
from scipy.optimize import minimize_scalar

# September (template), August and July. Barycentric s1d and associated HARPS
# DRS 3.5 archive for each epoch. These files are from ESO 072.C-0488(E).
products = [
    (("11:03:33.383", "33294041739fac1ad0450647ae9249a16d69466a233355e475eae89dbbf0f1a2"),
     ("11:06:48.363", "2ee38279ed4faed3041b6382cd06d63ce8eb771945bf48ac0370eb6a478cce52")),
    (("11:03:32.817", "d03e10f6e0cbb6f8194467027695f98611c2ba66889dddfb51835511c88df4b6"),
     ("11:05:49.427", "9ef6efeface7ed198003ff45b07241f72c06f9702c6fa42b10b8f1fc27747647")),
    (("11:04:09.487", "db05b2de233436715f7584bd35946b57451fe8af0f9252f2db9e2da4b57a9bd8"),
     ("11:06:25.280", "7f75dbf67ea4e76a7b949a4066fe2ae150865f4e539760fae01e3434ff5e3786")),
]


def read(product):
    stamp, digest = product
    identifier = "ADP.2014-09-16T" + stamp
    if len(sys.argv) > 1:
        raw = (Path(sys.argv[1]) / identifier.replace(":", "_")).read_bytes()
    else:
        with urlopen("https://dataportal.eso.org/dataPortal/file/" + identifier, timeout=180) as remote:
            raw = remote.read()
    if sha256(raw).hexdigest() != digest:
        raise ValueError("Unexpected ESO file digest for " + identifier)
    return io.BytesIO(raw)


def extract(spectrum, archive):
    # Include a twelve-pixel padding on each side of the fitted windows.
    wavelength = np.concatenate([centre + .01 * np.arange(-12, 3012) for centre in [5000, 5100]])
    with fits.open(read(spectrum)) as h:
        if h[0].header["SPECSYS"] != "BARYCENT":
            raise ValueError("Expected barycentric wavelengths")
        row = h[1].data[0]
        i = np.searchsorted(row["WAVE"], wavelength - .00001)
        np.testing.assert_allclose(wavelength, row["WAVE"][i], rtol=0, atol=1e-8)
        flux = np.rint(row["FLUX"][i]).astype(int)
        filename = h[0].header["ORIGFILE"].split("_s1d_A")[0] + "_ccf_K5_A.fits"
    with tarfile.open(fileobj=read(archive)) as t:
        with fits.open(t.extractfile(filename)) as h:
            rv = 1000 * h[0].header["ESO DRS CCF RVC"]
    return rv, flux


def velocity(template, observation):
    """Independent numerical check using SciPy splines and SVD regression."""
    c = 299792458.
    windows = []
    for j, centre in enumerate((500, 510)):
        w = centre + .001 * np.arange(-12, 3012)
        x = c * np.log(w / centre)
        indices = slice(3024 * j, 3024 * (j+1))
        model = CubicSpline(x, template[indices])
        obs = observation[indices]
        t = x[12:-12]
        z = 2 * (t - t[0]) / np.ptp(t) - 1
        # Any nonsingular basis of quadratics gives the same profile.
        windows.append((model, t, obs[12:-12] / np.median(obs), np.vander(z, 3)))

    def chi2(v):
        shift = c * .5 * np.log((c+v) / (c-v))
        value = 0.
        for model, t, y, polynomial in windows:
            a = polynomial * model(t - shift)[:, None]
            value += np.linalg.lstsq(a, y, rcond=None)[1][0]
        return value

    result = minimize_scalar(chi2, bounds=(-1000, 1000), method="bounded")
    if not result.success:
        raise RuntimeError("Failed to fit the reference velocity")
    return result.x


if __name__ == "__main__":
    velocities, columns = zip(*(extract(*pair) for pair in products))
    with Path(__file__).with_name("harps.txt").open("w", encoding="ascii", newline="\n") as f:
        print("# Adapted from ESO HARPS data, programme 072.C-0488(E), (c) ESO CC BY 4.0", file=f)
        print("# https://doi.eso.org/10.18727/archive/33 | https://creativecommons.org/licenses/by/4.0/", file=f)
        print("# Sep/Aug/Jul 2006 CCF RVC, SciPy relative RVs (m/s), two flux windows in ADU. See README.", file=f)
        print(*(format(x, ".9f") for x in velocities), file=f)
        print(*(format(velocity(columns[0], y), ".5f") for y in columns[1:]), file=f)
        np.savetxt(f, np.column_stack(columns), fmt="%d")
