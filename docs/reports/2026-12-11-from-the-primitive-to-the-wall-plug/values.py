"""Writes numbers.tex and the tables under tables/: every number of the note that reports a result, read from the results
kept in the study's record (research/experiments/2026-12-11-from-the-primitive-to-the-wall-plug/results, written by its
run.py from the physical-computing engines). The note sets numbers with \\val{key}; a missing key stops the build. What the
text says in words about the results is held to them by the assertions below, so that a rerun that changed a finding stops
here rather than in a reader's hands.

    python3 values.py
"""
from __future__ import annotations

import json
import math
import statistics
from collections import Counter, defaultdict
from datetime import datetime
from pathlib import Path

HERE = Path(__file__).resolve().parent
RESULTS = HERE.parents[2] / "research" / "experiments" / "2026-12-11-from-the-primitive-to-the-wall-plug" / "results"
TABLES = HERE / "tables"
V: dict[str, str] = {}

STAGES = ["encoding", "core", "readout", "memory_io", "drive", "control", "cooling", "consumables", "idle", "verification",
          "embodied"]
STAGE_WORDS = {"encoding": "encoding", "core": "core", "readout": "readout", "memory_io": "memory and I/O", "drive": "drive",
               "control": "control", "cooling": "cooling", "consumables": "consumables", "idle": "idle",
               "verification": "verification", "embodied": "embodied"}
FAMILY_WORDS = {"fluids": "fluids", "chemical": "chemical", "molecular": "molecular", "thermal": "thermal",
                "mechanical": "mechanical", "soft_matter": "soft matter", "photonics": "photonics", "spintronics": "spintronics",
                "memristive": "memristive", "probabilistic": "probabilistic", "analogue": "analogue electronics",
                "quantum": "quantum", "living": "living", "learning": "learning networks", "geophysical": "geophysical",
                "plasma": "plasma", "infrastructure": "infrastructure", "language": "language (provisional)"}


def load(name: str):
    return json.loads((RESULTS / name).read_text(encoding="utf-8"))


def put(key: str, value) -> None:
    assert key not in V, key
    if isinstance(value, int) and not isinstance(value, bool):
        value = f"{value:,}"
    V[key] = str(value)


def num(x: float, d: int = 3) -> str:
    """A number to d significant figures, in text: 0.000824 → 8.24 × 10⁻⁴ (in math), 74.3 → 74.3."""
    if x == 0:
        return "0"
    a = abs(x)
    s = f"{x:.{d}g}"
    if 1e-3 <= a < 1e4 and "e" not in s:
        return s.replace("-", "\\textminus ")
    e = int(math.floor(math.log10(a)))
    m = x / 10 ** e
    ms = f"{m:.{d}g}"
    if ms in ("10", "-10"):
        e += 1
        ms = ms.replace("10", "1")
    if ms in ("1", "-1"):
        return f"$10^{{{e}}}$" if ms == "1" else f"$-10^{{{e}}}$"
    return f"${ms}\\times10^{{{e}}}$"


PREFIXES = [(1e9, "G"), (1e6, "M"), (1e3, "k"), (1, ""), (1e-3, "m"), (1e-6, "\\textmu "), (1e-9, "n"), (1e-12, "p"),
            (1e-15, "f"), (1e-18, "a")]


def joules(x: float, d: int = 3, unit: str = "J") -> str:
    if x == 0:
        return f"0~{unit}"
    for f, p in PREFIXES:
        if abs(x) >= f * 0.9995:
            return f"{x / f:.{d}g}~{p}{unit}"
    return f"{num(x, d)}~{unit}"


def jint(lo: float, hi: float, d: int = 3) -> str:
    return f"{joules(lo, d)} to {joules(hi, d)}"


def pct(x: float, d: int = 1) -> str:
    return f"{100 * x:.{d}f}\\%"


def tex(s: str) -> str:
    """Plain text from the engines made safe for LaTeX, with the few Unicode subscripts and symbols set as mathematics."""
    s = str(s or "")
    special = {"\\": "\\textbackslash{}", "&": "\\&", "%": "\\%", "#": "\\#", "_": "\\_", "$": "\\$",
               "^": "\\textasciicircum{}", "~": "\\textasciitilde{}", "{": "\\{", "}": "\\}"}
    s = "".join(special.get(ch, ch) for ch in s)
    rep = [("₀", "$_0$"), ("₁", "$_1$"), ("₂", "$_2$"), ("₃", "$_3$"), ("₄", "$_4$"), ("₊", "$_+$"), ("₋", "$_-$"),
           ("⁻¹", "$^{-1}$"), ("⁺", "$^{+}$"), ("²", "$^2$"), ("³", "$^3$"), ("⁴", "$^4$"), ("θ", "$\\theta$"), ("Θ", "$\\Theta$"),
           ("≥", "$\\geq$"), ("≤", "$\\leq$"), ("–", "--"), ("—", "---"), ("×", "$\\times$"), ("μ", "\\textmu{}"),
           ("ρ", "$\\rho$"), ("γ", "$\\gamma$"), ("λ", "$\\lambda$"), ("δ", "$\\delta$"), ("Δ", "$\\Delta$"),
           ("τ", "$\\tau$"), ("σ", "$\\sigma$"), ("η", "$\\eta$"), ("φ", "$\\varphi$"), ("ν", "$\\nu$"), ("Ω", "$\\Omega$"),
           ("−", "\\textminus{}"), ("→", "$\\to$"), ("⟨", "$\\langle$"), ("⟩", "$\\rangle$"), ("√", "$\\surd$"),
           ("π", "$\\pi$"), ("α", "$\\alpha$"), ("β", "$\\beta$"), ("κ", "$\\kappa$"), ("ε", "$\\varepsilon$"),
           ("·", "$\\cdot$"), ("°", "\\textdegree{}"), ("…", "\\dots{}"), ("’", "'"), ("“", "``"), ("”", "''")]
    for a, b in rep:
        s = s.replace(a, b)
    return s


def mid(iv) -> float:
    return (iv[0] + iv[1]) / 2


def write_table(name: str, body: str) -> None:
    TABLES.mkdir(exist_ok=True)
    (TABLES / name).write_text(body, encoding="utf-8")


A = load("accounts.json")
S = load("systems.json")
M = load("meta.json")
by_id = {r["experiment"]: r for r in A}

# ---------------------------------------------------------------------------------------------------------------- the study
put("ran", datetime.fromisoformat(M["ran"]).strftime("%-d %B %Y"))
put("study-seconds", f"{M['seconds']:.0f}")
put("commit", M["commit"][:10])
put("n-presets", M["devices"])
put("n-kinds", len(M["kinds"]))
put("n-profiles", M["profiles"])
put("n-systems", len(M["systems"]))
assert len(M["kinds"]) == 18 and M["devices"] == 125 and len(M["systems"]) == 3
put("device-grades-b", M["device_grades"].get("B", 0))
put("device-grades-c", M["device_grades"].get("C", 0))
put("device-grades-total", sum(M["device_grades"].values()))
put("n-keys", len(M["keys"]))
rows = []
for k in M["kind_models"]:
    own = [i["key"] for i in k["inputs"] if not i.get("common")]
    sign = lambda i: "$+$" if i["direction"] > 0 else "$-$"
    ins = ", ".join(f"\\code{{{tex(i['key'])}}}\\,{sign(i)}" for i in k["inputs"] if not i.get("common")) or "--"
    rows.append(f"\\code{{{tex(k['kind'])}}} & {STAGE_WORDS.get(k['stage'], tex(k['stage']))} & {tex(k['about'])} & {ins} \\\\")
write_table("kinds.tex", "\n".join(rows) + "\n")
rows = []
for k in M["keys"]:
    d = "$+$" if k["direction"] > 0 else "$-$"
    rows.append(f"\\code{{{tex(k['key'])}}} & {STAGE_WORDS.get(k['stage'], tex(k['stage']))} & {tex(k['unit'])} & {d} \\\\")
write_table("keys.tex", "\n".join(rows) + "\n")

families = sorted({r["family"] for r in A})
put("n-experiments", len(A))
put("n-families", len(families))
put("slowest", f"{max(r['seconds'] for r in A):.1f}")
costed = [r for r in A if r["account"].get("total") and r["account"]["total"][1] > 0]
uncosted = [r for r in A if r not in costed]
put("n-costed", len(costed))
put("n-uncosted", len(uncosted))
lang_uncosted = [r for r in uncosted if r["family"] == "language"]
put("n-uncosted-language", len(lang_uncosted))
put("n-uncosted-other", len(uncosted) - len(lang_uncosted))
put("n-with-missing", sum(1 for r in costed if r["account"].get("missing")))
nfaults = sum(1 for r in A if r["account"].get("faults"))
put("n-faults", nfaults)
assert len(A) == 134 and len(families) == 18 and nfaults == 0

# ------------------------------------------------------------------------------------------------------------------- claims
claims = [(r["family"], c) for r in A for c in r["claims"]]
cv = Counter(c["verdict"] for _, c in claims)
put("claims-total", len(claims))
for k in ("holds", "fails", "undecided"):
    put(f"claims-{k}", cv[k])
assert cv["holds"] > cv["fails"] > cv["undecided"]
fam_claims: dict[str, Counter] = defaultdict(Counter)
fam_exps: Counter = Counter()
for r in A:
    fam_exps[r["family"]] += 1
    for c in r["claims"]:
        fam_claims[r["family"]][c["verdict"]] += 1
rows = []
for f in sorted(fam_exps, key=lambda f: (-fam_exps[f], f)):
    c = fam_claims[f]
    rows.append(f"{FAMILY_WORDS[f]} & {fam_exps[f]} & {sum(c.values())} & {c['holds']} & {c['fails']} & {c['undecided'] or '--'} \\\\")
rows.append("\\midrule")
rows.append(f"all & {len(A)} & {len(claims)} & {cv['holds']} & {cv['fails']} & {cv['undecided']} \\\\")
write_table("claims.tex", "\n".join(rows) + "\n")
put("claims-language-fails", fam_claims["language"]["fails"])
put("claims-language-holds", fam_claims["language"]["holds"])
put("claims-chemical-holds", fam_claims["chemical"]["holds"])
put("claims-chemical-total", sum(fam_claims["chemical"].values()))
assert fam_claims["language"]["fails"] > fam_claims["language"]["holds"]
assert fam_claims["molecular"]["fails"] == 0 and fam_claims["learning"]["fails"] == 0

# ------------------------------------------------------------------------------------------------- the primitive's share
with_core = [r for r in costed if r["account"].get("core") and r["account"]["core"][1] > 0]
core_missing = [r for r in costed if "core" in (r["account"].get("missing") or [])]
put("n-core-booked", len(with_core))
put("n-core-missing", len(core_missing))
shares = [mid(r["account"]["core_share"]) for r in with_core]
med = statistics.median(shares)
put("core-share-median", num(med, 2))
b1 = sum(1 for s in shares if s < 0.01)
b01 = sum(1 for s in shares if s < 0.001)
above = sum(1 for s in shares if s > 0.5)
put("core-below-1pc", b1)
put("core-below-01pc", b01)
put("core-above-half", above)
assert med < 0.01 and b1 > len(with_core) / 2 and above < 10
core_missing_chem = sum(1 for r in core_missing if r["family"] in ("chemical", "molecular"))
put("core-missing-chem", core_missing_chem)
assert core_missing_chem > len(core_missing) / 2
put("core-share-min", num(min(shares), 2))
above_half = sorted((r for r in with_core if mid(r["account"]["core_share"]) > 0.5), key=lambda r: r["experiment"])
put("core-above-half-list", ", ".join(f"\\code{{{tex(r['experiment'])}}}" for r in above_half))
# the high end of the share's enclosure bounds the share at the substrate's dearest corner (Corollary cor:primitive-bound)
core_hi = [r["account"]["core_share"][1] for r in with_core]
put("core-hi-below-1pc", sum(1 for s_ in core_hi if s_ < 0.01))
put("core-hi-below-01pc", sum(1 for s_ in core_hi if s_ < 0.001))
assert sum(1 for s_ in core_hi if s_ < 0.01) <= b1

# ------------------------------------------------------------------------------------------------------ the largest stage
dom = Counter(r["account"]["dominant"] for r in costed if r["account"].get("dominant"))
for s in STAGES:
    put(f"dom-{s.replace('_', '-')}", dom.get(s, 0))
