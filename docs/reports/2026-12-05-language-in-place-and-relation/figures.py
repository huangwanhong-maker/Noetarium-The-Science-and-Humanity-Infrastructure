"""Figures of the paper, drawn as vector PDF from the experiment's results (research/experiments/2026-12-05-language-in-place-
and-relation/results, written by its run.py) in a restrained academic style: ink, one rose for what holds or is chosen, a slate
for what is read, a sand for what is contested.

    python3 figures.py        # writes figures/*.pdf
"""
from __future__ import annotations

import json
from datetime import datetime, timezone
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402
import numpy as np  # noqa: E402
from matplotlib.patches import Patch  # noqa: E402

HERE = Path(__file__).resolve().parent
RES = HERE.parents[2] / "research" / "experiments" / "2026-12-05-language-in-place-and-relation" / "results"
OUT = HERE / "figures"
V = json.loads((RES / "values.json").read_text(encoding="utf-8"))
INK, MUTED, HAIR = "#222222", "#6b6b6b", "#bdbdbd"
ROSE, SLATE, SAND, SAGE = "#983765", "#3F5FA0", "#C98B6B", "#5E8A62"
plt.rcParams.update({"font.family": "TeX Gyre Pagella", "font.size": 9.5, "axes.edgecolor": HAIR, "axes.labelcolor": INK,
                     "xtick.color": MUTED, "ytick.color": MUTED, "axes.spines.top": False, "axes.spines.right": False,
                     "pdf.fonttype": 42, "legend.frameon": False})
W = 6.3


def year(t: float) -> float:
    d = datetime.fromtimestamp(t, timezone.utc)
    a = datetime(d.year, 1, 1, tzinfo=timezone.utc).timestamp()
    b = datetime(d.year + 1, 1, 1, tzinfo=timezone.utc).timestamp()
    return d.year + (t - a) / (b - a)


def iso_year(s: str) -> float:
    return year(datetime.fromisoformat(s + "T00:00:00+00:00").timestamp())


def readings() -> None:
    fig, ax = plt.subplots(figsize=(W, 2.7))
    fig.subplots_adjust(left=0.17, right=0.98, top=0.86, bottom=0.12)
    rows = [("Ben loves\nwork 340", "ben_spans", "ben_loves_340"), ("Ana loves the\nFlinders statue", "ana_spans", "ana_loves_flinders")]
    lo, hi = 2022.2, 2027.7
    for row, (label, spans, reads) in enumerate(rows):
        y = 1.3 * row
        for s in V["readings"][spans]:
            a = year(s["start"])
            b = year(s["end"]) if s["end"] is not None else hi
            ax.barh(y, min(b, hi) - max(a, lo), left=max(a, lo), height=0.36, color={"holds": ROSE, "contested": SAND}[s["state"]],
                    alpha=0.85, edgecolor="none")
        for j, r in enumerate(V["readings"][reads]):
            t = iso_year(r["at"])
            lift = 0.3 + 0.17 * (j % 3)
            ax.plot([t, t], [y + 0.19, y + lift - 0.03], color=HAIR, lw=0.7)
            ax.plot([t], [y + 0.19], marker="v", color=INK, markersize=4)
            ax.text(t, y + lift, r["state"] + ("*" if r["by_inertia"] else ""), fontsize=7.5, color=INK, ha="center", va="bottom")
        ax.text(lo - 0.08, y, label, ha="right", va="center", fontsize=9.5, color=INK)
    ax.set_xlim(lo, hi)
    ax.set_ylim(-0.35, 2.2)
    ax.set_yticks([])
    ax.spines["left"].set_visible(False)
    ax.legend(handles=[Patch(color=ROSE, alpha=0.85, label="holds"), Patch(color=SAND, alpha=0.85, label="contested"),
                       plt.Line2D([], [], marker="v", ls="", color=INK, markersize=4, label="read at an instant (* by inertia)")],
              loc="lower right", fontsize=7.5, ncol=3, bbox_to_anchor=(1.0, 1.0))
    fig.savefig(OUT / "readings.pdf")
    plt.close(fig)


