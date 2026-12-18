"""Extract independent RECFAST spin temperatures with CAMB 2.0.5 (GNU/Linux x86_64).

The tested wheel exposes the Fortran TRecfast%T_s method, which has no
public Python wrapper in this version. This script is only for regeneration.
"""
import ctypes as ct
from pathlib import Path
import platform

import camb
import numpy as np


def main():
    if camb.__version__ != "2.0.5" or platform.system() != "Linux" or platform.machine() != "x86_64":
        raise RuntimeError("This fixture generator targets the CAMB 2.0.5 Linux x86_64 wheel")
    parameters = camb.CAMBparams()
    parameters.set_cosmology(H0=67.36, ombh2=.02237, omch2=.12, mnu=.06,
                             YHe=.2454, nnu=3.046, TCMB=2.7255, tau=.0544)
    parameters.Reion.Reionization = False
    parameters.Do21cm = True
    results = camb.get_background(parameters)
    recombination = results.Params.Recomb
    if type(recombination).__name__ != "Recfast":
        raise RuntimeError("The CAMB recombination model must be Recfast")
    library = ct.CDLL(str(Path(camb.__file__).parent / "camblib.so"))
    methods = {}
    for name in ("ts", "tm", "xe"):
        f = getattr(library, "__recombination_MOD_trecfast_" + name)
        f.argtypes = [ct.POINTER(type(recombination.fortran_self)), ct.POINTER(ct.c_double)]
        f.restype = ct.c_double
        methods[name] = f

    rows = []
    for z in (25, 30, 35, 40, 45, 50, 60, 70, 75, 80, 85, 90, 95, 100, 115, 130, 150, 175, 200, 250, 300):
        def get(name):
            return methods[name](ct.byref(recombination.fortran_self), ct.byref(ct.c_double(1/(1+z))))
        # Convert the CAMB spin temperature to a brightness with its
        # high-temperature hyperfine opacity and an expanding uniform IGM.
        temp, xe, spin = get("tm"), get("xe"), get("ts")
        hubble = results.hubble_parameter(z)*1000/3.0856775814913673e22
        h100 = 100000/3.0856775814913673e22
        density = 3*h100**2/(8*np.pi*6.67430e-11) * .02237*(1-.2454)/1.673575e-27
        nu = 1420.40575e6
        line = 3*(299792458/nu)**3 * 2.869e-15 * 6.62607015e-34*nu / (32*np.pi*1.380649e-23)
        tau = line * density * (1+z)**3 * (1-xe) / (spin*hubble)
        brightness = 1000 * (spin/(1+z)-2.7255) * (-np.expm1(-tau))
        rows.append([z, temp, xe, spin, brightness])
    np.savetxt(Path(__file__).parent / "fixtures" / "camb-spin.txt", rows, fmt="%.14g")


if __name__ == "__main__":
    main()