order = [s for s, _ in dom.most_common()]
assert order[0] == "idle" and order[1] == "control" and dom["core"] < dom["idle"] / 4
miss = Counter(s for r in costed for s in (r["account"].get("missing") or []))
for s in STAGES:
    put(f"miss-{s.replace('_', '-')}", miss.get(s, 0))
assert miss.most_common(1)[0][0] == "embodied"
rows = []
for s in STAGES:
    rows.append(f"{STAGE_WORDS[s]} & {dom.get(s, 0) or '--'} & {miss.get(s, 0) or '--'} \\\\")
write_table("stages.tex", "\n".join(rows) + "\n")

# ---------------------------------------------------------------------------------------------------------------- verdicts
def verdict(c, key):
    v = (c or {}).get(key)
    return v if v in ("superior", "inferior", "undecided") else "none"


vc = Counter(verdict(r["comparison"], "core_verdict") for r in costed)
vp = Counter(verdict(r["comparison"], "verdict") for r in costed)
for k in ("superior", "inferior", "undecided", "none"):
    put(f"vc-{k}", vc[k])
    put(f"vp-{k}", vp[k])
trans = Counter((verdict(r["comparison"], "core_verdict"), verdict(r["comparison"], "verdict")) for r in costed)
for (a, b), n in trans.items():
    put(f"t-{a}-{b}", n)
for a in ("superior", "inferior", "undecided", "none"):
    for b in ("superior", "inferior", "undecided", "none"):
        if f"t-{a}-{b}" not in V:
            put(f"t-{a}-{b}", 0)
assert trans[("superior", "superior")] + trans[("superior", "undecided")] + trans[("superior", "inferior")] == vc["superior"]
assert vp["inferior"] > vc["inferior"] and vp["superior"] < vc["superior"]
sup = [r for r in costed if verdict(r["comparison"], "verdict") == "superior"]
complete_sup = [r for r in sup if r["comparison"]["standing"] == "complete"]
assert [r["experiment"] for r in complete_sup] == ["photonics.mesh"]
put("sup-declared", len(sup) - len(complete_sup))
emb = sum(1 for r in sup if "embodied" in (r["comparison"].get("substrate_missing") or []))
put("sup-missing-embodied", emb)
assert emb > (len(sup) - 1) / 2
inferior = [r for r in costed if verdict(r["comparison"], "verdict") == "inferior"]
assert all(r["comparison"]["standing"] == "complete" for r in inferior)
stand = Counter(r["comparison"]["standing"] for r in costed if verdict(r["comparison"], "verdict") != "none")
put("standing-complete", stand["complete"])
put("standing-declared", stand["on what is declared"])
mesh = by_id["photonics.mesh"]["comparison"]
put("mesh-ratio", f"{num(mesh['ratio'][0], 2)} to {num(mesh['ratio'][1], 2)}")
put("mesh-core-ratio", f"{num(mesh['core_ratio'][0], 2)} to {num(mesh['core_ratio'][1], 2)}")
rows = []
for r in sorted(sup, key=lambda r: r["experiment"]):
    c = r["comparison"]
    cr = c.get("core_ratio")
    crs = f"{num(cr[0], 2)}--{num(cr[1], 2)}" if cr and cr[1] > 0 else "--"
    missing = ", ".join(STAGE_WORDS[s] for s in c.get("substrate_missing") or []) or "none"
    rows.append(f"\\code{{{tex(r['experiment'])}}} & {num(c['ratio'][0], 2)}--{num(c['ratio'][1], 2)} & {crs} & {missing} \\\\")
write_table("superior.tex", "\n".join(rows) + "\n")

# --------------------------------------------------------------------------------------------------- what decides: tornado
top1 = Counter(r["account"]["tornado"][0]["key"] for r in costed if r["account"].get("tornado"))
top1g = Counter(r["account"]["tornado"][0]["grade"] for r in costed if r["account"].get("tornado"))
top3 = Counter(t["key"] for r in costed for t in (r["account"].get("tornado") or [])[:3])
n_tornado = sum(top1.values())
put("n-tornado", n_tornado)
put("top1-grade-c", top1g["C"])
assert top1g["C"] == n_tornado
KEYW = {"control_power": "the controller's power", "idle_power": "the standby power", "utilisation": "the utilisation",
        "consumable_energy": "the consumables' energy", "memory_energy_per_bit": "memory's energy a bit",
        "core_efficiency": "the source's efficiency", "fabrication_energy": "the energy of making the device",
        "core_power": "the core's power", "adc_fom": "the ADC's figure of merit", "pue": "the facility's PUE",
        "dac_fom": "the DAC's figure of merit", "drive_power": "the drive's power", "lifetime": "the lifetime",
        "detector_energy": "the detector's energy", "reuse_runs": "the runs a consumable serves",
        "core_energy_per_operation": "the core's energy an operation", "heat_leak": "the heat leak"}
rows = []
for k, n in top1.most_common(10):
    rows.append(f"{KEYW.get(k, tex(k))} & \\code{{{tex(k)}}} & {n} & {top3.get(k, 0)} \\\\")
write_table("tornado.tex", "\n".join(rows) + "\n")
for k in ("control_power", "idle_power", "utilisation", "consumable_energy", "pue"):
    put(f"top1-{k.replace('_', '-')}", top1.get(k, 0))
    put(f"top3-{k.replace('_', '-')}", top3.get(k, 0))
assert top3.most_common(1)[0][0] == "utilisation"

# ---------------------------------------------------------------------------------------------------------------- grades
ds = [r["account"]["declared_share"] for r in costed if r["account"].get("declared_share") is not None]
put("declared-share-median", f"{statistics.median(ds):.2f}")
put("declared-share-one", sum(1 for d in ds if d >= 0.999))
put("declared-share-n", len(ds))
seen, grades = set(), Counter()
for r in A:
    p = r["account"].get("profile")
    if p in seen:
        continue
    seen.add(p)
    grades.update(r["account"].get("grades") or {})
put("grades-profiles", len(seen))
put("grades-total", sum(grades.values()))
put("grades-c", grades["C"])
put("grades-b", grades["B"])
put("grades-a", grades["A"])
assert grades["C"] / sum(grades.values()) > 0.99 and grades["A"] == 0

# ------------------------------------------------------------------------------------------------------------ reservoirs
RES = [  # experiment, task in words, the reservoir's value, the baselines' values
    ("photonics.delay-reservoir", "NARMA10", "nrmse", ["twin", "line"]),
    ("chemical.bz-reservoir", "NARMA10", "nrmse", ["twin", "line"]),
    ("analogue.reservoir", "NARMA10", "nrmse", ["twin", "delay"]),
    ("thermal.waste-heat-reservoir", "NARMA10", "nrmse", ["twin", "line"]),
    ("mechanical.elastic-reservoir", "NARMA10", "nrmse", ["twin", "line"]),
    ("infrastructure.district-heating", "NARMA10", "nrmse", ["line", "line5"]),
    ("living.microcosm", "NARMA10", "narma10", ["narma10_best"]),
    ("living.microcosm", "NARMA2", "narma2", ["narma2_best"]),
    ("living.microcosm", "the input's square", "square", ["square_best"]),
    ("spintronics.oscillator-reservoir", "NARMA2", "nrmse", ["twin", "line"]),
    ("quantum.ising-reservoir", "NARMA2", "nrmse", ["twin", "line"]),
    ("fluids.channel-reservoir", "EC2's target", "nrmse", ["twin_best", "line"]),
    ("fluids.wave-tank", "XOR of two bits", "nrmse", ["twin", "line"]),
    ("geophysical.seismic-coda", "a deep stratum's change", "coda_nrmse", ["direct_nrmse", "delay_nrmse"]),
]
res_rows, gains = [], []
for exp, task, k, bks in RES:
    vals = {v["id"]: v["value"] for v in by_id[exp]["values"]}
    x = vals[k]
    best = min(vals[b] for b in bks)
    g = best / x
    gains.append((exp, task, x, best, g))
    res_rows.append(f"\\code{{{tex(exp)}}} & {tex(task)} & {x:.3f} & {best:.3f} & {g:.2f} & {'beats both' if g > 1 else 'a baseline wins'} \\\\")
write_table("reservoirs.tex", "\n".join(res_rows) + "\n")
narma10 = [g for g in gains if g[1] == "NARMA10"]
put("narma10-tried", len(narma10))
put("narma10-wins", sum(1 for g in narma10 if g[4] > 1))
put("narma10-best-gain", f"{max(g[4] for g in narma10):.2f}")
assert sum(1 for g in narma10 if g[4] > 1) == 1 and max(g[4] for g in narma10) < 1.05
put("res-n", len(gains))
put("res-wins", sum(1 for g in gains if g[4] > 1))
g_by = {(g[0], g[1]): g for g in gains}
put("gain-analogue", f"{g_by[('analogue.reservoir', 'NARMA10')][4]:.2f}")
put("gain-quantum", f"{g_by[('quantum.ising-reservoir', 'NARMA2')][4]:.2f}")
put("gain-seismic", f"{g_by[('geophysical.seismic-coda', 'a deep stratum' + chr(39) + 's change')][4]:.2f}")
put("gain-channel", f"{g_by[('fluids.channel-reservoir', 'EC2' + chr(39) + 's target')][4]:.3f}")
put("gain-tank", f"{g_by[('fluids.wave-tank', 'XOR of two bits')][4]:.2f}")
put("gain-spin", f"{g_by[('spintronics.oscillator-reservoir', 'NARMA2')][4]:.2f}")
put("gain-district", f"{g_by[('infrastructure.district-heating', 'NARMA10')][4]:.2f}")
tank = {v["id"]: v["value"] for v in by_id["fluids.wave-tank"]["values"]}
put("tank-accuracy", pct(tank["accuracy"]))
put("tank-accuracy-twin", pct(tank["accuracy_twin"]))
assert tank["accuracy"] > 0.9 and tank["accuracy_twin"] < 0.55

# ------------------------------------------------------------------------------------------------------ climate's cases
def vals(exp):
    return {v["id"]: v["value"] for v in by_id[exp]["values"]}


def claim(exp, cid):
    return next(c for c in by_id[exp]["claims"] if c["id"] == cid)["verdict"]


th = vals("fluids.thermohaline")
put("th-pplus", f"{th['p_plus']:.6f}")
put("th-pminus", f"{th['p_minus']:.6f}")
put("th-width", f"{th['width']:.6f}")
put("th-overshoot", f"{th['overshoot']:.4f}")
assert claim("fluids.thermohaline", "ch20.folds") == "holds" and claim("fluids.thermohaline", "ch20.slowing") == "fails"
ro = vals("fluids.rossby-observer")
for k in ("r4", "r8", "r16", "r32"):
    put(f"rossby-{k}", f"{ro[k]:.1f}")
