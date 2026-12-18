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
run("rhf", h2, "--charge", "+-1", reject=True)
run("rhf", h2, "--charge", 1, reject=True)
run("rhf", h2, "--md", 5, .1, reject=True)
run("rhf", h2, "--modes", reject=True)
with tempfile.TemporaryDirectory() as root:
    frame = Path(root) / "input.xyz"
    frame.write_text("2\ncompressed\nH 0 0 0\nH 0.3 0 0\n")
    close(run("rhf", frame, "--relax")["total_hartree"], -1.117505885, 1e-7)
    frame.write_text("2\nion\nHe 0 0 0\nH 1 0 0\n")
    close(run("rhf", frame, "--charge", "+1")["charge_e"], 1, 0)
    frame.write_text(h2.read_text() * 2)
    run("rhf", frame, reject=True)
print("Energy calculator examples, numeric comparisons and input rejection passed.")
