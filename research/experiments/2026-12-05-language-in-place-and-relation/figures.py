"""Figures of ADR 0215's experiment, from results/*.json (written by run.py), in the house style of the gallery.

    python research/experiments/2026-12-05-language-in-place-and-relation/figures.py

writes assets/gallery/glossotheca-01-readings.jpg, -02-who-acts-first.jpg, -03-shift.jpg and -04-landscape.jpg, and copies the
page's screenshots (shots/*.png, taken in headless Chrome) as glossotheca-page-*.jpg.
"""

from __future__ import annotations

import json
import pathlib
import sys
from datetime import datetime, timezone

HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[0] / "style"))
from search_style import GALLERY, HAIRLINE, INK, MUTED, PANEL, figure, save, source, title  # noqa: E402

import numpy as np  # noqa: E402

R = HERE / "results"
V = json.loads((R / "values.json").read_text(encoding="utf-8"))
ROSE = "#B04A78"     # rose madder: what is chosen, what holds
LAPIS = "#3F5FA0"    # lapis: what is read and anchored
SAND = "#C98B6B"     # contested
SAGE = "#7FA37A"     # the receiver-choice model
STATE = {"holds": ROSE, "contested": SAND}


def year(t: float) -> float:
    d = datetime.fromtimestamp(t, timezone.utc)
    start = datetime(d.year, 1, 1, tzinfo=timezone.utc).timestamp()
    end = datetime(d.year + 1, 1, 1, tzinfo=timezone.utc).timestamp()
    return d.year + (t - start) / (end - start)


def iso_year(text: str) -> float:
    return year(datetime.fromisoformat(text + ("T00:00:00+00:00" if len(text) == 10 else "")).timestamp())


def readings() -> None:
    from matplotlib.patches import Patch
    fig, ax = figure()
    fig.subplots_adjust(left=0.2, right=0.96, top=0.8, bottom=0.16)
    rows = [("Ben loves the work art-340", "ben_spans", "ben_loves_340"), ("Ana loves the Flinders statue", "ana_spans", "ana_loves_flinders")]
    lo, hi = 2022.2, 2027.6
    for row, (label, spans, reads) in enumerate(rows):
        y = 1.25 * row
        for s in V["readings"][spans] or []:
            a, b = year(s["start"]), year(s["end"]) if s["end"] is not None else hi
            ax.barh(y, min(b, hi) - max(a, lo), left=max(a, lo), height=0.42, color=STATE.get(s["state"], MUTED), alpha=0.85, edgecolor="none")
        for j, r in enumerate(V["readings"][reads]):
            t = iso_year(r["at"])
            lift = 0.30 + 0.16 * (j % 4)
            ax.plot([t, t], [y + 0.22, y + lift - 0.02], color=HAIRLINE, lw=1)
            ax.plot([t], [y + 0.22], marker="v", color=INK, markersize=7)
            ax.text(t, y + lift, f"{r['at']}: {r['state']}{' (inertia)' if r['by_inertia'] else ''}", fontsize=9.5, color=INK, ha="center", va="bottom",
                    bbox={"facecolor": "#FBF6F1", "edgecolor": "none", "pad": 1.0})
        ax.text(lo - 0.08, y, label, ha="right", va="center", fontsize=14, color=INK)
    ax.set_xlim(lo, hi)
    ax.set_ylim(-0.45, 2.25)
    ax.set_yticks([])
    for side in ("left", "right", "top"):
        ax.spines[side].set_visible(False)
    ax.spines["bottom"].set_color(HAIRLINE)
    ax.tick_params(colors=MUTED, labelsize=12)
    ax.legend(handles=[Patch(color=ROSE, alpha=0.85, label="holds"), Patch(color=SAND, alpha=0.85, label="contested")], loc="lower right", frameon=False, fontsize=12)
    title(fig, "A relation read, not stored", "Spans where each love holds (rose) or is contested (sand), and the state read at instants (▼), every item admitted, an infinite horizon")
    source(fig, "Glossotheca's Melbourne template, its people and sayings invented. Ana says she loves the statue (2025), and again for all of 2026; Chen reports that she did not,\n"
                "March to May 2026. Ben says his love began in 2023 and ended in June 2026. After 2026 Ana's love holds by inertia from the end of her own word, which outlasts Chen's.")
    save(fig, "glossotheca-01-readings")