assert ro["r32"] < ro["r16"] and claim("fluids.rossby-observer", "ch21.wins") == "holds"
assert claim("fluids.rossby-observer", "ch21.grows") == "fails"
rt = vals("fluids.rotating-tank")
put("annulus-m", int(rt["m"]))
put("annulus-theta", f"{rt['theta']:.3f}")
put("annulus-taylor", num(rt["taylor"], 3))
sc = vals("geophysical.seismic-coda")
put("seis-coda", f"{sc['coda_nrmse']:.3f}")
put("seis-direct", f"{sc['direct_nrmse']:.3f}")
put("seis-delta", f"{sc['delta']:.4f}")
we = vals("geophysical.weathering")
put("weath-net", f"{we['net']:.2f}")
put("weath-gross", f"{we['gross']:.2f}")
put("weath-grinding", f"{we['grinding']:.3f}")
put("weath-optimum", f"{we['optimum']:.2f}")
put("weath-lab", f"{we['lab_dc']:.1f}")
assert claim("geophysical.weathering", "ec10.physical-optimum") == "fails"
gr = vals("infrastructure.grid-droop")
put("grid-final", f"{1000 * gr['final']:.2f}".replace("-", "\\textminus "))
put("grid-excursion", f"{1000 * gr['excursion']:.1f}")
put("grid-order", f"{gr['order']:.3f}")
assert claim("infrastructure.grid-droop", "ch68.averaging") == "holds" and claim("infrastructure.grid-droop", "ec13.nominal") == "fails"
pa = vals("photonics.pre-adc")
put("preadc-cnn", f"{pa['ratio_cnn']:.1f}")
put("preadc-mf", f"{pa['ratio_mf']:.2f}")
put("preadc-passive", joules(pa["passive"]))
pr = by_id["photonics.pre-adc"]["comparison"]
put("preadc-plug", f"{num(pr['ratio'][0], 2)} to {num(pr['ratio'][1], 2)}")
put("preadc-core-share", num(mid(by_id["photonics.pre-adc"]["account"]["core_share"]), 2))
pb = vals("probabilistic.pbits")
put("pbits-advantage", f"{pb['advantage']:.2f}")
assert claim("probabilistic.pbits", "ec6.advantage") == "fails"
ph = vals("living.physarum")
put("physarum-wall", joules(ph["wall_energy"]))
put("physarum-share", num(ph["core_share"], 2))
put("physarum-ratio", num(ph["ratio"], 2))
put("physarum-length", f"{ph['cost']:.3f}")
put("physarum-steiner", f"{ph['steiner']:.3f}")
st = vals("living.stomata")
put("stomata-gain", pct(st["gain"]))
put("stomata-worst", num(st["worst"], 2))
se = vals("language.semantic-energy")
put("sem-ratio", f"{se['ratio']:.1f}")
put("sem-person", f"{se['person']:.2f}")
put("sem-pipeline", f"{se['pipeline']:.0f}")
stt = vals("language.social-tipping")
put("tip-pc", f"{stt['pc']:.4f}")
assert claim("language.social-tipping", "ch66.dichotomy") == "fails"
ft = vals("quantum.fault-tolerant")
put("ft-failures", f"{ft['failures']:.3f}")
put("ft-distance", int(ft["least_distance"]))
put("ft-qubits", f"{ft['physical_qubits'] / 1e6:.2f}")
put("ft-per-qubit", f"{ft['per_qubit']:.1f}")
put("ft-carnot", f"{ft['carnot']:.2f}")
ew = vals("chemical.early-warning")
put("ew-alarm", f"{ew['alarm']:.1f}")
put("ew-collapse", f"{ew['collapse']:.1f}")

def detail(exp, cid):
    return next(c for c in by_id[exp]["claims"] if c["id"] == cid)["detail"]


import re
m = re.search(r"exact rate is ([0-9.]+)", detail("fluids.thermohaline", "ch20.slowing"))
put("th-rate", f"{float(m.group(1)):.6f}")
put("sem-crossover", f"{se['crossover']:.2f}")
m = re.search(r"saves ([0-9.]+)", detail("language.semantic-energy", "ch67.memory"))
put("sem-memory", f"{float(m.group(1)):.2f}")
put("weath-dc", f"{we['lab_dc']:.2f}")
put("weath-full", f"{we['full']:.2f}")
base_count = Counter(r["baseline"] for r in A)
assert set(base_count) == {"digital.fp32-45nm", "digital.int8-45nm"}
put("n-baseline-fp32", base_count["digital.fp32-45nm"])
put("n-baseline-int8", base_count["digital.int8-45nm"])
put("tip-separatrix", f"{stt['separatrix']:.4f}")
m = re.search(r"shorter than ([0-9.]+) yr", detail("language.social-tipping", "ch66.ramp"))
put("tip-ramp", f"{float(m.group(1)):.3f}")
ar = vals("analogue.reservoir")
put("analogue-mc", f"{ar['mc']:.2f}")
put("analogue-mc-twin", f"{ar['mc_twin']:.2f}")
cr = vals("fluids.channel-reservoir")
put("channel-nrmse", f"{cr['nrmse']:.3f}")
put("channel-line", f"{cr['line']:.3f}")
put("pbits-tv", f"{pb['tv']:.4f}")
put("pbits-slope", f"{pb['slope']:.2f}")

# ---------------------------------------------------------------------------------------------------- the three systems
SYS = {"photonics.bench": "bench", "quantum.dilution": "dilution", "chemical.incubator": "incubator"}
ratios_hi, ratios_lo = [], []
for sid, short in SYS.items():
    e = S["examples"][sid]
    h, t, p = e["hardware"]["account"], e["translated"]["account"], e["profile"]["account"]
    hc, pc_ = e["hardware"]["comparison"], e["profile"]["comparison"]
    put(f"{short}-experiment", f"\\code{{{tex(e['experiment'])}}}")
    put(f"{short}-total", jint(*h["total"]))
    put(f"{short}-inner", jint(*h["inner"]))
    put(f"{short}-profile", jint(*p["total"]))
    put(f"{short}-core-share", f"{num(h['core_share'][0], 2)} to {num(h['core_share'][1], 2)}")
    put(f"{short}-verdict", hc["verdict"])
    put(f"{short}-core-verdict", hc["core_verdict"])
    put(f"{short}-profile-verdict", pc_["verdict"])
    put(f"{short}-ratio", f"{num(hc['ratio'][0], 2)} to {num(hc['ratio'][1], 2)}")
    put(f"{short}-profile-ratio", f"{num(pc_['ratio'][0], 2)} to {num(pc_['ratio'][1], 2)}")
    put(f"{short}-dominant", STAGE_WORDS[h["dominant"]])
    put(f"{short}-n-devices", len(h["devices"]))
    put(f"{short}-n-zones", len(h["zones"]))
    put(f"{short}-missing", ", ".join(STAGE_WORDS[s] for s in h["missing"]) or "none")
    assert all(abs(a - b) <= 1e-9 * max(abs(a), 1e-300) for a, b in zip(t["total"], p["total"])), sid  # Proposition 3
    devs = sorted(h["devices"], key=lambda d: -(d["mid"] or 0))
    assert devs[0]["kind"] != "core"
    core_rank = next(i for i, d in enumerate(devs) if d["kind"] == "core") + 1
    put(f"{short}-core-rank", core_rank)
    put(f"{short}-largest", tex(devs[0]["title"]))
    put(f"{short}-largest-id", f"\\code{{{tex(devs[0]['id'])}}}")
    put(f"{short}-largest-mid", joules(devs[0]["mid"]))
    put(f"{short}-second", tex(devs[1]["title"]))
    put(f"{short}-third", tex(devs[2]["title"]))
    ratios_hi.append(h["total"][1] / p["total"][1])
    ratios_lo.append(h["total"][0] / p["total"][0])
    rows = []
    for d in devs:
        if not d["present"]:
            continue
        lo, hi = d["total"]
        en = "0" if hi == 0 else (joules(lo) if lo == hi else jint(lo, hi))
        rows.append(f"\\code{{{tex(d['id'])}}} & {tex(d['kind'])} & {STAGE_WORDS.get(d['stage'], d['stage'])} & "
                    f"{tex(d['zone'])} & {en} \\\\")
    write_table(f"devices-{short}.tex", "\n".join(rows) + "\n")
    zrows = []
    for z in h["zones"]:
        T = z["temperature"]
        Ts = f"{T[0]:g}~K" if T[0] == T[1] else f"{T[0]:g}--{T[1]:g}~K"
        zrows.append(f"{tex(z['id'])} ({tex(z['title'])}), {Ts}" + (f", cooled by \\code{{{tex(z['cooled_by'])}}}" if z.get("cooled_by") else ""))
    put(f"{short}-zones", "; ".join(zrows))
bench = S["examples"]["photonics.bench"]["hardware"]["account"]
assert bench["exact"] is False and bench["mixed"] == ["environment.ambient_temperature"]
assert S["examples"]["quantum.dilution"]["hardware"]["account"]["exact"] is True
assert S["examples"]["chemical.incubator"]["hardware"]["account"]["exact"] is True
assert S["examples"]["photonics.bench"]["hardware"]["comparison"]["verdict"] == "undecided"
assert S["examples"]["photonics.bench"]["hardware"]["comparison"]["core_verdict"] == "superior"
put("bench-cells", bench["cells"])
put("sys-hi-min", f"{min(ratios_hi):.2f}")
put("sys-hi-max", f"{max(ratios_hi):.1f}")
put("sys-lo-min", f"{min(ratios_lo):.2f}")
put("sys-lo-max", f"{max(ratios_lo):,.0f}")
dil = S["examples"]["quantum.dilution"]["hardware"]["account"]
dil_stage = {s["stage"]: s["energy"] for s in dil["stages"]}
put("dilution-idle", jint(*dil_stage["idle"]))
put("dilution-cooling", jint(*dil_stage["cooling"]))
inc = S["examples"]["chemical.incubator"]["hardware"]["account"]
inc_stage = {s["stage"]: s["energy"] for s in inc["stages"]}
put("incubator-idle", jint(*inc_stage["idle"]))

# ---------------------------------------------------------------------------------------------------------------- sweeps
for sid, short in (("photonics.bench", "bench"), ("chemical.incubator", "incubator")):
    pts = S["sweeps"][sid]["answer"]["points"]
    assert all(p["exact"] for p in pts)
    first, last = pts[0], pts[-1]
    put(f"sw-{short}-first", jint(*first["total"]))
    put(f"sw-{short}-last", jint(*last["total"]))
    put(f"sw-{short}-tfirst", f"{first['value'] - 273.15:.0f}")
    put(f"sw-{short}-tlast", f"{last['value'] - 273.15:.0f}")
    mids = [p["mid"] for p in pts]
    imin = min(range(len(mids)), key=lambda i: mids[i])
    put(f"sw-{short}-tmin", f"{pts[imin]['value'] - 273.15:.1f}")
    put(f"sw-{short}-min", joules(mids[imin]))
bad = [f["value"] for f in S["sweeps"]["chemical.incubator"]["faults"] if f["faults"] or f["device_faults"]]
assert bad and not any(f["faults"] or f["device_faults"] for f in S["sweeps"]["photonics.bench"]["faults"])
put("sw-incubator-fault-from", f"{min(bad) - 273.15:.1f}")
put("sw-incubator-fault-n", len(bad))
inc_pts = S["sweeps"]["chemical.incubator"]["answer"]["points"]
assert all(inc_pts[i]["mid"] >= inc_pts[i + 1]["mid"] for i in range(len(inc_pts) - 1))
put("sw-incubator-drive-first", joules(inc_pts[0]["stages"]["drive"]))
put("sw-incubator-drive-last", joules(inc_pts[-1]["stages"]["drive"]))
b_pts = S["sweeps"]["photonics.bench"]["answer"]["points"]
b_mids = [p["mid"] for p in b_pts]
ib = min(range(len(b_mids)), key=lambda i: b_mids[i])
assert 0 < ib < len(b_mids) - 1  # the bench is cheapest at an inner ambient: heated below it, cooled above

# ============================================================================================ further studies (further.py)
F = load("further.json")
assert F["reproduced"]["comparisons"] == F["compared"] and F["reproduced"]["worst_relative_difference"] < 1e-9
CMP = F["compared"]
put("fr-compared", CMP)
assert CMP == vp["superior"] + vp["inferior"] + vp["undecided"]
VORD = ("superior", "undecided", "inferior")


def counts(verdicts) -> Counter:
    c = Counter(verdicts)
    assert set(c) <= set(VORD), c
    return c


SCEN = []  # the scenarios of Figure fig:scenarios and Table tab:scenarios: (label, counts)
SCEN.append(("as booked, against the matched baseline", counts(r["comparison"]["verdict"] for r in costed
                                                             if verdict(r["comparison"], "verdict") != "none")))

# ---- the baseline's own account
BL = F["baseline"]
bshare_hi = [b["core_share"][1] for b in BL]  # the arithmetic's share at the corner most favourable to it
put("bl-core-hi-median", pct(statistics.median(bshare_hi), 2))
put("bl-core-hi-max", pct(max(bshare_hi), 1))
sh32 = [b["core_share"][1] for b in BL if b["baseline"] == "digital.fp32-45nm"]
sh8 = [b["core_share"][1] for b in BL if b["baseline"] == "digital.int8-45nm"]
put("bl-core-hi-max-int8", pct(max(sh8), 2))
put("bl-core-mid-max", pct(max(b["stages"].get("core", 0) / b["total_mid"] for b in BL), 2))
assert max(sh32) < 0.15 and max(sh8) < 0.01 and statistics.median(bshare_hi) < 0.01
bdom = Counter(b["dominant"] for b in BL)
assert bdom == Counter({"idle": CMP})
put("bl-dominant-idle", bdom["idle"])
# the baseline's declared figures, per operation at its declared rate (the domain's data, which the study read)
DIG = {p_["id"]: p_ for p_ in json.loads((HERE.parents[2] / "domains" / "physical-computing" / "profiles" / "digital.json")
                                         .read_text(encoding="utf-8"))["profiles"]}
