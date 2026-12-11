"""Checks of Energeia's server (ADR 0223), run by tests/run-tests.mjs or alone:

    python applications/energeia/tests/check_energeia.py [--quick]

The server is started on a free port. Its engines are listed; every built family's experiments are in the catalogue, each naming a
declared profile and a declared baseline; the profiles have one id each and every figure a grade and a source. The floors at 300 K
are Landauer's. Every experiment is run at its defaults (with --quick, one of each family) and its account checked: a whole no
less than its low end, every stage within the whole and, by the account's monotonicity (Proposition 1), the whole's ends the sums
of the stages' ends; the primitive's share between nought and one; a verdict for each comparison made, its standing said where a
side is incomplete. A figure changed by hand changes the account and is booked grade C; a figure outside its admissible range, an
unknown experiment and an unknown profile are refused; on a public address the engines are not built without the token, and
never at another page's asking. One JSON object a line, as the API's checks report.
"""

from __future__ import annotations

import argparse
import json
import socket
import subprocess
import sys
import time
import urllib.error
import urllib.request
from pathlib import Path

APP = Path(__file__).resolve().parents[1]
ROOT = APP.parents[1]
sys.path.insert(0, str(ROOT / "api" / "python"))

from science.engines import toolchain  # noqa: E402

K_B = 1.380649e-23


def emit(record: dict) -> None:
    print(json.dumps(record, ensure_ascii=False), flush=True)


def assert_(name: str, ok: bool, detail="") -> None:
    emit({"kind": "assert", "name": "energeia: " + name, "ok": bool(ok), "detail": "" if ok else str(detail)[:900]})


def free_port() -> int:
    with socket.socket() as s:
        s.bind(("127.0.0.1", 0))
        return s.getsockname()[1]


def request(base: str, path: str, body=None, headers=None, timeout=900):
    data = json.dumps(body).encode() if body is not None else None
    h = {"Content-Type": "application/json"} if body is not None else {}
    h.update(headers or {})
    req = urllib.request.Request(base + path, data=data, headers=h, method="POST" if body is not None else "GET")
    try:
        with urllib.request.urlopen(req, timeout=timeout) as r:
            return r.status, json.loads(r.read() or b"null")
    except urllib.error.HTTPError as e:
        try:
            return e.code, json.loads(e.read() or b"null")
        except ValueError:
            return e.code, None


