# Systems

Status: **draft**, proposed by [ADR 0224](../../../development/decisions/0224-hardware-and-its-surroundings.md).

Example computers as systems of devices in their thermal zones and environment (`noetarium.hardware/1`; the theory note's §1.8), booked by `computer::hardware`. Each names the profile it opens into devices (`substrate`), so that every experiment declaring that profile may run on it. Each also names presets from [`../devices/`](../devices/), with figures of its own where it needs them.

| System | Opens | What it holds | Its account on its experiment |
|---|---|---|---|
| `photonics.bench` | `photonics.mesh` | the interferometer mesh on a Peltier mount held at 25 °C, a DFB laser with its own cooler, phase heaters, an RF DAC, modulators, receivers, ADCs, cache, links, an FPGA and an 80 PLUS Gold supply | an enclosure, since the mount both heats and cools and so reads the ambient both ways; 3.81 nJ to 23.8 nJ against the profile's 137 pJ to 4.3 nJ |
| `quantum.dilution` | `quantum.superconducting-processor` | the processor behind a pulse tube at 4 K and a dilution unit at 20 mK, a cryogenic amplifier, racks of electronics, a host and the cryostat's making | exact; 57.8 MJ to 1.11 GJ, the pulse tube the largest device; consumables missing |
| `chemical.incubator` | `chemical.bz-reservoir` | the BZ reservoir in an incubator at 37 °C, an LED, a peristaltic pump, a stirrer, a camera, memory and a host | exact; 53.2 J to 859 J against the profile's 0.032 J to 128 J, the incubator's heater the largest device |

Every system is booked with no fault in `api/tests/check_physical_computing.py`, and run on its experiment through the server in the Emerging Computing Workbench's checks.