for pid in ("digital.fp32-45nm", "digital.int8-45nm"):
    assert DIG[pid]["rate"]["value"] == 1e9
d32, d8 = DIG["digital.fp32-45nm"]["parameters"], DIG["digital.int8-45nm"]["parameters"]
assert all(d32[k]["value"] == d8[k]["value"] for k in ("control_power", "idle_power", "utilisation", "memory_energy_per_bit"))
rate = 1e9
cp, ip, ut = d32["control_power"]["value"], d32["idle_power"]["value"], d32["utilisation"]["value"]
put("bl-op-fp32", jint(*d32["core_energy_per_operation"]["value"]))
put("bl-op-int8", jint(*d8["core_energy_per_operation"]["value"]))
put("bl-op-control", jint(cp[0] / rate, cp[1] / rate))
put("bl-op-idle", jint(ip[0] / rate * (1 - ut[1]) / ut[1], ip[1] / rate * (1 - ut[0]) / ut[0]))

# ---- precision
PR = F["precision"]
put("prec-n", len(PR))
assert len(PR) == base_count["digital.fp32-45nm"] - sum(1 for r in A if r["baseline"] == "digital.fp32-45nm"
                                                          and verdict(r["comparison"], "verdict") == "none")
moved = [p for p in PR if p["fp32"]["verdict"] != p["int8"]["verdict"]]
put("prec-moved", len(moved))
assert not moved  # the text says that none changes its verdict
assert not moved
lo_change = max(abs(p["int8"]["ratio"][0] / p["fp32"]["ratio"][0] - 1) for p in PR)
put("prec-lo-change", pct(lo_change, 1))
assert lo_change <= max(sh32)  # Lemma lem:share: the low end falls by at most the arithmetic's largest share
assert all(p["int8"]["ratio"][0] <= p["fp32"]["ratio"][0] * (1 + 1e-12) for p in PR)  # a cheaper baseline lowers R

# ---- the baseline made cheaper
IM = F["improved"]
FAC = F["factors"]
MODE_WORDS = {"arithmetic": "its arithmetic", "overheads": "its controller, memory and standby",
              "making": "its making", "all": "all of them"}
rows = []
imp = {}
for m in ("arithmetic", "overheads", "making", "all"):
    cells = []
    for i, f in enumerate(FAC):
        c = counts(IM[m][e][i]["verdict"] for e in IM[m])
        imp[(m, f)] = c
        cells.append(f"{c['superior']}\\,/\\,{c['undecided']}\\,/\\,{c['inferior']}")
    rows.append(f"{MODE_WORDS[m]} & " + " & ".join(cells) + " \\\\")
write_table("improved.tex", "\n".join(rows) + "\n")
for m in ("arithmetic", "overheads", "making", "all"):
    for f in FAC:
        for k in VORD:
            put(f"imp-{m}-{f}-{k[:3]}", imp[(m, f)][k])
assert all(imp[("arithmetic", f)] == imp[("arithmetic", 1)] for f in FAC)          # the arithmetic never moves a verdict
assert all(imp[(m, f)]["superior"] == vp["superior"] for m in ("overheads", "making") for f in FAC)
assert imp[("all", 1000)]["superior"] == 0 and imp[("all", 100)]["superior"] == 1
survivor = [e for e in IM["all"] if IM["all"][e][FAC.index(100)]["verdict"] == "superior"]
assert survivor == ["analogue.oscillator-ising"]
# a superior verdict survives the whole baseline divided by f exactly while its ratio's low end exceeds f
for e in IM["all"]:
    lo = by_id[e]["comparison"]["ratio"][0]
    for i, f in enumerate(FAC):
        if by_id[e]["comparison"]["verdict"] == "superior":
            assert (IM["all"][e][i]["verdict"] == "superior") == (lo / f > 1), (e, f)
und_to_inf_ovh = sorted(e for e in IM["overheads"] if IM["overheads"][e][0]["verdict"] == "undecided"
                        and IM["overheads"][e][-1]["verdict"] == "inferior")
put("imp-ovh-und-inf", len(und_to_inf_ovh))
put("imp-ovh-und-inf-list", ", ".join(f"\\code{{{tex(e)}}}" for e in und_to_inf_ovh))
SCEN.append(("baseline's arithmetic 1,000 times cheaper", imp[("arithmetic", 1000)]))
SCEN.append(("its controller, memory and standby 1,000 times cheaper", imp[("overheads", 1000)]))
SCEN.append(("its making 1,000 times cheaper", imp[("making", 1000)]))
SCEN.append(("the whole baseline 10 times cheaper", imp[("all", 10)]))
SCEN.append(("the whole baseline 100 times cheaper", imp[("all", 100)]))

# ---- precision as a scenario over all comparisons (the int8 ones unchanged)
prec_by = {p["experiment"]: p["int8"]["verdict"] for p in PR}
SCEN.insert(1, ("every fp32 baseline made int8", counts(prec_by.get(r["experiment"], r["comparison"]["verdict"]) for r in costed
                                                         if verdict(r["comparison"], "verdict") != "none")))

# ---- a hard-wired circuit
HW = F["hardwired_comparisons"]
hwc = counts(h["hardwired"]["verdict"] for h in HW)
for k in VORD:
    put(f"hw-{k[:3]}", hwc[k])
assert hwc["superior"] == 0
put("hw-sup-und", sum(1 for h in HW if h["matched"]["verdict"] == "superior" and h["hardwired"]["verdict"] == "undecided"))
put("hw-und-inf", sum(1 for h in HW if h["matched"]["verdict"] == "undecided" and h["hardwired"]["verdict"] == "inferior"))
assert all(h["hardwired"]["verdict"] != "superior" for h in HW)
hw_osc = next(h for h in HW if h["experiment"] == "analogue.oscillator-ising")
put("hw-osc-ratio", f"{num(hw_osc['hardwired']['ratio'][0], 2)} to {num(hw_osc['hardwired']['ratio'][1], 2)}")
hw_mesh = next(h for h in HW if h["experiment"] == "photonics.mesh")
put("hw-mesh-ratio", f"{num(hw_mesh['hardwired']['ratio'][0], 2)} to {num(hw_mesh['hardwired']['ratio'][1], 2)}")
put("hw-mesh-total", jint(*hw_mesh["hardwired_total"]))
put("mesh-baseline-total", jint(*by_id["photonics.mesh"]["comparison"]["baseline_total"]))
SCEN.append(("a hard-wired circuit in its place", hwc))

# ---- utilisation on each side
UG = F["u_grid"]
grid = defaultdict(Counter)
for u in F["utilisation"]:
    for g in u["grid"]:
        grid[(g["substrate"], g["baseline"])][g["verdict"]] += 1
rows = []
for us in UG:
    rows.append(f"{us:g} & " + " & ".join(f"{grid[(us, ub)]['superior']}\\,/\\,{grid[(us, ub)]['inferior']}" for ub in UG) + " \\\\")
write_table("utilisation-grid.tex", "\n".join(rows) + "\n")
sups = {k: v["superior"] for k, v in grid.items()}
put("ut-sup-min", min(sups.values()))
put("ut-sup-max", max(sups.values()))
kmin = min(sups, key=lambda k: (sups[k], -k[1], k[0]))
kmax = max(sups, key=lambda k: (sups[k], -k[1]))
put("ut-sup-min-at", f"{kmin[0]:g} and {kmin[1]:g}")
assert kmin == (0.01, 1.0) and sups[(0.01, 0.01)] == max(sups.values())
row_spread = max(max(sups[(us, ub)] for us in UG) - min(sups[(us, ub)] for us in UG) for ub in UG)
col_spread = max(max(sups[(us, ub)] for ub in UG) - min(sups[(us, ub)] for ub in UG) for us in UG)
put("ut-row-spread", row_spread)
put("ut-col-spread", col_spread)
assert col_spread > 3 * row_spread
RANK = {"inferior": 0, "undecided": 1, "superior": 2}
for u in F["utilisation"]:
    g = {(e["substrate"], e["baseline"]): e for e in u["grid"]}
    for us in UG:
        for a, b in zip(UG, UG[1:]):
            lo_a, hi_a = g[(us, a)]["ratio"]
            lo_b, hi_b = g[(us, b)]["ratio"]
            assert lo_b <= lo_a * (1 + 1e-9) and hi_b <= hi_a * (1 + 1e-9), (u["experiment"], us, a, b)
            assert RANK[g[(us, b)]["verdict"]] <= RANK[g[(us, a)]["verdict"]]
    for ub in UG:
        for a, b in zip(UG, UG[1:]):
            lo_a, hi_a = g[(a, ub)]["ratio"]
            lo_b, hi_b = g[(b, ub)]["ratio"]
            assert lo_b >= lo_a * (1 - 1e-9) and hi_b >= hi_a * (1 - 1e-9), (u["experiment"], ub, a, b)
            assert RANK[g[(b, ub)]["verdict"]] >= RANK[g[(a, ub)]["verdict"]]
for us in UG:
    for a, b in zip(UG, UG[1:]):
        assert grid[(us, b)]["superior"] <= grid[(us, a)]["superior"] and grid[(us, b)]["inferior"] >= grid[(us, a)]["inferior"]
for ub in UG:
    for a, b in zip(UG, UG[1:]):
        assert grid[(b, ub)]["superior"] >= grid[(a, ub)]["superior"] and grid[(b, ub)]["inferior"] <= grid[(a, ub)]["inferior"]
put("ut-n-idle", sum(1 for u in F["utilisation"] if u["declares_idle"]))
for us, ub in ((0.01, 1.0), (0.01, 0.01), (0.9, 0.9), (0.1, 0.9)):
    put(f"ut-{us:g}-{ub:g}-sup", grid[(us, ub)]["superior"])
SCEN.append(("substrate used 1% of the time, baseline always busy", counts(
    g["verdict"] for u in F["utilisation"] for g in u["grid"] if (g["substrate"], g["baseline"]) == (0.01, 1.0))))
SCEN.append(("both used 1% of the time", counts(
    g["verdict"] for u in F["utilisation"] for g in u["grid"] if (g["substrate"], g["baseline"]) == (0.01, 0.01))))

# ---- point estimates
MP = F["midpoints"]
mpc = counts(m["midpoint"]["verdict"] for m in MP)
assert mpc["undecided"] == 0 and all(m["midpoint"]["ratio"][0] == m["midpoint"]["ratio"][1] for m in MP)
put("mid-sup", mpc["superior"])
put("mid-inf", mpc["inferior"])
put("mid-und-sup", sum(1 for m in MP if m["interval"]["verdict"] == "undecided" and m["midpoint"]["verdict"] == "superior"))
put("mid-und-inf", sum(1 for m in MP if m["interval"]["verdict"] == "undecided" and m["midpoint"]["verdict"] == "inferior"))
assert all(m["midpoint"]["verdict"] == m["interval"]["verdict"] for m in MP if m["interval"]["verdict"] != "undecided")
for m in MP:  # a point of the box lies inside the box's ratio (Proposition prop:refine)
    lo, hi = m["interval"]["ratio"]
    assert lo * (1 - 1e-9) <= m["midpoint"]["ratio"][0] <= hi * (1 + 1e-9), m["experiment"]
mid_sup_new = sorted(m["experiment"] for m in MP if m["interval"]["verdict"] == "undecided" and m["midpoint"]["verdict"] == "superior")
put("mid-und-sup-list", ", ".join(f"\\code{{{tex(e)}}}" for e in mid_sup_new))
SCEN.append(("every figure at its midpoint (a point estimate)", mpc))

# ---- a single measurement
ME = F["measurement"]
und = [m for m in ME if m["verdict"] == "undecided"]
assert len(und) == vp["undecided"]


def logw(r):
    return math.log10(r[1] / r[0])


rows, must_n, could_n, none_list = [], 0, 0, []
SIDE = {"substrate": "s", "baseline": "b"}
for m in sorted(und, key=lambda m: m["experiment"]):
    ends = [(k, {k["at_lo"]["verdict"], k["at_hi"]["verdict"]}) for k in m["keys"]]
    must = [k for k, v in ends if len(v) == 1 and "undecided" not in v]
    could = [(k, v) for k, v in ends if v != {"undecided"}]
    must_n += bool(must)
    could_n += bool(could)
    if not could:
        none_list.append(m["experiment"])
    best = min(m["keys"], key=lambda k: logw(k["at_mid"]["ratio"]))
    cs = ", ".join(sorted(f"\\code{{{tex(k['key'])}}}\\textsuperscript{{{SIDE[k['side']]}}}" for k, _ in could)) or "none"
    way = sorted({w for _, v in could for w in v if w != "undecided"})
    rows.append(f"\\code{{{tex(m['experiment'])}}} & {logw(m['ratio']):.1f} & {cs} & {' or '.join(way) or '--'} & "
                f"\\code{{{tex(best['key'])}}}\\textsuperscript{{{SIDE[best['side']]}}} ({logw(best['at_mid']['ratio']):.1f}) \\\\")
