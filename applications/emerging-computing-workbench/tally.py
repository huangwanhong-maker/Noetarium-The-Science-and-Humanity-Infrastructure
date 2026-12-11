"""Every experiment run at its defaults, and their accounts tallied (ADR 0223 §4.2).

    python applications/emerging-computing-workbench/tally.py [--families f …] [--out data/cache/emerging-computing-workbench/tally.json]

Each built family's experiments are run once at their defaults through ``science.physical_computing.run_account``, under
their own profile and against their own matched baseline. The answers are written whole to the output file, and a summary
is printed: how many ran, how many have an account that costs anything, the verdicts at the core alone and at the wall plug,
the standing of those verdicts, the largest stage, the stages missing, and the primitive's share of the whole. Nothing is
computed here but counts and medians of what the engines answered.
"""

from __future__ import annotations

import argparse
import json
import statistics
import sys
import time
from collections import Counter
from pathlib import Path

APP = Path(__file__).resolve().parent
ROOT = APP.parents[1]
sys.path.insert(0, str(ROOT / "api" / "python"))

from science import physical_computing as pc  # noqa: E402


def main(argv: list[str]) -> int:
    ap = argparse.ArgumentParser(description="Run every experiment at its defaults and tally the accounts.")
    ap.add_argument("--families", nargs="*", default=None)
    ap.add_argument("--out", default=str(ROOT / "data" / "cache" / "emerging-computing-workbench" / "tally.json"))
    args = ap.parse_args(argv)
    fams = args.families or [f for f in pc.families() if pc.engine(f).program.exists()]
    rows, failures = [], []
    for fam in fams:
        for e in pc.catalogue([fam]):
            t0 = time.time()
            try:
                r = pc.run_account(e["id"])
            except Exception as exc:  # noqa: BLE001 - a failure is recorded, not hidden
                failures.append({"experiment": e["id"], "error": str(exc)[:400]})
                print(f"FAILED {e['id']}: {str(exc)[:200]}", flush=True)
                continue
            seconds = time.time() - t0
            en = r.get("energy") or {}
            a, c = en.get("account") or {}, en.get("comparison") or {}
            claims = (r.get("result") or {}).get("claims") or []
            rows.append({"experiment": e["id"], "family": fam, "seconds": round(seconds, 2), "total": a.get("total"), "core": a.get("core"),
                         "core_share": a.get("core_share"), "dominant": a.get("dominant") or "", "missing": a.get("missing") or [],
                         "faults": a.get("faults") or [], "declared_share": a.get("declared_share"), "verdict": c.get("verdict") or "unknown",
                         "core_verdict": c.get("core_verdict") or "unknown", "standing": c.get("standing") or "",
                         "claims": [{"id": k.get("id", ""), "verdict": k.get("verdict", "")} for k in claims]})
            print(f"{e['id']:44s} {seconds:6.2f} s  {rows[-1]['verdict']:10s} {rows[-1]['dominant']}", flush=True)
    out = Path(args.out)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps({"rows": rows, "failures": failures}, indent=1, ensure_ascii=False) + "\n", encoding="utf-8")

    costed = [r for r in rows if r["total"] and r["total"][1] > 0]
    mids = [((r["core_share"][0] + r["core_share"][1]) / 2) for r in costed if r["core_share"] and r["core"] and r["core"][1] > 0]
    claims = [k for r in rows for k in r["claims"]]
    print("\n--- tally ---")
    print(f"experiments run: {len(rows)} in {len(fams)} families; failed: {len(failures)}; slowest: "
          f"{max((r['seconds'] for r in rows), default=0):.1f} s")
    print(f"accounts that cost anything: {len(costed)}; with stages missing: {sum(1 for r in costed if r['missing'])}; "
          f"with faults: {sum(1 for r in rows if r['faults'])}")
    print("at the core:", dict(Counter(r["core_verdict"] for r in costed)))
    print("at the plug:", dict(Counter(r["verdict"] for r in costed)))
    print("standing:", dict(Counter(r["standing"] for r in costed if r["verdict"] not in ("unknown", ""))))
    print("largest stage:", dict(Counter(r["dominant"] for r in costed if r["dominant"]).most_common()))
    print("missing:", dict(Counter(s for r in costed for s in r["missing"]).most_common()))
    if mids:
        print(f"the primitive's share (midpoints of its enclosure), over {len(mids)} accounts with a core booked: median "
              f"{statistics.median(mids):.3g}; below 1%: {sum(1 for m in mids if m < 0.01)}; below 0.1%: {sum(1 for m in mids if m < 0.001)}; "
              f"above 50%: {sum(1 for m in mids if m > 0.5)}")
    print("claims:", dict(Counter(k["verdict"] for k in claims)))
    print(f"written: {out}")
    return 0 if not failures else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
