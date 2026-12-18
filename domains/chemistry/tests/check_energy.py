"""Run with python domains/chemistry/tests/check_energy.py BUILD/chemistry_energy."""
from pathlib import Path
import json
import math
import subprocess
import sys
import tempfile

program = Path(sys.argv[1]).resolve()
examples = Path(__file__).resolve().parents[1] / "examples"


def run(method, xyz, *args, reject=False):
    p = subprocess.run([program, method, xyz, *map(str, args)], capture_output=True, text=True)
    if reject:
        if not (p.returncode == 1 and p.stderr and not p.stdout):
            raise AssertionError(p)
        return
    if p.returncode:
        raise AssertionError(p.stderr)
    return json.loads(p.stdout)


def close(a, b, tol):
    if not math.isclose(a, b, abs_tol=tol, rel_tol=0):
        raise AssertionError((a, b, tol))


h2 = examples / "h2.xyz"
water = examples / "water.xyz"
close(run("rhf", h2)["total_hartree"], -1.11671432506257, 1e-10)
close(run("mp2", h2)["total_hartree"], -1.12987219511521, 1e-10)
ci = run("ci", h2, "--forces")
close(ci["total_hartree"], -1.13727594361707, 1e-10)
close(sum(v[0] for v in ci["forces_kj_mol_nm"]), 0, 1e-5)
if not -1.2 < run("lda", h2)["total_hartree"] < -1.0:
    raise AssertionError("LDA energy outside expected range")
gas = run("rhf", h2, "--relax", "--thermo", 298.15, 2, "--md", 5, .00005, 300, 42)
close(gas["wavenumbers_cm_inverse"][0], 5481, 3)
close(gas["nve"]["duration_ps"], .00025, 1e-14)
close(gas["ideal_gas"]["pressure_pa"], 100000, 1e-9)
water_run = run("tip3p", water, "--relax", "--thermo", 298.15, 2, "--md", 200, .0001, 300, 7)
close(water_run["potential_kj_mol"], 0, 1e-7)
close(water_run["ideal_gas"]["entropy_j_mol_k"], 188.62, .05)
if not water_run["nve"]["max_abs_energy_change_kj_mol"] < .1:
    raise AssertionError("water energy drift")
run("ci", water, reject=True)
run("tip3p", h2, reject=True)
run("tip3p", water, "--md", 1, "1e50", 0, 42, reject=True)
run("rhf", h2, "--charge", "+-1", reject=True)
run("rhf", h2, "--charge", 1, reject=True)
run("rhf", h2, "--md", 5, .1, reject=True)
run("rhf", h2, "--modes", reject=True)
oh = examples / "oh.xyz"
doublet = run("uhf", oh, "--spin", "+1", "--forces")
close(doublet["total_hartree"], -74.36303872142746, 2e-10)
close(doublet["uhf"]["spin_squared"], 0.7533385737669533, 2e-8)
close(sum(doublet["uhf"]["mulliken_spin"]), 1, 1e-10)
close(doublet["forces_kj_mol_nm"][0][2], -0.0504566769286714 * 2625.49963948 / .0529177210544, 1e-4)
def relaxed_entropy(weight):
    gas = run("uhf", oh, "--spin", 1, "--relax", "--thermo", 300, 1, "--degeneracy", weight)["ideal_gas"]
    close(gas["electronic_degeneracy"], weight, 0)
    return gas["entropy_j_mol_k"]


close(relaxed_entropy(2) - relaxed_entropy(1), 8.314462618 * math.log(2), 1e-7)
minus = run("ump2", oh, "--spin", -1)
close(minus["correlation_hartree"], -0.0159380656364312, 1e-9)
close(minus["total_hartree"], -74.3789767870639, 1e-9)
close(minus["uhf"]["alpha_electrons"], 4, 0)
close(minus["uhf"]["beta_electrons"], 5, 0)
close(run("ump2", h2, "--spin", 0)["total_hartree"], -1.12987219511521, 1e-10)
ion = run("uhf", h2, "--charge", "+1", "--spin", 1, "--md", 4, .00001, 0, 3)
close(ion["uhf"]["spin_squared"], .75, 1e-12)
close(ion["nve"]["steps"], 4, 0)
for args in ((), ("--spin", 0), ("--spin", -11), ("--spin", 1, "--mix", .2),
             ("--spin", 1, "--thermo", 300, 1), ("--spin", 1, "--degeneracy", 0)):
    run("uhf", oh, *args, reject=True)
run("rhf", h2, "--spin", 0, reject=True)
run("tip3p", water, "--mix", .3, reject=True)
run("rhf", h2, "--degeneracy", 2, reject=True)
with tempfile.TemporaryDirectory() as root:
    frame = Path(root) / "input.xyz"
    frame.write_text("2\ncompressed\nH 0 0 0\nH 0.3 0 0\n")
    close(run("rhf", frame, "--relax")["total_hartree"], -1.117505885, 1e-7)
    frame.write_text("2\nion\nHe 0 0 0\nH 1 0 0\n")
    close(run("rhf", frame, "--charge", "+1")["charge_e"], 1, 0)
    frame.write_text("2\nstretched\nH 0 0 0\nH 1.587531631632 0 0\n")
    mixed = run("uhf", frame, "--spin", 0, "--mix", math.pi / 4)
    close(mixed["total_hartree"], -0.9510179480528729, 1e-10)
    close(mixed["uhf"]["spin_contamination"], .77424032907143, 1e-8)
    frame.write_text(h2.read_text() * 2)
    run("rhf", frame, reject=True)
print("Energy calculator examples, numeric comparisons and input rejection passed.")