def landscape() -> None:
    L = V["landscape"]
    fig, axes = plt.subplots(1, 2, figsize=(W, 2.6), sharey=False)
    fig.subplots_adjust(left=0.07, right=0.88, top=0.88, bottom=0.17, wspace=0.62)
    for ax, key, head in ((axes[0], "signs_attested", "The City's 93 transcribed inscriptions"),
                          (axes[1], "speech_with_made", "25 invented sayings (form alone)")):
        vis = sorted((x for x in L[key]["visibility"] if x["census"] is not None), key=lambda x: -x["census"])
        for k, x in enumerate(vis):
            ax.plot([x["lower"], x["upper"]], [k, k], color=SLATE, lw=4, solid_capstyle="butt")
            if x.get("undetermined"):
                ax.plot([x["upper"], x["upper_bound"]], [k, k], color=SLATE, lw=1, alpha=0.6, ls=(0, (2, 2)))
            ax.plot([x["census"]], [k], marker="D", color=ROSE, markersize=4.5)
            ax.text(1.03, k, x["reading"], va="center", fontsize=7.5, color=INK, transform=ax.get_yaxis_transform())
        ax.set_yticks(range(len(vis)), [x["language"] for x in vis])
        ax.set_xlim(0, 1)
        ax.invert_yaxis()
        ax.set_title(head, fontsize=9, color=INK, loc="left")
        ax.set_xlabel("share of items")
    fig.savefig(OUT / "landscape.pdf")
    plt.close(fig)


def shift() -> None:
    S = json.loads((RES / "shift.json").read_text(encoding="utf-8"))
    fig, ax = plt.subplots(figsize=(W, 2.7))
    fig.subplots_adjust(left=0.09, right=0.98, top=0.97, bottom=0.14)
    tones = {"s=0.45": MUTED, "s=0.5": SAND, "s=0.55": SLATE}
    for k, tone in tones.items():
        p = S["paths"][k]
        xs = [q[0] if isinstance(q, list) else q["t"] for q in p["path"]]
        ys = [q[1] if isinstance(q, list) else q["x"] for q in p["path"]]
        xstar = next(f["x"] for f in p["fixed_points"] if 0 < f["x"] < 1)
        ax.plot(xs, ys, color=tone, lw=1.3, label=f"declared s = {k[2:]}, a = 1.31, c = 0.1 (x* = {xstar:.2f})")
    obs = S["observations"]
    fit = S["fit_a_fixed"]
    if fit.get("predicted"):
        ax.plot([o["t"] for o in obs], fit["predicted"], color=MUTED, lw=0.9, ls=":", marker="s", markersize=3.5,
                label=f"least squares, a fixed: s runs to 1 (rmse {fit['rmse']:.4f})")
    ax.plot([o["t"] for o in obs], [o["share"] for o in obs], "o", color=ROSE, markersize=6, label="Mandarin against English only, 51 SA2s")
    for o in obs:
        ax.text(o["t"] - 0.8, o["share"], f"{o['share']:.4f}", ha="right", va="center", fontsize=7.5, color=ROSE)
    ax.set_xlim(2009, 2062)
    ax.set_ylim(0, 0.13)
    ax.set_ylabel("share x")
    ax.legend(loc="upper right", fontsize=7.5)
    fig.savefig(OUT / "shift.pdf")
    plt.close(fig)