write_table("measurement.tex", "\n".join(rows) + "\n")
put("meas-must", must_n)
assert must_n == 0  # the text says that none would be decided whatever the measurement found
put("meas-could", could_n)
put("meas-none", len(none_list))
put("meas-none-list", " and ".join(f"\\code{{{tex(e)}}}" for e in none_list))
assert must_n == 0 and could_n + len(none_list) == len(und)
# for any verdict, no single figure at either end overturns a decided one (it is decided at its worst corner)
for m in ME:
    if m["verdict"] in ("superior", "inferior"):
        assert all(k["at_lo"]["verdict"] == m["verdict"] == k["at_hi"]["verdict"] for k in m["keys"]), m["experiment"]
# one figure pinned: both ends of the ratio move the same way through lo, mid, hi, inside the box's ratio, and the verdict
# at the midpoint lies between the verdicts at the ends (Lemma lem:pin)
pin_checked = 0
for m in ME:
    lo, hi = m["ratio"]
    for k in m["keys"]:
        r = [k[w]["ratio"] for w in ("at_lo", "at_mid", "at_hi")]
        for end in (0, 1):
            seq = [x[end] for x in r]
            tol = 1e-9 * max(abs(x) for x in seq)
            assert (seq[0] <= seq[1] + tol and seq[1] <= seq[2] + tol) or (seq[0] + tol >= seq[1] and seq[1] + tol >= seq[2]), (m["experiment"], k["key"])
            assert lo * (1 - 1e-9) <= seq[1] <= hi * (1 + 1e-9)
        up = r[2][0] >= r[0][0] and r[2][1] >= r[0][1]
        down = r[2][0] <= r[0][0] and r[2][1] <= r[0][1]
        assert up or down, (m["experiment"], k["key"])
        a, b = sorted((RANK[k["at_lo"]["verdict"]], RANK[k["at_hi"]["verdict"]]))
        assert a <= RANK[k["at_mid"]["verdict"]] <= b
        pin_checked += 1
put("pin-checked", f"{pin_checked:,}".replace(",", "{,}"))
best_all = Counter()
for m in ME:
    b = min(m["keys"], key=lambda k: logw(k["at_mid"]["ratio"]))
    best_all[(b["side"], b["key"])] += 1
put("meas-best-bu", best_all[("baseline", "utilisation")])
put("meas-best-sc", best_all[("substrate", "control_power")])
put("meas-best-scons", best_all[("substrate", "consumable_energy")])
assert best_all.most_common(1)[0][0] == ("baseline", "utilisation")
put("meas-best-n-keys", len(best_all))

# ---- the baseline's algorithm
AL = F["algorithm"]
rows = []
for r in AL["annealer"]:
    a = {x["sweeps"]: x for x in r["annealers"]}
    ex = r["exhaustive"]
    rows.append(f"{r['size']} & {r['success']:.2f} & {r['repetitions'][0]} & {num(ex['ratio'][0], 2)} ({ex['verdict']}) & "
                + " & ".join(f"{num(a[s]['ratio'][0], 2)}" for s in (10, 100, 1000)) + " \\\\")
    assert all(a[s]["verdict"] == "superior" for s in (10, 100, 1000))
write_table("annealer.tex", "\n".join(rows) + "\n")
ann12 = next(r for r in AL["annealer"] if r["size"] == 12)
put("ann-12-lo10", num(next(x for x in ann12["annealers"] if x["sweeps"] == 10)["ratio"][0], 2))
put("ann-12-exh", num(ann12["exhaustive"]["ratio"][0], 3))
ann_min = min(x["ratio"][0] for r in AL["annealer"] for x in r["annealers"])
put("ann-min-lo", num(ann_min, 2))
assert ann_min > 1
LN = {r["experiment"]: r for r in AL["line"]}
assert set(LN) == {"photonics.delay-reservoir", "mechanical.elastic-reservoir", "spintronics.oscillator-reservoir"}
for e, short in (("photonics.delay-reservoir", "delay"), ("mechanical.elastic-reservoir", "elastic"),
                 ("spintronics.oscillator-reservoir", "spin")):
    r = LN[e]
    put(f"line-{short}-verdict", r["line"]["verdict"])
    put(f"line-{short}-ratio", f"{num(r['line']['ratio'][0], 2)} to {num(r['line']['ratio'][1], 2)}")
    put(f"line-{short}-ops", r["line_operations"])
    put(f"line-{short}-emu-ops", f"{r['emulation_operations']:,.0f}")
    put(f"line-{short}-taps", r["taps"])
    put(f"line-{short}-res", f"{r['reservoir']:.3f}")
    put(f"line-{short}-best", f"{r['best_value']:.3f}")
assert LN["spintronics.oscillator-reservoir"]["line"]["verdict"] == "undecided"
assert LN["photonics.delay-reservoir"]["line"]["verdict"] == "inferior" == LN["mechanical.elastic-reservoir"]["line"]["verdict"]

# ---- sizes
SZ = F["sizes"]
SIZE_WORDS = {"photonics.mesh": "modes", "memristive.crossbar": "tile side", "photonics.conversion-wall": "width",
              "photonics.pre-adc": "frame side", "photonics.diffractive-network": "pixels", "probabilistic.pbits": "spins",
              "analogue.oscillator-ising": "vertices", "photonics.coherent-ising": "spins", "quantum.ising-reservoir": "qubits",
              "photonics.delay-reservoir": "virtual nodes"}
mark = {"superior": "\\vsup{}", "inferior": "\\vinf{}", "undecided": "\\vund{}"}
rows = []
for e, d in SZ.items():
    seq = " ".join(mark[r["verdict"]] for r in d["rows"])
    sizes_ = ", ".join(str(r["size"]) for r in d["rows"])
    lo0, lo1 = d["rows"][0]["ratio"][0], d["rows"][-1]["ratio"][0]
    rows.append(f"\\code{{{tex(e)}}} & {SIZE_WORDS[e]} {sizes_} & {seq} & {num(lo0, 2)} & {num(lo1, 2)} \\\\")
write_table("sizes.tex", "\n".join(rows) + "\n")


def srow(e, size):
    return next(r for r in SZ[e]["rows"] if r["size"] == size)


wall = SZ["photonics.conversion-wall"]["rows"]
turn = next(i for i, r in enumerate(wall) if r["verdict"] == "inferior")
put("wall-last-sup", wall[turn - 1]["size"])
put("wall-first-inf", wall[turn]["size"])
put("wall-upper", f"{wall[0]['values']['upper']:.0f}")
put("wall-lower", f"{wall[0]['values']['lower']:.1f}")
put("wall-optimal", f"{wall[0]['values']['optimal']:.0f}")
assert wall[turn - 1]["size"] < wall[0]["values"]["upper"] < wall[turn]["size"]
assert all(r["verdict"] == "superior" for r in wall[:turn]) and all(r["verdict"] == "inferior" for r in wall[turn:])
put("wall-1024-dominant", STAGE_WORDS[srow("photonics.conversion-wall", 1024)["dominant"]])
mesh_rows = SZ["photonics.mesh"]["rows"]
put("mesh-fid-2", f"{mesh_rows[0]['values']['fidelity']:.3f}")
put("mesh-fid-32", f"{mesh_rows[-1]['values']['fidelity']:.3f}")
put("mesh-lo-2", num(mesh_rows[0]["ratio"][0], 2))
put("mesh-lo-32", num(mesh_rows[-1]["ratio"][0], 3))
assert mesh_rows[0]["verdict"] == "undecided" and all(r["verdict"] == "superior" for r in mesh_rows[1:])
assert all(mesh_rows[i]["values"]["fidelity"] > mesh_rows[i + 1]["values"]["fidelity"] for i in range(len(mesh_rows) - 1))
assert all(mesh_rows[i]["ratio"][0] < mesh_rows[i + 1]["ratio"][0] for i in range(len(mesh_rows) - 1))
xb = SZ["memristive.crossbar"]["rows"]
put("xb-lo-4", num(xb[0]["ratio"][0], 2))
put("xb-lo-64", num(xb[-1]["ratio"][0], 3))
put("xb-err-4", pct(xb[0]["values"]["error"], 1))
put("xb-err-64", pct(xb[-1]["values"]["error"], 1))
# the mesh's "fidelity" is its insertion loss alone: every fabrication error defaults to zero, so the realised matrix is
# t^depth times the target, t the amplitude through one interferometer at 0.1 dB (mesh.hpp), and 1 - F = 1 - t^depth
T_MZI = 10 ** (-0.1 / 20)
for r_ in mesh_rows:
    assert abs(r_["values"]["fidelity"] - T_MZI ** r_["values"]["depth"]) < 1e-12, r_["size"]
put("mzi-loss-db", "0.1")
# the crossbar's column error is its converter's rounding at a worst-case full scale; the wires add little
for r_ in xb:
    assert r_["values"]["wire_error"] < 0.05 * r_["values"]["error"], r_["size"]
put("xb-wire-max", pct(max(r_["values"]["wire_error"] for r_ in xb), 2))
pre = SZ["photonics.pre-adc"]["rows"]
assert len({tuple(r["total"]) for r in pre}) == 1  # the optics cost the same whatever the frame
put("pre-lo-16", num(pre[0]["ratio"][0], 2))
put("pre-lo-256", num(pre[-1]["ratio"][0], 3))
pb_rows = SZ["probabilistic.pbits"]["rows"]
put("pbits-lo-6", num(pb_rows[0]["ratio"][0], 3))
put("pbits-lo-20", num(pb_rows[-1]["ratio"][0], 3))
assert all(pb_rows[i]["ratio"][0] > pb_rows[i + 1]["ratio"][0] for i in range(len(pb_rows) - 1))
osc = SZ["analogue.oscillator-ising"]["rows"]
put("osc-lo-6", num(osc[0]["ratio"][0], 2))
put("osc-lo-14", num(osc[-1]["ratio"][0], 3))
put("osc-succ-14", f"{osc[-1]['success']:.2f}")
put("osc-reps-14", osc[-1]["repetitions"][0])
cim = SZ["photonics.coherent-ising"]["rows"]
assert all(r["verdict"] == "inferior" for r in cim)
put("cim-hi-4", num(cim[0]["ratio"][1], 2))
put("cim-hi-20", num(cim[-1]["ratio"][1], 2))
qr = SZ["quantum.ising-reservoir"]["rows"]
assert all(r["verdict"] == "inferior" for r in qr)
qgrow = [qr[i + 1]["ratio"][1] / qr[i]["ratio"][1] for i in range(len(qr) - 1)]
put("qr-growth", f"{statistics.mean(qgrow):.2f}")
# the direction of each verdict, as Proposition prop:direction reads it from the orders of the two sides
def _lo(e):
    return [(r_["size"], r_["ratio"][0], r_["ratio"][1]) for r_ in SZ[e]["rows"]]