def start(args: list[str]) -> tuple[subprocess.Popen, str]:
    port = free_port()
    p = subprocess.Popen([sys.executable, str(APP / "serve.py"), "--port", str(port), *args], cwd=ROOT, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    base = f"http://127.0.0.1:{port}"
    for _ in range(240):
        try:
            urllib.request.urlopen(base + "/index.html", timeout=2)
            return p, base
        except OSError:
            time.sleep(0.25)
    p.kill()
    raise RuntimeError("the server did not start")


def close(a: float, b: float, rel=1e-9) -> bool:
    return abs(a - b) <= rel * max(abs(a), abs(b), 1e-300)


def check_account(name: str, en: dict) -> None:
    a = en["account"]
    lo, hi = a["total"]
    stages = [s for s in a["stages"] if s["present"]]
    assert_(f"{name}: the whole is an interval of energy", 0 <= lo <= hi, a["total"])
    sum_lo, sum_hi = sum(s["energy"][0] for s in stages), sum(s["energy"][1] for s in stages)
    # Every parameter moves every stage the same way, so the whole's ends are the sums of the stages' ends (Proposition 1).
    assert_(f"{name}: the whole's ends are the sums of its stages' ends", close(lo, sum_lo, 1e-7) and close(hi, sum_hi, 1e-7), (lo, sum_lo, hi, sum_hi))
    cs = a["core_share"]
    assert_(f"{name}: the primitive's share lies between nought and one", 0 <= cs[0] <= cs[1] <= 1 + 1e-12, cs)
    assert_(f"{name}: a missing stage is never booked", all(s["energy"] == [0, 0] for s in a["stages"] if not s["present"]))
    assert_(f"{name}: no declared figure lies below its floor, or the fault is named",
            all((not s.get("below_floor")) or s["stage"] in a["faults"] for s in a["stages"]))
    c = en.get("comparison")
    if c and c.get("ratio"):
        r = c["ratio"]
        v = c["verdict"]
        expected = "superior" if r[0] > 1 else "inferior" if r[1] < 1 else "tie" if r == [1, 1] else "undecided"
        assert_(f"{name}: the verdict follows the ratio's interval", v == expected or v == "latency missed", (v, r))
        provisional = (v == "superior" and c["substrate_missing"]) or (v == "inferior" and c["baseline_missing"])
        assert_(f"{name}: a verdict's standing is said where the side it turns against is incomplete",
                (c["standing"] == "on what is declared") == bool(provisional) or v == "tie", (v, c.get("standing"), c.get("substrate_missing"), c.get("baseline_missing")))


def main(argv: list[str]) -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--quick", action="store_true", help="run one experiment of each family")
    args = ap.parse_args(argv)
    if not toolchain():
        emit({"kind": "skip", "name": "energeia: no C++ compiler (g++ natively or in WSL) for the physical-computing engines"})
        return 0
    p, base = start([])
    try:
        code, status = request(base, "/api/status")
        assert_("the status lists the ledger and every family", code == 200 and status["engines"][0]["name"] == "ledger" and len(status["engines"]) == 19, status)
        built = [e["name"] for e in status["engines"] if e["built"]]
        if "ledger" not in built:
            emit({"kind": "skip", "name": "energeia: the ledger is not built (python applications/energeia/engine.py build)"})
            return 0
        code, cat = request(base, "/api/catalogue")
        assert_("the catalogue answers", code == 200 and isinstance(cat, list), cat)
        fams = {e["family"] for e in cat}
        assert_("every built family has experiments in the catalogue", fams == set(built) - {"ledger"}, (sorted(fams), built))
        code, profiles = request(base, "/api/profiles")
        assert_("the profiles answer", code == 200 and isinstance(profiles, dict) and profiles, code)
        unnamed = [e["id"] for e in cat if e["profile"] not in profiles or (e.get("baseline") and e["baseline"] not in profiles)]
        assert_("every experiment names a declared profile and a declared baseline", not unnamed, unnamed)
        ungraded = [f"{pid}.{k}" for pid, pr in profiles.items() for k, q in pr["parameters"].items()
                    if not (isinstance(q, dict) and q.get("grade") in ("A", "B", "C") and (q.get("source") or q.get("reason")))]
        assert_("every declared figure has a grade and a source", not ungraded, ungraded[:20])
        ids = [e["id"] for e in cat]
        assert_("no two experiments share an id", len(ids) == len(set(ids)), ids)
        code, keys = request(base, "/api/keys")
        assert_("the ledger names the parameters a profile may declare", code == 200 and len(keys) >= 38 and all({"key", "unit", "direction", "stage"} <= set(k) for k in keys), code)
        code, floors = request(base, "/api/floors?temperature=300")
        import math
        assert_("the floor of a bit at 300 K is Landauer's k_B T ln 2", code == 200 and close(floors["landauer"], K_B * 300 * math.log(2), 1e-6), floors and floors.get("landauer"))
        assert_("the floors of a reading rise with its bits", all(floors["by_bits"][i]["adc"] < floors["by_bits"][i + 1]["adc"] for i in range(len(floors["by_bits"]) - 1)))

        chosen = cat
        if args.quick:
            seen, chosen = set(), []
            for e in cat:
                if e["family"] not in seen:
                    seen.add(e["family"])
                    chosen.append(e)
        slow = []
        for e in chosen:
            t0 = time.time()
            code, ans = request(base, "/api/run", {"experiment": e["id"], "params": {}})
            took = time.time() - t0
            if took > 60:
                slow.append(f"{e['id']} {took:.0f} s")
            if code != 200:
                assert_(f"{e['id']}: runs at its defaults", False, ans)
                continue
            res = ans["result"]
            assert_(f"{e['id']}: runs at its defaults and says what it found", bool(res.get("summary")) and isinstance(res.get("claims"), list), res.get("summary"))
            assert_(f"{e['id']}: tests at least one claim of its texts", len(res["claims"]) >= 1 and all(c["verdict"] in ("holds", "fails", "undecided") for c in res["claims"]))
            assert_(f"{e['id']}: says the workload of a result", res["workload"]["duration"] is None or res["workload"]["duration"] >= 0)
            check_account(e["id"], ans["energy"])
        assert_("no experiment takes more than a minute at its defaults", not slow, slow)

        e = chosen[0]
        _, first = request(base, "/api/run", {"experiment": e["id"], "params": {}})
        w = first["energy"]["workload"]
        _, again = request(base, "/api/account", {"profile": e["profile"], "workload": w, "rule": first["energy"]["account"]["rule"], "baseline": e["baseline"]})
        assert_("the account alone, asked of the ledger with a run's workload, gives the run's account",
                close(again["account"]["total"][0], first["energy"]["account"]["total"][0], 1e-9) and close(again["account"]["total"][1], first["energy"]["account"]["total"][1], 1e-9))
        pue = profiles[e["profile"]]["parameters"].get("pue")
        code, changed = request(base, "/api/account", {"profile": e["profile"], "overrides": {"pue": 3.0}, "workload": w, "rule": first["energy"]["account"]["rule"]})
        moved = code == 200 and changed["account"]["total"][1] > again["account"]["total"][1] if pue else code == 200
        assert_("a figure changed by hand changes the account", moved, changed)
        q = next((x for x in changed["account"]["parameters"] if x["key"] == "pue"), {})
        assert_("a figure changed by hand is booked grade C and says it was set here", q.get("grade") == "C" and "set here" in q.get("source", ""), q)
        code, bad = request(base, "/api/account", {"profile": e["profile"], "overrides": {"pue": 0.5}, "workload": w})
        assert_("a figure outside its admissible range is refused", code in (400, 422) and "pue" in bad.get("message", ""), (code, bad))
        code, bad = request(base, "/api/run", {"experiment": "photonics.nothing", "params": {}})
        assert_("an unknown experiment is refused", code == 400, (code, bad))
        code, bad = request(base, "/api/run", {"experiment": e["id"], "params": {}, "profile": "nobody.nothing"})
        assert_("an unknown profile is refused", code == 400, (code, bad))
        code, bad = request(base, "/setup/run", {}, headers={"Origin": "http://elsewhere.example"})
        assert_("the engines are never built at another page's asking", code == 403, (code, bad))
    finally:
        p.kill()

    p, base = start(["--host", "0.0.0.0", "--token", "secret"])
    try:
        code, view = request(base, "/setup")
        assert_("on a public address the recipe is shown and its building refused without the token", code == 200 and view.get("writable") is False, view)
        code, bad = request(base, "/setup/run", {})
        assert_("on a public address the engines are not built without the token", code == 403, (code, bad))
    finally:
        p.kill()
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
