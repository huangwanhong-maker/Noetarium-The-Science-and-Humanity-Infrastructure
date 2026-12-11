"""Drive Energeia's page in headless Chrome over the DevTools protocol, and say what it shows.

Not in the suite: it needs Chrome, a running server and built engines. It opens the page, runs the first experiment from the
bench, opens its account, changes a declared figure and checks that the account is asked again, runs every experiment together,
opens the floors, turns to night, and saves a picture of each view.

    python applications/energeia/tests/drive.py [--url http://127.0.0.1:9270/] [--pictures <a directory>] [--chrome google-chrome]
"""

from __future__ import annotations

import argparse
import base64
import json
import shutil
import subprocess
import sys
import tempfile
import time
import urllib.request
from pathlib import Path

import websocket  # websocket-client


class Page:
    def __init__(self, ws_url: str):
        self.ws = websocket.create_connection(ws_url, timeout=600, suppress_origin=True)
        self.n = 0

    def send(self, method: str, **params):
        self.n += 1
        self.ws.send(json.dumps({"id": self.n, "method": method, "params": params}))
        while True:
            msg = json.loads(self.ws.recv())
            if msg.get("id") == self.n:
                if "error" in msg:
                    raise RuntimeError(f"{method}: {msg['error']}")
                return msg.get("result", {})

    def eval(self, expr: str):
        r = self.send("Runtime.evaluate", expression=expr, awaitPromise=True, returnByValue=True)
        if "exceptionDetails" in r:
            raise RuntimeError(f"{expr[:80]}: {r['exceptionDetails'].get('exception', {}).get('description', r['exceptionDetails'])}")
        return r.get("result", {}).get("value")

    def wait(self, expr: str, seconds: float = 120.0, what: str = ""):
        end = time.time() + seconds
        while time.time() < end:
            if self.eval(f"Boolean({expr})"):
                return
            time.sleep(0.25)
        raise TimeoutError(what or expr)

    def picture(self, path: Path, width=1440, height=1000):
        self.send("Emulation.setDeviceMetricsOverride", width=width, height=height, deviceScaleFactor=1, mobile=False)
        data = self.send("Page.captureScreenshot", format="png")["data"]
        path.write_bytes(base64.b64decode(data))