dl = _lo("photonics.delay-reservoir")  # every quantity of both sides proportional to the nodes: the ratio does not move
assert all(abs(a / dl[0][1] - 1) < 1e-9 and abs(b / dl[0][2] - 1) < 1e-9 for _, a, b in dl)
dn = [x for x in _lo("photonics.diffractive-network") if x[0] >= 16]  # nothing changes once 16 pixels are lit
assert all(abs(a / dn[0][1] - 1) < 1e-9 for _, a, _b in dn)
qs = _lo("quantum.ising-reservoir")  # a baseline of order 4^N against a substrate of order N
steps_q = [b[1] / a[1] for a, b in zip(qs, qs[1:])]
assert all(3.9 < x <= 4.0 for x in steps_q[1:]) and steps_q == sorted(steps_q)
put("qr-step-last", f"{steps_q[-1]:.3f}")
xs = _lo("memristive.crossbar")  # order n^2 against order n over the sizes simulated: the low end doubles with the side
assert all(1.9 < b[1] / a[1] < 2.6 for a, b in zip(xs, xs[1:]))
put("xb-step-last", f"{xs[-1][1] / xs[-2][1]:.2f}")
ps = _lo("probabilistic.pbits")  # both of order n^2: the ratio falls toward a constant
assert all(b[1] < a[1] and b[2] < a[2] for a, b in zip(ps, ps[1:]))
ms = _lo("photonics.mesh")  # the heaters, of order N^2 as the processor's work, lead from 4 modes: the high end levels off
mh = [b[2] / a[2] for a, b in zip(ms, ms[1:])]
assert mh == sorted(mh, reverse=True) and mh[-1] < 1.2
put("mesh-hi-step-last", f"{mh[-1]:.2f}")
assert [r_["dominant"] for r_ in SZ["photonics.mesh"]["rows"][1:]] == ["drive"] * 4
assert all(3.8 < g < 4.1 for g in qgrow)
put("qr-hi-6", num(qr[-1]["ratio"][1], 2))
put("qr-nrmse-2", f"{qr[0]['values']['nrmse']:.3f}")
put("qr-nrmse-6", f"{qr[-1]['values']['nrmse']:.3f}")
put("qr-line", f"{qr[0]['values']['line']:.3f}")
put("qr-turn-hi", f"{qr[-1]['size'] + math.log(1 / qr[-1]['ratio'][1], 4):.1f}")
put("qr-turn-lo", f"{qr[-1]['size'] + math.log(1 / qr[-1]['ratio'][0], 4):.1f}")
dr = SZ["photonics.delay-reservoir"]["rows"]
assert len({tuple(round(x, 12) for x in r["ratio"]) for r in dr}) == 1  # the ratio does not depend on the nodes
put("dr-err-5", f"{dr[0]['run_error']:.3f}")
put("dr-err-200", f"{dr[-1]['run_error']:.3f}")
dn = SZ["photonics.diffractive-network"]["rows"]
put("dn-rank-max", int(max(r["values"]["rank"] for r in dn)))
put("dn-sat", next(r["size"] for r in dn if r["values"]["rank"] == max(x["values"]["rank"] for x in dn)))

# ---- seeds
SEEDS_N = len(F["seeds"])
put("seeds-n", SEEDS_N)
rows, diverged = [], []
seed_gain = {}
for exp, task, k, bks in F["reservoirs"]:
    sg = []
    for x in F["seed_runs"][exp]:
        if "error" in x:
            diverged.append((exp, x["seed"]))
            continue
        v = x["values"]
        sg.append(min(v[b] for b in bks) / v[k])
    seed_gain[(exp, task)] = sg
    wins = sum(1 for g in sg if g > 1)
    g_default = next(g for e_, t_, _, _, g in gains if e_ == exp and t_ == task)
    rows.append(f"\\code{{{tex(exp)}}} & {tex(task)} & {g_default:.3f} & {statistics.median(sg):.3f} & "
                f"{min(sg):.3f}--{max(sg):.3f} & {wins} of {len(sg)} \\\\")
write_table("seeds.tex", "\n".join(rows) + "\n")
diverged = sorted(set(diverged))
put("seeds-diverged", len(diverged))
put("seeds-diverged-list", " and ".join(f"\\code{{{tex(e)}}} (seed {s})" for e, s in diverged))
mixed = [key for key, g in seed_gain.items() if 0 < sum(1 for x in g if x > 1) < len(g)]
assert mixed == [("chemical.bz-reservoir", "NARMA10")]
bz = seed_gain[("chemical.bz-reservoir", "NARMA10")]
put("seeds-bz-wins", sum(1 for x in bz if x > 1))
put("seeds-bz-max", f"{max(bz):.4f}")
an = seed_gain[("analogue.reservoir", "NARMA10")]
assert all(x > 1 for x in an)
put("seeds-an-min", f"{min(an):.3f}")
put("seeds-an-max", f"{max(an):.3f}")
put("seeds-stable", sum(1 for g in seed_gain.values() if all(x > 1 for x in g) or all(x <= 1 for x in g)))
put("seeds-tasks", len(seed_gain))


def clopper_pearson(k: int, m: int, alpha: float = 0.05) -> tuple[float, float]:
    """The exact two-sided interval for a binomial probability (Clopper and Pearson), by bisection on the binomial law."""
    def cdf(q: float, j: int) -> float:  # P(K <= j) for K ~ Bin(m, q)
        return sum(math.comb(m, i) * q ** i * (1 - q) ** (m - i) for i in range(j + 1))

    def solve(f, lo=0.0, hi=1.0):  # f decreasing in q: the q where f crosses 0
        for _ in range(200):
            mid_ = (lo + hi) / 2
            lo, hi = (mid_, hi) if f(mid_) > 0 else (lo, mid_)
        return (lo + hi) / 2

    lower = 0.0 if k == 0 else solve(lambda q: (1 - cdf(q, k - 1)) * -1 + alpha / 2)
    upper = 1.0 if k == m else solve(lambda q: cdf(q, k) - alpha / 2)
    return lower, upper


assert abs(clopper_pearson(20, 20)[0] - 0.025 ** (1 / 20)) < 1e-12
assert abs(clopper_pearson(0, 20)[1] - (1 - 0.025 ** (1 / 20))) < 1e-12
cp = {key: clopper_pearson(sum(1 for x in g if x > 1), len(g)) for key, g in seed_gain.items()}
put("seeds-cp-all", f"{clopper_pearson(20, 20)[0]:.3f}")
put("seeds-cp-none", f"{clopper_pearson(0, 20)[1]:.3f}")
put("seeds-cp-none-19", f"{clopper_pearson(0, 19)[1]:.3f}")
put("seeds-cp-bz", f"{cp[('chemical.bz-reservoir', 'NARMA10')][0]:.4f} to {cp[('chemical.bz-reservoir', 'NARMA10')][1]:.3f}")
# every task's interval lies on one side of one half: the outcome is the reservoir's usual one at 95%
assert all(hi < 0.5 or lo > 0.5 for lo, hi in cp.values())
ch = seed_gain[("fluids.channel-reservoir", "EC2's target")]
assert max(ch) - min(ch) < 1e-12  # its seed changes nothing in its run
# the default seed's outcome (beats both baselines or not) is the outcome on most seeds: Section 7's table is not a lucky draw
for exp, task, x, best, g in gains:
    gs = seed_gain[(exp, task)]
    assert (g > 1) == (sum(1 for y in gs if y > 1) > len(gs) / 2), (exp, task, g)

# ---- one task on three substrates
OT = F["one_task"]
OT_NAMES = {"photonics.mesh": "the mesh", "memristive.crossbar": "the crossbar", "photonics.conversion-wall": "the lossy product"}
OT_RUN = {(r["experiment"], r["size"]): r for r in OT["runs"]}
OT_SIZES = OT["sizes"]
assert OT_SIZES == [4, 8, 16, 32]
put("one-sizes", ", ".join(str(n) for n in OT_SIZES[:-1]) + f" and {OT_SIZES[-1]}")
rows = []
for n in OT_SIZES:
    cells = []
    for e in ("photonics.mesh", "memristive.crossbar", "photonics.conversion-wall"):
        r = OT_RUN[(e, n)]
        c = r["against_baseline"]
        cells.append(f"{mark[c['verdict']]} {num(c['ratio'][0], 2)}")
        v = r["values"]
        cells.append(f"{v['fidelity']:.3f}" if e == "photonics.mesh" else
                     pct(v["error"], 1) if e == "memristive.crossbar" else f"{v['supported']:.1f}")
    rows.append(f"{n} & " + " & ".join(cells) + " \\\\")
write_table("one-task.tex", "\n".join(rows) + "\n")
# every substrate against the same digital product: one baseline at each size
for n in OT_SIZES:
    bt = {tuple(OT_RUN[(e, n)]["against_baseline"]["baseline_total"]) for e in OT_NAMES}
    assert len({(round(a / b, 9)) for a, b in bt}) == 1
m4, m32 = OT_RUN[("photonics.mesh", 4)], OT_RUN[("photonics.mesh", 32)]
assert m4["against_baseline"]["verdict"] == "undecided" and all(OT_RUN[(e, n)]["against_baseline"]["verdict"] == "superior"
                                                                for e in OT_NAMES for n in OT_SIZES if (e, n) != ("photonics.mesh", 4))
put("one-mesh-lo-4", num(m4["against_baseline"]["ratio"][0], 2))
put("one-mesh-lo-32", num(m32["against_baseline"]["ratio"][0], 3))
put("one-xb-lo-4", num(OT_RUN[("memristive.crossbar", 4)]["against_baseline"]["ratio"][0], 2))
put("one-xb-lo-32", num(OT_RUN[("memristive.crossbar", 32)]["against_baseline"]["ratio"][0], 3))
put("one-wall-lo-4", num(OT_RUN[("photonics.conversion-wall", 4)]["against_baseline"]["ratio"][0], 3))
put("one-wall-lo-32", num(OT_RUN[("photonics.conversion-wall", 32)]["against_baseline"]["ratio"][0], 3))
put("one-mesh-fid-4", f"{m4['values']['fidelity']:.3f}")
put("one-mesh-fid-32", f"{m32['values']['fidelity']:.3f}")
put("one-xb-err-4", pct(OT_RUN[("memristive.crossbar", 4)]["values"]["error"], 1))
put("one-xb-err-32", pct(OT_RUN[("memristive.crossbar", 32)]["values"]["error"], 1))
bits = {OT_RUN[("photonics.conversion-wall", n)]["values"]["supported"] for n in OT_SIZES}
assert len(bits) == 1
put("one-wall-bits", f"{bits.pop():.1f}")
assert all(OT_RUN[("memristive.crossbar", n)]["missing"] == ["embodied"] and OT_RUN[("photonics.conversion-wall", n)]["missing"] == ["idle"]
           and not OT_RUN[("photonics.mesh", n)]["missing"] for n in OT_SIZES)
assert all(OT_RUN[(e, n)]["rule"] == "none" for e in OT_NAMES for n in OT_SIZES)
# the substrates against one another
PAIR_SHORT = {("photonics.mesh", "memristive.crossbar"): "mesh-xb", ("photonics.mesh", "photonics.conversion-wall"): "mesh-wall",
              ("memristive.crossbar", "photonics.conversion-wall"): "xb-wall"}
SIDE_OF = {"both": "\\textsuperscript{=}", "a": "\\textsuperscript{1}", "b": "\\textsuperscript{2}"}
assert all(p["verdict"] == "undecided" for p in OT["pairs"])
narrowing = []
rows = []
for (ea, eb), sh in PAIR_SHORT.items():
    ps = sorted((p for p in OT["pairs"] if p["a"] == ea and p["b"] == eb), key=lambda p: p["size"])
    assert [p["size"] for p in ps] == OT_SIZES
    put(f"one-{sh}-tied", ", ".join(f"\\code{{{tex(k)}}}" for k in ps[0]["tied"]))
    put(f"one-{sh}-ntied", len(ps[0]["tied"]))
    for p in ps:
        lo, hi = p["ratio"]
        L, H = p["enclosure"]
        assert L <= lo * (1 + 1e-9) and hi <= H * (1 + 1e-9)
        narrowing.append(math.log10(H / L) - math.log10(hi / lo))
        ds = "; ".join(f"\\code{{{tex(d['key'])}}}{SIDE_OF[d['side']]} " +
                       ("at its low end" if d["lo"] != "undecided" else "at its high end") + ", " +
                       (OT_NAMES[ea] + " dearer" if "dearer" in (d["lo"], d["hi"]) else OT_NAMES[ea] + " cheaper")
                       for d in p["decides"]) or "none"
        first = p["size"] == OT_SIZES[0]
        rows.append(("\\addlinespace\n" if first and rows else "") +
                    (f"{OT_NAMES[ea][4:].capitalize()} / {OT_NAMES[eb][4:]}" if first else "") + f" & {p['size']} & {num(lo, 2)} to {num(hi, 3)} & "
                    f"{num(L, 2)} to {num(H, 3)} & {ds} \\\\")
        if p["size"] == 32:
            put(f"one-{sh}-32", f"{num(lo, 2)} to {num(hi, 3)}")
        # a single figure decides a pair only in one direction here: the mesh dearer
        assert all("cheaper" not in (d["lo"], d["hi"]) for d in p["decides"])
    put(f"one-{sh}-first-decides", next((p["size"] for p in ps if p["decides"]), "none"))
