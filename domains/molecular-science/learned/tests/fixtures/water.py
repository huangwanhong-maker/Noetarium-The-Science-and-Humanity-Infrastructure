"""Independent electronic-structure labels for the water interpolation test.

Requires pyscf==2.15.1. Run with single BLAS and OpenMP threads.
"""
from math import cos, radians, sin
from pathlib import Path
from random import Random

import pyscf
from pyscf import gto, lib, scf

hartree = 2625.49963948  # kJ/mol
bohr = .0529177210544   # nm


def calculate(a, b, angle):
    t = radians(angle)
    atom = [("O", (0., 0., 0.)), ("H", (a / bohr, 0., 0.)),
            ("H", (b * cos(t) / bohr, b * sin(t) / bohr, 0.))]
    molecule = gto.M(atom=atom, basis="6-31g*", unit="Bohr", verbose=0)
    state = scf.RHF(molecule).run(conv_tol=1e-12, conv_tol_grad=1e-9)
    if not state.converged:
        raise ArithmeticError("RHF failed to converge")
    force = -state.nuc_grad_method().kernel() * hartree / bohr
    return state.e_tot, force[:, :2].flatten()


def frames():
    for group, count, seed in (("train", 64, 36), ("test", 24, 77), ("stretch", 10, 89)):
        rng = Random(seed)
        for i in range(count):
            a = .114 + .002 * i if group == "stretch" else rng.uniform(.088, .104)
            yield group, a, rng.uniform(.088, .104), rng.uniform(93, 117)


if __name__ == "__main__":
    if pyscf.__version__ != "2.15.1":
        raise RuntimeError("Use the pinned PySCF version to regenerate")
    lib.num_threads(1)
    base, _ = calculate(.096, .096, 105)
    with Path(__file__).with_suffix(".txt").open("w", encoding="ascii") as out:
        print("# split OH1_nm OH2_nm angle_deg E_relative_kJ_mol FxO FyO FxH1 FyH1 FxH2 FyH2", file=out)
        for label, a, b, angle in frames():
            energy, forces = calculate(a, b, angle)
            numbers = (a, b, angle, (energy - base) * hartree, *forces)
            print(label, *(format(x, ".15g") for x in numbers), file=out)