def main(argv: list[str]) -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--url", default="http://127.0.0.1:9270/")
    ap.add_argument("--pictures", default=None)
    ap.add_argument("--chrome", default=shutil.which("google-chrome") or shutil.which("chromium") or "google-chrome")
    ap.add_argument("--all", action="store_true", help="also run every experiment together (slow)")
    args = ap.parse_args(argv)
    pictures = Path(args.pictures).resolve() if args.pictures else None
    if pictures:
        pictures.mkdir(parents=True, exist_ok=True)
    profile = Path(tempfile.mkdtemp(prefix="energeia-chrome-")).resolve()
    port = 9333
    chrome = subprocess.Popen([args.chrome, "--headless=new", f"--remote-debugging-port={port}", f"--user-data-dir={profile}", "--no-first-run",
                               "--disable-gpu", "--window-size=1440,1000", "about:blank"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    checks: list[tuple[str, bool, str]] = []

    def check(name, ok, detail=""):
        checks.append((name, bool(ok), detail))
        print(f"{'✓' if ok else '✗'} {name}{f'  ({detail})' if detail else ''}", flush=True)

    try:
        for _ in range(60):
            try:
                tabs = json.loads(urllib.request.urlopen(f"http://127.0.0.1:{port}/json").read())
                break
            except OSError:
                time.sleep(0.25)
        tab = next(t for t in tabs if t.get("type") == "page")
        page = Page(tab["webSocketDebuggerUrl"])
        page.send("Page.enable")
        page.send("Runtime.enable")
        errors: list[str] = []
        page.send("Emulation.setDeviceMetricsOverride", width=1440, height=1000, deviceScaleFactor=1, mobile=False)
        page.send("Page.navigate", url=args.url)
        page.wait("document.querySelector('#families .pick')", 120, "the rail of substrates")
        n = page.eval("document.querySelectorAll('#families .pick').length")
        check("the rail lists the experiments", n > 0, f"{n}")
        lamp = page.eval("document.querySelector('#engines').textContent")
        check("the lamp says how many engines are built", "engines" in lamp, lamp)
        if pictures:
            page.picture(pictures / "energeia-bench-empty.png")

        first = page.eval("document.querySelector('#families .pick').dataset.id")
        page.eval("document.querySelector('#families .pick').click()")
        page.wait("document.querySelector('#run')", 20, "the run's form")
        check("an experiment opens on the bench", page.eval("document.querySelector('.sheet-head h1').textContent.length > 0"), first)
        page.eval("document.querySelector('#run').click()")
        page.wait("document.querySelector('.headline')", 600, "a run's headline")
        head = page.eval("document.querySelector('.headline').textContent.replace(/\\s+/g,' ')")
        check("a run books its energy at the wall plug", "wall plug" in head, head[:160])
        check("the claims are told by glyph and word", page.eval("[...document.querySelectorAll('.claims .verdict')].every(e => /[✓✗◇] /.test(e.textContent))"))
        check("its series are drawn", page.eval("document.querySelectorAll('.charts svg').length") > 0)
        if pictures:
            page.picture(pictures / "energeia-bench-run.png", height=1800)

        page.eval("document.querySelector('[data-go=energy]').click()")
        page.wait("document.querySelector('#ladder svg')", 20, "the ladder")
        rows = page.eval("document.querySelectorAll('#ladder .e-row').length")
        check("the ladder has the whole and eleven stages", rows == 12, f"{rows}")
        check("the verdicts against the baseline are drawn", page.eval("Boolean(document.querySelector('.e-verdicts'))"))
        check("what the total turns on is drawn", page.eval("Boolean(document.querySelector('.e-tornado'))"))
        page.eval("document.querySelector('#ladder .e-row[data-stage=drive]')?.dispatchEvent(new MouseEvent('click', {bubbles:true}))")
        page.wait("document.querySelector('.stage-card h3')", 10, "a stage's card")
        check("a stage chosen in the ladder is read in words", page.eval("document.querySelector('.stage-card h3').textContent").startswith("drive"))
        if pictures:
            page.picture(pictures / "energeia-energy.png", height=2600)

        before = page.eval("document.querySelector('.headline b').textContent")
        page.eval("""(() => { const tr = document.querySelector('.coeffs tr[data-key=pue]'); tr.querySelector('.lo').value = '3'; tr.querySelector('.hi').value = '3';
                      tr.querySelector('.hi').dispatchEvent(new Event('change', {bubbles:true})); })()""")
        page.wait(f"document.querySelector('.headline b') && document.querySelector('.headline b').textContent !== {json.dumps(before)}", 60, "the account asked again")
        after = page.eval("document.querySelector('.headline b').textContent")
        check("a figure changed by hand asks the ledger again", after != before, f"{before} → {after}")
        check("the figure changed is marked grade C", page.eval("document.querySelector('.coeffs tr[data-key=pue] .grade').textContent") == "C")

        page.eval("document.querySelector('.tab[data-view=compare]').click()")
        page.wait("document.querySelector('#run-all')", 10, "all together")
        if args.all:
            page.eval("document.querySelector('#run-all').click()")
            page.wait("document.querySelector('#run-all') && !document.querySelector('#run-all').disabled", 3600, "every experiment run")
        page.wait("document.querySelector('.e-accounts')", 20, "the accounts side by side")
        k = page.eval("document.querySelectorAll('.ledger tr[data-key]').length")
        check("the accounts are set side by side", k >= 1, f"{k} runs")
        if pictures:
            page.picture(pictures / "energeia-together.png", height=2000)

        page.eval("document.querySelector('.tab[data-view=floors]').click()")
        page.wait("document.querySelector('.e-floors')", 60, "the floors")
        check("the floors are drawn", True)
        if pictures:
            page.picture(pictures / "energeia-floors.png", height=1300)
        page.eval("document.querySelector('#theme').click()")
        check("night turns the page", page.eval("document.documentElement.dataset.theme") == "night")
        page.eval("document.querySelector('.tab[data-view=energy]').click()")
        page.wait("document.querySelector('#ladder svg')", 20, "the ladder by night")
        if pictures:
            page.picture(pictures / "energeia-energy-night.png", height=1400)
        logs = page.eval("JSON.stringify(window.__errors || [])")
        errors += json.loads(logs or "[]")
    finally:
        chrome.kill()
        shutil.rmtree(profile, ignore_errors=True)
    failed = [c for c in checks if not c[1]]
    print(f"\n{len(checks) - len(failed)} of {len(checks)} passed")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