write_table("one-task-pairs.tex", "\n".join(rows) + "\n")
put("one-narrow-min", f"{min(narrowing):.1f}")
put("one-narrow-max", f"{max(narrowing):.1f}")
assert not any(p["decides"] for p in OT["pairs"] if p["a"] == "memristive.crossbar")
assert not any(p["decides"] for p in OT["pairs"] if p["size"] <= 8)
# the mesh's range moves toward being the dearer as the product widens
for (ea, eb) in (("photonics.mesh", "memristive.crossbar"), ("photonics.mesh", "photonics.conversion-wall")):
    los = [p["ratio"][0] for p in sorted((p for p in OT["pairs"] if p["a"] == ea and p["b"] == eb), key=lambda p: p["size"])]
    assert los == sorted(los)
mw32 = next(p for p in OT["pairs"] if p["a"] == "photonics.mesh" and p["b"] == "photonics.conversion-wall" and p["size"] == 32)
put("one-mesh-wall-32-decides", len(mw32["decides"]))
put("one-checks", OT["interior_checks"])
put("one-checks-all", OT["interior_checks"] * len(OT["pairs"]))
for (ea, eb), sh in PAIR_SHORT.items():
    ps = sorted((p for p in OT["pairs"] if p["a"] == ea and p["b"] == eb), key=lambda p: p["size"])
    put(f"one-{sh}-lo-4", num(ps[0]["ratio"][0], 2))
    put(f"one-{sh}-lo-32", num(ps[-1]["ratio"][0], 2))
mx32 = next(p for p in OT["pairs"] if p["a"] == "photonics.mesh" and p["b"] == "memristive.crossbar" and p["size"] == 32)
put("one-mesh-xb-32-decides", " and ".join(f"\\code{{{tex(d['key'])}}}" for d in mx32["decides"]))

# ---- accuracy with each substrate's errors switched on, and the crossbar at matched accuracy
EO = F["errors_on"]
TOL6, TOL8 = 2 ** -6, 2 ** -8


def median(xs):
    v = sorted(xs)
    k = len(v) // 2
    return v[k] if len(v) % 2 else 0.5 * (v[k - 1] + v[k])


put("err-seeds", len(EO["seeds"]))
put("err-mesh-sizes", ", ".join(str(n) for n in EO["mesh_sizes"][:-1]) + f" and {EO['mesh_sizes'][-1]}")
put("err-xb-sizes", ", ".join(str(n) for n in EO["xb_sizes"][:-1]) + f" and {EO['xb_sizes'][-1]}")
put("err-xb-bits", ", ".join(str(n) for n in EO["xb_bits"][:-1]) + f" and {EO['xb_bits'][-1]}")
put("err-mesh-sigmas", ", ".join(f"{x:g}" for x in EO["mesh_sigmas"][1:-1]) + f" and {EO['mesh_sigmas'][-1]:g}")
put("err-xb-spreads", ", ".join(f"{x:g}" for x in EO["xb_spreads"][1:-1]) + f" and {EO['xb_spreads'][-1]:g}")
mesh_med = {(n, sg): median([r["error"] for r in EO["mesh"] if r["size"] == n and r["sigma"] == sg])
            for n in EO["mesh_sizes"] for sg in EO["mesh_sigmas"]}
assert max(r["error"] for r in EO["mesh"] if r["sigma"] == 0) < 1e-13
put("err-mesh-zero", num(max(r["error"] for r in EO["mesh"] if r["sigma"] == 0), 1))
for n in EO["mesh_sizes"]:      # the error grows with sigma at every size, and with size at every sigma
    seq = [mesh_med[(n, sg)] for sg in EO["mesh_sigmas"]]
    assert seq == sorted(seq)
for sg in EO["mesh_sigmas"][1:]:
    seq = [mesh_med[(n, sg)] for n in EO["mesh_sizes"]]
    assert seq == sorted(seq)
cs = {(n, sg): mesh_med[(n, sg)] / (sg * math.sqrt(n)) for n in EO["mesh_sizes"] for sg in EO["mesh_sigmas"][1:]}
put("err-mesh-c-lo", f"{min(cs.values()):.2f}")
put("err-mesh-c-hi", f"{max(cs.values()):.2f}")
assert 1.8 < min(cs.values()) and max(cs.values()) < 2.6
c_by_n = {n: median([cs[(n, sg)] for sg in EO["mesh_sigmas"][1:]]) for n in EO["mesh_sizes"]}
put("err-mesh-c-first", f"{c_by_n[EO['mesh_sizes'][0]]:.2f}")
put("err-mesh-c-last", f"{c_by_n[EO['mesh_sizes'][-1]]:.2f}")
held = [n for n in EO["mesh_sizes"] if mesh_med[(n, 0.002)] <= TOL6]
assert held == [4, 8]
put("err-mesh-002-8", f"{mesh_med[(8, 0.002)]:.4f}")
put("err-mesh-002-16", f"{mesh_med[(16, 0.002)]:.4f}")
put("err-mesh-need-32", f"{TOL6 / (max(cs.values()) * math.sqrt(32)):.4f}")
put("err-mesh-need-4", f"{TOL6 / (max(cs.values()) * math.sqrt(4)):.4f}")
assert all(mesh_med[(n, 0.05)] > 0.1 for n in EO["mesh_sizes"])
put("err-mesh-05-4", f"{mesh_med[(4, 0.05)]:.2f}")
put("err-mesh-05-32", f"{mesh_med[(32, 0.05)]:.2f}")
xb_med = {(n, sp): median([r["error"] for r in EO["crossbar"] if r["size"] == n and r["spread"] == sp])
          for n in EO["xb_sizes"] for sp in EO["xb_spreads"]}
put("err-xb-0-first", f"{xb_med[(EO['xb_sizes'][0], 0)]:.4f}")
put("err-xb-0-last", f"{xb_med[(EO['xb_sizes'][-1], 0)]:.4f}")
s01 = [xb_med[(n, 0.1)] for n in EO["xb_sizes"]]
put("err-xb-01-lo", f"{min(s01):.2f}")
put("err-xb-01-hi", f"{max(s01):.2f}")
assert all(xb_med[(n, 0.02)] > TOL6 for n in EO["xb_sizes"]) and max(s01) / min(s01) < 1.6
s02 = [xb_med[(n, 0.2)] for n in EO["xb_sizes"]]
put("err-xb-02-lo", f"{min(s02):.2f}")
put("err-xb-02-hi", f"{max(s02):.2f}")
wire = max(r["wire_error"] for r in EO["crossbar"])
put("err-xb-wire", pct(wire, 2))
assert wire < TOL6 / 10
XBB = {(r["size"], r["bits"]): r["error"] for r in EO["crossbar_bits"]}
for n in EO["xb_sizes"]:   # each two bits more lowers the error
    seq = [XBB[(n, b)] for b in EO["xb_bits"]]
    assert seq == sorted(seq, reverse=True)
MA = F["matched_accuracy"]
assert MA["experiment"] == "memristive.crossbar"
MR = {(r["size"], r["bits"]): r for r in MA["rows"]}
for (n, b), r in MR.items():
    assert abs(r["error"] - XBB[(n, b)]) < 1e-12
    assert r["verdict"] in ("superior", "undecided")
    assert (r["verdict"] == "superior") == (r["standing"] == "on what is declared")
least6 = {n: min(b for b in EO["xb_bits"] if MR[(n, b)]["error"] <= TOL6) for n in EO["xb_sizes"]}
assert least6 == {4: 8, 8: 10, 16: 10, 32: 10, 64: 12}
assert all(MR[(n, b)]["verdict"] == "superior" for n, b in least6.items())
undecided = sorted((n, b) for (n, b), r in MR.items() if r["verdict"] == "undecided")
assert undecided == [(4, 10), (4, 12), (8, 12)]
put("ma-undecided", "$N = 4$ at 10 and 12 bits and $N = 8$ at 12 bits")
put("ma-least-4", least6[4]); put("ma-least-8", least6[8]); put("ma-least-64", least6[64])
put("ma-least-64-lo", num(MR[(64, 12)]["ratio"][0], 3))
put("ma-least-4-lo", num(MR[(4, 8)]["ratio"][0], 3))
put("ma-least-32-lo", num(MR[(32, 10)]["ratio"][0], 3))
least8 = {n: min((b for b in EO["xb_bits"] if MR[(n, b)]["error"] <= TOL8), default=None) for n in EO["xb_sizes"]}
assert least8 == {4: 10, 8: 12, 16: 12, 32: None, 64: None}
assert MR[(4, 10)]["verdict"] == "undecided" and MR[(8, 12)]["verdict"] == "undecided" and MR[(16, 12)]["verdict"] == "superior"
put("ma-16-12-lo", num(MR[(16, 12)]["ratio"][0], 3))
put("ma-12-32", f"{MR[(32, 12)]['error']:.4f}")
put("ma-12-64", f"{MR[(64, 12)]['error']:.4f}")
put("ma-6-64", f"{MR[(64, 6)]['error']:.3f}")
lo4 = [MR[(4, b)]["ratio"][0] for b in EO["xb_bits"]]
assert lo4 == sorted(lo4, reverse=True)
put("ma-4-6-lo", num(MR[(4, 6)]["ratio"][0], 3)); put("ma-4-12-lo", num(MR[(4, 12)]["ratio"][0], 3))
mark2 = {"superior": "\\vsup{}", "inferior": "\\vinf{}", "undecided": "\\vund{}"}
rows = []
for n in EO["xb_sizes"]:
    cells = []
    for b in EO["xb_bits"]:
        r = MR[(n, b)]
        e = f"{100 * r['error']:.2f}"
        e = f"\\textbf{{{e}}}" if b == least6[n] else e
        cells.append(f"{e} & {mark2[r['verdict']]} {num(r['ratio'][0], 2)}")
    rows.append(f"{n} & " + " & ".join(cells) + " \\\\")
write_table("matched.tex", "\n".join(rows) + "\n")

# ---- reservoirs over their size and under noise
RZ, RN = F["reservoir_sizes"], F["reservoir_noise"]
SPEC = {(e, t): (k, b) for e, t, k, b in F["reservoirs"]}


def gains(D, e, task):
    k, bks = SPEC[(e, task)]
    out = {}
    for lev in D[e]["levels"]:
        g = [min(x["values"][b] for b in bks) / x["values"][k] for x in D[e]["runs"]
             if x["level"] == lev and "values" in x and k in x["values"] and all(b in x["values"] for b in bks)
             and x["values"][k] > 0]
        out[lev] = g
    return out


