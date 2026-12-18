"""Regenerate the independent EPANET 2.2 pressure-driven outage fixture.

Use WNTR 1.5 with its EPANET shared library. Temporary files are removed
after each solve. This script does not read any C++ code or network file.
"""
from itertools import permutations
from pathlib import Path
import tempfile

import wntr


customers = [("A", 3, .012, 700), ("B", 4, .018, 1200), ("C", 2, .008, 400)]
pipes = [
    ("trunk", "R", "A", 720, .18),
    ("east", "A", "B", 450, .14),
    ("north", "A", "C", 520, .14),
    ("tie", "C", "B", 350, .125),
    ("backup", "R", "C", 980, .16),
]


def hydraulic_state(outages):
    net = wntr.network.WaterNetworkModel()
    net.add_reservoir("R", base_head=27)
    for name, elevation, demand, _ in customers:
        net.add_junction(name, base_demand=demand, elevation=elevation)
    for name, a, b, length, diameter in pipes:
        status = "CLOSED" if name in outages else "OPEN"
        net.add_pipe(name, a, b, length=length, diameter=diameter, roughness=125, initial_status=status)

    params = net.options.hydraulic
    params.inpfile_units = "LPS"
    params.demand_model = "PDD"
    params.minimum_pressure = 2
    params.required_pressure = 26
    params.pressure_exponent = .5
    params.accuracy = 1.e-8
    params.trials = 200
    net.options.time.duration = 0
    with tempfile.TemporaryDirectory() as tmp:
        simulation = wntr.sim.EpanetSimulator(net).run_sim(file_prefix=str(Path(tmp) / "check"))
    q = simulation.node["demand"].iloc[0]
    p = simulation.node["pressure"].iloc[0]
    rates = [float(q[j]) for j, *_ in customers]
    pressures = [float(p[j]) for j, *_ in customers]
    return rates, pressures


def metrics(rates):
    unmet = 0.
    equivalent = 0.
    for (_, _, desired, people), delivered in zip(customers, rates):
        unmet += desired - delivered
        equivalent += people * (1 - delivered / desired)
    return unmet, equivalent


print("WNTR", wntr.__version__)
tasks = {"east": 900, "backup": 2100, "tie": 1450}
states = {}
# Only the east + backup outage pair is needed to compare three states.
# Add the north branch as a third repair for sequence comparisons.
tasks = {"east": 900, "backup": 2100, "north": 1450}
for mask in range(1 << len(tasks)):
    failed = frozenset(k for i, k in enumerate(tasks) if mask & (1 << i))
    rates, pressures = hydraulic_state(failed)
    print(sorted(failed), rates, pressures)
    states[failed] = metrics(rates)

for order in permutations(tasks):
    remaining = frozenset(tasks)
    volume = person_seconds = 0.
    for link in order:
        rate, equivalent = states[remaining]
        volume += tasks[link] * rate
        person_seconds += tasks[link] * equivalent
        remaining = remaining - {link}
    print(order, "deficit m3", volume, "equivalent person-h", person_seconds / 3600.)
