# Devices

Status: **draft**, proposed by [ADR 0224](../../../development/decisions/0224-hardware-and-its-surroundings.md).

Presets of real devices for `computer::hardware`'s systems, each file a catalogue (`noetarium.devices/1`):

| File | Devices | Kinds |
|---|---|---|
| `electronics.json` | 65 | converters, detectors, transducers, memories, links, controllers, supplies, and generic devices (digital operations at 45 nm after Horowitz, an H100's arithmetic, amplifiers for single-photon detectors) |
| `thermal-and-mechanical.json` | 60 | refrigerators (pulse-tube, Gifford–McMahon and Stirling coolers, dilution units, a laboratory chiller, a laser's cooler), heaters, sources (lasers, LEDs, an RF amplifier, a magnet's supply), drives, pumps, consumables, fabrication, and generic devices (a stirrer, vacuum pumps, a fume hood, a wavemaker) |

A preset is `{id, kind, role?, stage?, always_on?, title, about, parameters}`. Its id is `<kind>.<name>`, and every parameter is an interval with a grade and a source. Of the 249 figures, 164 are of grade B (a datasheet, or a published measurement or model, with its page or section) and 85 of grade C (declared, with the reason). None was measured here. A system names a preset by its id and may override any of its figures; `science.physical_computing.resolve` merges them, each source prefixed with the preset's id.

Every preset is booked by the engine in `api/tests/check_physical_computing.py`.
