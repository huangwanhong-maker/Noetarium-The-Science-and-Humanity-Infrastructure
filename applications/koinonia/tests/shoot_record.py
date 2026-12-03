"""The gallery's pictures of the record and of value made together, read and paid (docs/gallery.md §57.3; not in the suite), taken in headless Chrome
over the DevTools protocol at 1600 × 1000 pixels as JPEG, from a fresh profile, over the society of tests/seed_civic.py and
tests/seed_record.py served at an address. Chidi's view is read with a key of Chidi's own, asked of the node from this computer. Needs
google-chrome and the Python package websocket-client.

    python applications/koinonia/tests/shoot_record.py http://127.0.0.1:9432/ <a folder for pictures>
"""
import base64
import json
import subprocess
import sys
import tempfile
import time
import urllib.request
from pathlib import Path

import websocket

if len(sys.argv) < 3:
    sys.exit(__doc__)
base, out = sys.argv[1].rstrip("/"), Path(sys.argv[2])
out.mkdir(parents=True, exist_ok=True)
ask = urllib.request.Request(base + "/api/civic/keys", data=json.dumps({"name": "chidi"}).encode(), headers={"Content-Type": "application/json"})
key = json.load(urllib.request.urlopen(ask))["key"]

profile = tempfile.mkdtemp(prefix="koinonia-shots-")
chrome = subprocess.Popen(["google-chrome", "--headless=new", "--remote-debugging-port=9334", f"--user-data-dir={profile}", "--window-size=1600,1000",
                           "--hide-scrollbars", "--no-first-run", "--remote-allow-origins=*", "about:blank"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
try:
    for _ in range(50):
        try:
            tabs = json.load(urllib.request.urlopen("http://127.0.0.1:9334/json"))
            break
        except OSError:
            time.sleep(0.2)
    ws = websocket.create_connection([t for t in tabs if t["type"] == "page"][0]["webSocketDebuggerUrl"])
    n, faults = [0], []

    def cmd(method, **params):
        n[0] += 1
        ws.send(json.dumps({"id": n[0], "method": method, "params": params}))
        while True:
            m = json.loads(ws.recv())
            if m.get("method") == "Runtime.exceptionThrown":
                faults.append(json.dumps(m["params"])[:300])
            if m.get("id") == n[0]:
                return m.get("result", m)

    def ev(js):
        return cmd("Runtime.evaluate", expression=js, awaitPromise=True, returnByValue=True).get("result", {}).get("value")

    def until(js, limit=20):
        for _ in range(int(limit / 0.25)):
            if ev(js):
                return
            time.sleep(0.25)
        sys.exit(f"the page never showed: {js}")

    def go(address, wait=1.0):
        cmd("Page.navigate", url=address)
        time.sleep(wait)

    def shot(name):
        (out / name).write_bytes(base64.b64decode(cmd("Page.captureScreenshot", format="jpeg", quality=88)["data"]))
        print("saved", out / name)

    cmd("Page.enable"), cmd("Runtime.enable")
    cmd("Emulation.setDeviceMetricsOverride", width=1600, height=1000, deviceScaleFactor=1, mobile=False)
    drawn = "!!document.querySelector('svg.spacetime')"

    go(base + "/#/record?at=53"); until(drawn); time.sleep(0.5)
    shot("koinonia-22-record.jpg")
    go(base + "/#/record?at=56"); until(drawn); ev("window.scrollTo(0, 172)"); time.sleep(0.6)
    shot("koinonia-23-record-faces.jpg")
    go(base + "/#/record?at=52"); until("!!document.querySelector('svg.network')")
    ev("window.scrollTo(0, Math.max(172, document.querySelector('svg.network').getBoundingClientRect().bottom + window.scrollY - 985))"); time.sleep(0.6)
    shot("koinonia-24-record-refused.jpg")

    go(base + "/#/g/the%20bakery"); until("!!document.getElementById('value')")
    ev("""(() => { const s = document.getElementById('value'), ins = s.querySelectorAll('input[type=text]');
        [['100', 0], ['loaves', 1], ['the bakery:3, Chidi:1', 2]].forEach(([v, i]) => { ins[i].value = v; ins[i].dispatchEvent(new Event('input')); });
        [...s.querySelectorAll('button')].find((b) => b.textContent.includes('Read')).click(); })()""")
    until("!!document.querySelector('#value .card table')")
    ev("document.querySelector('#value details').open = true"); time.sleep(0.4)
    ev("window.scrollTo(0, document.getElementById('value').getBoundingClientRect().top + window.scrollY - 84)"); time.sleep(0.6)
    shot("koinonia-25-value-made-together.jpg")
    ev("window.scrollTo(0, document.querySelector('#value .ledger').getBoundingClientRect().top + window.scrollY - 84)"); time.sleep(0.6)
    shot("koinonia-28-value-paid.jpg")

    # The page reads its key when it loads: the key is held, and the page loaded again.
    ev(f"localStorage.setItem('koinonia.key', {json.dumps(key)})")
    go(base + "/#/record"); cmd("Page.reload", ignoreCache=True); time.sleep(1); until(drawn)
    shot("koinonia-26-record-reader.jpg")
    ev("localStorage.removeItem('koinonia.key')"); cmd("Page.reload", ignoreCache=True); time.sleep(1)

    go(base + "/#/record?at=53"); until(drawn); ev("document.documentElement.dataset.theme = 'night'"); time.sleep(0.6)
    shot("koinonia-27-record-night.jpg")
    if faults:
        sys.exit("the page threw: " + "; ".join(faults[:3]))
finally:
    chrome.terminate()