put("rz-seeds", len({x.get("seed") for e in RZ for x in RZ[e]["runs"]}))
put("rz-n", len(RZ))
put("rz-n-tasks", sum(1 for e in RZ for (e2, t) in SPEC if e2 == e))
G = {(e, t): gains(RZ, e, t) for e in RZ for (e2, t) in SPEC if e2 == e}
med = {key: {lev: median(v) for lev, v in g.items() if v} for key, g in G.items()}
ph = med[("photonics.delay-reservoir", "NARMA10")]
assert min(G[("photonics.delay-reservoir", "NARMA10")][200]) > 1 and max(ph[n] for n in (10, 25, 50, 100)) < 1
put("rz-ph-200", f"{ph[200]:.2f}"); put("rz-ph-200-lo", f"{min(G[('photonics.delay-reservoir', 'NARMA10')][200]):.2f}")
put("rz-ph-25", f"{ph[25]:.2f}")
assert all(v < 1 for v in med[("chemical.bz-reservoir", "NARMA10")].values())
put("rz-bz-hi", f"{max(med[('chemical.bz-reservoir', 'NARMA10')].values()):.2f}")
an = G[("analogue.reservoir", "NARMA10")]
assert all(min(an[n]) > 1 for n in (25, 50, 100, 150)) and median(an[10]) < 1
put("rz-an-lo", f"{min(median(an[n]) for n in (25, 50, 100, 150)):.2f}")
put("rz-an-hi", f"{max(median(an[n]) for n in (25, 50, 100, 150)):.2f}")
put("rz-an-fail", sum(1 for x in RZ["analogue.reservoir"]["runs"] if "error" in x))
el = med[("mechanical.elastic-reservoir", "NARMA10")]
assert el[10] > el[20] > el[40] - 0.05 and all(v < 1 for v in el.values())
put("rz-el-10", f"{el[10]:.2f}"); put("rz-el-40", f"{el[40]:.2f}")
osc = med[("spintronics.oscillator-reservoir", "NARMA2")]
assert max(osc.values()) < 0.45
put("rz-osc-lo", f"{min(osc.values()):.2f}"); put("rz-osc-hi", f"{max(osc.values()):.2f}")
qu = med[("quantum.ising-reservoir", "NARMA2")]
assert qu[2] < 1 < qu[4] < qu[6]
put("rz-qu-2", f"{qu[2]:.2f}"); put("rz-qu-6", f"{qu[6]:.2f}")
m10, m2, msq = (med[("living.microcosm", t)] for t in ("NARMA10", "NARMA2", "the input's square"))
assert all(v < 1 for v in m10.values()) and m2[4] < 1 < m2[8] and min(G[("living.microcosm", "NARMA2")][8]) > 1
put("rz-mc-10-hi", f"{max(m10.values()):.2f}"); put("rz-mc-2-2", f"{m2[2]:.2f}"); put("rz-mc-2-16", f"{m2[16]:.2f}")
put("rz-mc-sq-16", f"{msq[16]:.2f}")
ch = med[("fluids.channel-reservoir", "EC2's target")]
assert all(1 < v < 1.1 for v in ch.values())
put("rz-ch-lo", f"{min(ch.values()):.2f}"); put("rz-ch-hi", f"{max(ch.values()):.2f}")
above_last = sum(1 for key, m in med.items() if m[RZ[key[0]]["levels"][-1]] > 1)
assert above_last == 6
put("rz-above-last", above_last)
# the noise of observation
GN = {(e, t): gains(RN, e, t) for e in RN for (e2, t) in SPEC if e2 == e}
medn = {key: [median(g[lev]) for lev in RN[key[0]]["levels"]] for key, g in GN.items()}
for key, seq in medn.items():   # the first noise studied lowers every gain, none recovers, and the last is near the lowest
    assert seq[1] < seq[0] and max(seq[1:]) < seq[0] and seq[-1] <= 1.01 * min(seq), key
crossers = sorted(key for key, seq in medn.items() if seq[0] > 1)
assert crossers == [("living.microcosm", "NARMA2"), ("living.microcosm", "the input's square"), ("quantum.ising-reservoir", "NARMA2")]
assert all(medn[key][1] < 1 for key in crossers)
qn = medn[("quantum.ising-reservoir", "NARMA2")]
assert RN["quantum.ising-reservoir"]["levels"] == [0, 10000, 3000, 1000, 300, 100]
put("rn-qu-exact", f"{qn[0]:.2f}"); put("rn-qu-1e4", f"{qn[1]:.2f}"); put("rn-qu-100", f"{qn[-1]:.2f}")
mcn = medn[("living.microcosm", "NARMA2")]; sqn = medn[("living.microcosm", "the input's square")]
put("rn-mc2-0", f"{mcn[0]:.2f}"); put("rn-mc2-1", f"{mcn[1]:.2f}"); put("rn-mcsq-0", f"{sqn[0]:.2f}"); put("rn-mcsq-1", f"{sqn[1]:.2f}")
phn = medn[("photonics.delay-reservoir", "NARMA10")]
put("rn-ph-0", f"{phn[0]:.2f}"); put("rn-ph-1", f"{phn[1]:.2f}"); put("rn-ph-last", f"{phn[-1]:.2f}")
osn = medn[("spintronics.oscillator-reservoir", "NARMA2")]
put("rn-osc-0", f"{osn[0]:.2f}"); put("rn-osc-last", f"{osn[-1]:.2f}")
put("rn-n", len(RN))
# the photonic loop and the elastic network: the substrate's error and the line's, smallest and largest
def mnrmse(e, lev, key):
    return median([x["values"][key] for x in RZ[e]["runs"] if x["level"] == lev and "values" in x])


put("rz-ph-sub-10", f"{mnrmse('photonics.delay-reservoir', 10, 'nrmse'):.2f}")
put("rz-ph-sub-200", f"{mnrmse('photonics.delay-reservoir', 200, 'nrmse'):.2f}")
put("rz-ph-line-200", f"{mnrmse('photonics.delay-reservoir', 200, 'line'):.2f}")
put("rz-el-line-10", f"{mnrmse('mechanical.elastic-reservoir', 10, 'line'):.2f}")
put("rz-el-line-40", f"{mnrmse('mechanical.elastic-reservoir', 40, 'line'):.2f}")
put("rz-el-sub-40", f"{mnrmse('mechanical.elastic-reservoir', 40, 'nrmse'):.2f}")
put("rz-qu-sub-2", f"{mnrmse('quantum.ising-reservoir', 2, 'nrmse'):.2f}")
put("rz-qu-sub-6", f"{mnrmse('quantum.ising-reservoir', 6, 'nrmse'):.2f}")
assert mnrmse('photonics.delay-reservoir', 200, 'line') > 0.38 and mnrmse('mechanical.elastic-reservoir', 40, 'line') < 0.5
# the mesh's first-order law: the root mean square of the error over sigma sqrt(N) against sqrt(2(3N - 2)/N)
law_dev = []
for n in EO["mesh_sizes"]:
    for sg in EO["mesh_sigmas"][1:-1]:
        es = [r["error"] for r in EO["mesh"] if r["size"] == n and r["sigma"] == sg]
        rms = math.sqrt(sum(e * e for e in es) / len(es)) / (sg * math.sqrt(n))
        law_dev.append(abs(rms / math.sqrt(2 * (3 * n - 2) / n) - 1))
assert max(law_dev) < 0.05
put("err-mesh-law-dev", pct(max(law_dev), 0))
put("err-mesh-law-4", f"{math.sqrt(2 * (3 * 4 - 2) / 4):.2f}")
put("err-mesh-law-32", f"{math.sqrt(2 * (3 * 32 - 2) / 32):.2f}")
# the largest stage, family by family
lead = defaultdict(Counter)
for r in costed:
    d = r["account"].get("dominant")
    if d:
        lead[r["family"]][d] += 1
first = {f: c.most_common(1)[0][0] for f, c in lead.items() if c.most_common(1)[0][1] > (c.most_common(2)[1][1] if len(c) > 1 else 0)}
idle_fams = sorted(f for f, st in first.items() if st == "idle")
put("dom-fam-idle", len(idle_fams))
put("dom-fam-n", len(lead))
put("dom-fluids-idle", lead["fluids"]["idle"])
put("dom-fluids-n", sum(lead["fluids"].values()))
put("dom-chem-cons", lead["chemical"]["consumables"]); put("dom-chem-emb", lead["chemical"]["embodied"])
put("dom-chem-n", sum(lead["chemical"].values()))
assert first.get("fluids") == "idle" and first.get("chemical") == "consumables"
spin = max(lead["spintronics"].items(), key=lambda kv: kv[1])
put("dom-spin-stage", STAGE_WORDS[spin[0]]); put("dom-spin-n", spin[1]); put("dom-spin-total", sum(lead["spintronics"].values()))
core_fams = sorted(f for f, c in lead.items() if c["core"])
put("dom-core-fams", len(core_fams))
put("claims-fluids-holds", fam_claims["fluids"]["holds"]); put("claims-fluids-fails", fam_claims["fluids"]["fails"])
assert sum(fam_claims["fluids"].values()) == max(sum(c.values()) for c in fam_claims.values())
# the undecided verdicts, with the figure that narrows each most measured at its midpoint
pin_rows = [m for m in F["measurement"] if m["verdict"] == "undecided"]
pin_span = 0
for m in pin_rows:
    best = min(m["keys"], key=lambda k: math.log10(k["at_mid"]["ratio"][1] / k["at_mid"]["ratio"][0]))
    pin_span += best["at_mid"]["ratio"][0] < 1 < best["at_mid"]["ratio"][1]
put("pins-n", len(pin_rows)); put("pins-span", pin_span)
assert pin_span > len(pin_rows) / 2
# the tables of the appendix: the errors and the reservoirs' gains at every level
rows = []
for n in EO["mesh_sizes"]:
    rows.append(f"{n} & " + " & ".join(num(mesh_med[(n, sg)], 2) for sg in EO["mesh_sigmas"]) + " \\\\")
write_table("mesh-errors.tex", "\n".join(rows) + "\n")
rows = []
for n in EO["mesh_sizes"]:
    cells = []
    for sg in EO["mesh_sigmas"][1:]:
        es = [r["error"] for r in EO["mesh"] if r["size"] == n and r["sigma"] == sg]
        cells.append(f"{math.sqrt(sum(e * e for e in es) / len(es)) / (sg * math.sqrt(n)):.2f}")
    rows.append(f"{n} & " + " & ".join(cells) + f" & {math.sqrt(2 * (3 * n - 2) / n):.2f} \\\\")
write_table("mesh-law.tex", "\n".join(rows) + "\n")
rows = []
for n in EO["xb_sizes"]:
    rows.append(f"{n} & " + " & ".join(f"{xb_med[(n, sp)]:.4f}" for sp in EO["xb_spreads"]) + " \\\\")
write_table("xb-spread.tex", "\n".join(rows) + "\n")


def gain_rows(D, gfun):
    out = []
    for e in D:
        tasks = [t for (e2, t) in SPEC if e2 == e]
        for t in tasks:
            g = gfun(D, e, t)
            first = True
            for lev in D[e]["levels"]:
                v = g.get(lev) or []
                if not v:
                    continue
                q = sorted(v)
                levs = "exact" if (D[e]["key"] == "shots" and lev == 0) else f"{lev:g}"
                lead = (f"\\code{{{tex(e)}}} & {tex(t)} & " if first else " & & ")
                out.append(("\\addlinespace\n" if first and out else "") + lead +
                           f"{tex(D[e]['key'])} {levs} & {median(q):.2f} & {q[0]:.2f} to {q[-1]:.2f} & {len(q)} \\\\")
                first = False
    return out


write_table("res-sizes.tex", "\n".join(gain_rows(RZ, gains)) + "\n")
write_table("res-noise.tex", "\n".join(gain_rows(RN, gains)) + "\n")
# the trajectories of the gallery
TR = F["trajectories"]["gallery"]
assert len(TR) == 18 and len({t["family"] for t in TR}) == 18
put("tr-n", len(TR))

# ---- the scenarios, together
rows = []
for label, c in SCEN:
    assert sum(c.values()) == CMP, (label, c)
    rows.append(f"{label.replace('%', chr(92) + '%')} & {c['superior']} & {c['undecided']} & {c['inferior']} \\\\")
write_table("scenarios.tex", "\n".join(rows) + "\n")
(HERE / "figures").mkdir(exist_ok=True)
(RESULTS.parent / "results").exists()
SCENARIOS_JSON = [{"label": l, **{k: c[k] for k in VORD}} for l, c in SCEN]
(TABLES / "scenarios.json").write_text(json.dumps(SCENARIOS_JSON, indent=1) + "\n", encoding="utf-8")

# ----------------------------------------------------------------------------------------- the experiments, in full
rows = []
for r in sorted(A, key=lambda r: (FAMILY_WORDS[r["family"]], r["experiment"])):
    c = Counter(k["verdict"] for k in r["claims"])
    cl = f"{c['holds']}/{c['fails']}" + (f"/{c['undecided']}" if c["undecided"] else "")
    a = r["account"]
    dom_ = STAGE_WORDS.get(a.get("dominant") or "", "--") if r in costed else "--"
    sh = a.get("core_share")
    shs = num(mid(sh), 2) if (r in costed and a.get("core") and a["core"][1] > 0) else "--"
    vcs = verdict(r["comparison"], "core_verdict")
    vps = verdict(r["comparison"], "verdict")
    mark = {"superior": "\\vsup{}", "inferior": "\\vinf{}", "undecided": "\\vund{}", "none": "--"}
    rows.append(f"\\code{{{tex(r['experiment'])}}} & {tex(r['title'])} & {cl} & {dom_} & {shs} & {mark[vcs]} & {mark[vps]} \\\\")
write_table("experiments.tex", "\n".join(rows) + "\n")

# ------------------------------------------------------------------------------------------------------------------ write
lines = ["% Written by values.py from the study's results; do not edit."]
for k in sorted(V):
    lines.append(f"\\setval{{{k}}}{{{V[k]}}}")
(HERE / "numbers.tex").write_text("\n".join(lines) + "\n", encoding="utf-8")
print(f"numbers.tex: {len(V)} values; tables: {', '.join(sorted(p.name for p in TABLES.glob('*.tex')))}")