def who_acts_first() -> None:
    rows = json.loads((R / "replications.json").read_text(encoding="utf-8"))["rows"]
    fig, ax = figure()
    fig.subplots_adjust(left=0.1, right=0.96, top=0.8, bottom=0.16)
    groups = [("pair", "engine_dyadic", "pair drawn, dyadic model", LAPIS), ("pair", "numpy_receiver_choice", "pair drawn, receiver choice", SAGE),
              ("sender", "engine_dyadic", "sender drawn first, dyadic model", LAPIS), ("sender", "numpy_receiver_choice", "sender drawn first, receiver choice", SAGE)]
    rng = np.random.default_rng(1)
    for k, (proc, fit, label, colour) in enumerate(groups):
        b = np.array([r[fit]["nearness"]["beta"] for r in rows if r["process"] == proc])
        x = k + rng.uniform(-0.12, 0.12, b.size)
        ax.scatter(x, b, s=36, color=colour, alpha=0.75, edgecolor="none")
        ax.plot([k - 0.25, k + 0.25], [b.mean()] * 2, color=INK, lw=2)
        cover = V["replications"]["summary"][proc][fit]["nearness"]["coverage_95"]
        ax.text(k, -1.25, f"mean {b.mean():.2f}, sd {b.std(ddof=1):.2f}\n95% intervals cover 1.5: {cover:.0%}", ha="center", va="top", fontsize=11, color=INK)
    ax.axhline(1.5, color=ROSE, lw=1.5, ls="--")
    ax.text(-0.55, 3.05, "dashed: the nearness the visits were drawn with (1.5)", color=ROSE, ha="left", fontsize=11)
    ax.set_xticks(range(4), [g[2] for g in groups], fontsize=12, color=INK)
    ax.set_ylabel("nearness coefficient", fontsize=13, color=INK)
    ax.set_ylim(-1.6, 3.4)
    ax.set_xlim(-0.6, 3.6)
    for side in ("right", "top"):
        ax.spines[side].set_visible(False)
    for side in ("left", "bottom"):
        ax.spines[side].set_color(HAIRLINE)
    ax.tick_params(colors=MUTED)
    n = V["replications"]["replications"]
    title(fig, "Who acts first decides what a fit means", f"The nearness coefficient in {n} records of 640 visits each, drawn by either process and fitted by either model")
    source(fig, "14 invented residents at real SA1s and the 60 works nearest the lane (the City's catalogue). Dyadic fits by the engine (nomos's relational); receiver-choice fits by an\n"
                f"independent conditional logit in NumPy, which also refits every dyadic record and agrees with the engine to {V['replications']['engine_against_numpy_largest_difference']:.0e}.")
    save(fig, "glossotheca-02-who-acts-first")