def acts_first() -> None:
    rows = json.loads((RES / "replications.json").read_text(encoding="utf-8"))["rows"]
    fig, ax = plt.subplots(figsize=(W, 2.9))
    fig.subplots_adjust(left=0.09, right=0.98, top=0.97, bottom=0.27)
    groups = [("pair", "engine_dyadic", "pair drawn,\ndyadic model", SLATE), ("pair", "numpy_receiver_choice", "pair drawn,\nreceiver choice", SAGE),
              ("sender", "engine_dyadic", "sender drawn first,\ndyadic model", SLATE), ("sender", "numpy_receiver_choice", "sender drawn first,\nreceiver choice", SAGE)]
    rng = np.random.default_rng(1)
    for k, (proc, fit, _, tone) in enumerate(groups):
        b = np.array([r[fit]["nearness"]["beta"] for r in rows if r["process"] == proc])
        ax.scatter(k + rng.uniform(-0.12, 0.12, b.size), b, s=12, color=tone, alpha=0.8, edgecolor="none")
        ax.plot([k - 0.24, k + 0.24], [b.mean()] * 2, color=INK, lw=1.4)
        cover = V["replications"]["summary"][proc][fit]["nearness"]["coverage_95"]
        ax.text(k, -1.05, f"{b.mean():.2f} ± {b.std(ddof=1):.2f}; covers {cover:.0%}", ha="center", va="top", fontsize=7.5, color=INK)
    ax.axhline(1.5, color=ROSE, lw=1, ls="--")
    ax.text(-0.55, 2.95, "dashed: the value the records were drawn with, 1.5", color=ROSE, ha="left", fontsize=7.5)
    ax.set_xticks(range(4), [g[2] for g in groups], fontsize=8.5, color=INK)
    ax.tick_params(axis="x", length=0, pad=16)
    ax.set_ylabel("nearness coefficient")
    ax.set_ylim(-1.3, 3.2)
    ax.set_xlim(-0.6, 3.6)
    fig.savefig(OUT / "acts-first.pdf")
    plt.close(fig)


def dynamics() -> None:
    T = json.loads((RES / "timeline.json").read_text(encoding="utf-8"))
    Lv = json.loads((RES / "lives.json").read_text(encoding="utf-8"))
    fig, (a, b) = plt.subplots(1, 2, figsize=(W, 2.4))
    fig.subplots_adjust(left=0.08, right=0.98, top=0.9, bottom=0.18, wspace=0.3)
    snaps = T["visits_horizon_180"]["snapshots"]
    xs = [year(s["t"]) for s in snaps]
    a.plot(xs, [s["holds"] for s in snaps], color=ROSE, lw=1.3, label="relations holding")
    a.plot(xs, [s["objects"] for s in snaps], color=SLATE, lw=1, label="works reached")
    a.plot(xs, [s["subjects"] for s in snaps], color=MUTED, lw=1, label="residents")
    a.set_title("Visits read under a horizon of 180 days", fontsize=9, loc="left", color=INK)
    a.set_ylim(0, 170)
    a.text(2025.95, 152, "relations holding", color=ROSE, fontsize=7.5, ha="center", va="bottom")
    a.text(2026.5, 62, "works reached", color=SLATE, fontsize=7.5, ha="center", va="bottom")
    a.text(2026.5, 19, "residents", color=MUTED, fontsize=7.5, ha="center", va="bottom")
    a.set_xticks([2025, 2026, 2027], ["2025", "2026", "2027"])
    for key, tone, lab in (("visits_horizon_90", SLATE, "horizon 90 days"), ("visits_horizon_180", ROSE, "horizon 180 days")):
        sv = Lv[key]["survival"]
        days = [0] + sv["days"]
        surv = [1] + sv[[k for k in sv if k != "days"][0]]
        b.step(days, surv, where="post", color=tone, lw=1.2, label=lab)
    b.set_xlim(0, 700)
    b.set_ylim(0, 1.02)
    b.set_xlabel("days a relation holds")
    b.set_title("Lives by Kaplan and Meier", fontsize=9, loc="left", color=INK)
    b.legend(fontsize=7.5)
    fig.savefig(OUT / "dynamics.pdf")
    plt.close(fig)


if __name__ == "__main__":
    OUT.mkdir(exist_ok=True)
    readings()
    landscape()
    shift()
    acts_first()
    dynamics()
    print("written", sorted(p.name for p in OUT.glob("*.pdf")))