def shift() -> None:
    S = json.loads((R / "shift.json").read_text(encoding="utf-8"))
    fig, ax = figure()
    fig.subplots_adjust(left=0.1, right=0.96, top=0.8, bottom=0.14)
    tones = {"s=0.45": "#CA8DBE", "s=0.5": SAND, "s=0.55": LAPIS}
    for k, p in S["paths"].items():
        if k not in tones:
            continue
        xs = [q[0] if isinstance(q, list) else q["t"] for q in p["path"]]
        ys = [q[1] if isinstance(q, list) else q["x"] for q in p["path"]]
        interior = next(f["x"] for f in p["fixed_points"] if 0 < f["x"] < 1)
        ax.plot(xs, ys, color=tones[k], lw=2, label=f"declared {k.replace('s=', 's = ')}, a = 1.31, c = 0.1 (unstable point x* = {interior:.2f})")
    fit = S["fit_a_fixed"]
    obs = S["observations"]
    if fit.get("predicted"):
        ax.plot([o["t"] for o in obs], fit["predicted"], color=MUTED, lw=1.2, ls=":", marker="s", markersize=6,
                label=f"least squares with a fixed: s runs to its bound 1 (rmse {fit['rmse']:.4f})")
    ax.plot([o["t"] for o in obs], [o["share"] for o in obs], "o", color=ROSE, markersize=11, label="Mandarin against English only, 51 SA2s, censuses of 2011, 2016, 2021")
    for o in obs:
        ax.text(o["t"], o["share"] + 0.004, f"{o['share']:.4f}", ha="center", fontsize=11, color=ROSE)
    ax.set_xlim(2009, 2062)
    ax.set_ylim(0, 0.13)
    ax.set_ylabel("share x", fontsize=13, color=INK)
    for side in ("right", "top"):
        ax.spines[side].set_visible(False)
    for side in ("left", "bottom"):
        ax.spines[side].set_color(HAIRLINE)
    ax.tick_params(colors=MUTED, labelsize=12)
    ax.legend(loc="upper right", frameon=False, fontsize=11)
    title(fig, "Three censuses, one model, no estimate", "The share rose and fell; a one-dimensional autonomous flow cannot, so no parameters of Abrams and Strogatz's model fit it")
    source(fig, "ABS Census time series T10 by SA2 (CC BY 4.0), through data/products/languages_of_place.py. Paths from declared parameters are readings, not forecasts; the model knows nothing of migration, students or schools.")
    save(fig, "glossotheca-03-shift")


def landscape() -> None:
    L = V["landscape"]
    fig, axes = figure(1, 2)
    fig.subplots_adjust(left=0.07, right=0.91, top=0.8, bottom=0.2, wspace=0.36)
    for ax, key, head in ((axes[0], "signs_attested", "The City's 93 inscriptions"), (axes[1], "speech_with_made", "The template's 25 utterances and conversations (invented)")):
        vis = [v for v in L[key]["visibility"] if v["census"] is not None]
        vis.sort(key=lambda v: -v["census"])
        for k, v in enumerate(vis):
            ax.plot([v["lower"], v["upper"]], [k, k], color=LAPIS, lw=6, solid_capstyle="butt")
            if v.get("undetermined"):
                ax.plot([v["upper"], v["upper_bound"]], [k, k], color=LAPIS, lw=2, alpha=0.45, ls=(0, (2, 2)))
            ax.plot([v["census"]], [k], marker="D", color=ROSE, markersize=9)
            ax.text(1.02, k, v["reading"], va="center", fontsize=11, color=INK, transform=ax.get_yaxis_transform())
        ax.set_yticks(range(len(vis)), [v["language"] for v in vis], fontsize=12, color=INK)
        ax.set_xlim(0, 1)
        ax.invert_yaxis()
        ax.set_title(head, fontsize=14, color=INK, loc="left")
        ax.set_xlabel("share", fontsize=12, color=INK)
        for side in ("right", "top"):
            ax.spines[side].set_visible(False)
        for side in ("left", "bottom"):
            ax.spines[side].set_color(HAIRLINE)
        ax.tick_params(colors=MUTED)
    title(fig, "What a record does not say, a reading cannot", "Each language's share with Wilson's interval (bar), its bound with every undetermined item (dashed), and its share at home in 2021 (◆)")
    source(fig, "ABS Census 2021 G13 by SA1 (CC BY 4.0); the City of Melbourne's public art (CC BY 4.0), whose records transcribe 93 inscriptions and say the language of none. Right: invented sayings, for the form alone.")
    save(fig, "glossotheca-04-landscape")


def page_shots() -> None:
    from PIL import Image
    shots = HERE / "shots"
    for p in sorted(shots.glob("*.png")):
        im = Image.open(p).convert("RGB")
        im.save(GALLERY / f"glossotheca-page-{p.stem}.jpg", quality=88, optimize=True)


if __name__ == "__main__":
    readings()
    who_acts_first()
    shift()
    landscape()
    page_shots()
    print("written to", GALLERY)
